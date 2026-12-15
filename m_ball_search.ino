// Recovery owns a single temporary playfield pulse. Trough inventory, score,
// saves and device-specific eject routines keep their existing owners.
const uint16_t BALL_SEARCH_SETTLE_MS = 150;
const uint8_t NO_SEARCH_COIL = 255;
BallSearch ballSearch;
uint8_t searchPulse = NO_SEARCH_COIL;
unsigned long searchPulseAt = 0;
uint8_t searchLastCoil = NO_SEARCH_COIL;
int searchLastStock = -1;

const uint8_t searchCoils[BallSearch::coilCount] = {
  (uint8_t)leftSlingshotCoil, (uint8_t)rightSlingshotCoil,
  (uint8_t)pop1Coil, (uint8_t)pop2Coil, (uint8_t)pop3Coil,
};
const uint8_t searchSwitches[BallSearch::coilCount] = {
  (uint8_t)leftSlingshotSwitch, (uint8_t)rightSlingshotSwitch,
  (uint8_t)pop1Switch, (uint8_t)pop2Switch, (uint8_t)pop3Switch,
};

// Firmware commands are recorded on edges, even when a game output is
// driven each loop. CoilGuard reports a forced cutoff independently.
uint8_t coilCommandBits[(NUM_DIGITAL_PINS + 7) / 8];

const __FlashStringHelper* LoggedCoilName(uint8_t pin) {
  if (pin == leftSlingshotCoil) return F("slingL");
  if (pin == rightSlingshotCoil) return F("slingR");
  if (pin == pop1Coil) return F("pop1");
  if (pin == pop2Coil) return F("pop2");
  if (pin == pop3Coil) return F("pop3");
  if (pin == ballTroughCoil) return F("trough");
  if (pin == shooterlaneCoil) return F("shooter");
  return F("VUK");
}

bool CoilDiagnosticsEnabled() {
  return sensorLogEnabled || switchLogEnabled;
}

void WriteLoggedCoil(uint8_t pin, bool on) {
  const uint8_t mask = uint8_t(1U << (pin & 7));
  uint8_t& bits = coilCommandBits[pin >> 3];
  const bool changed = ((bits & mask) != 0) != on;
  digitalWrite(pin, on ? HIGH : LOW);
  if (!changed) return;
  if (on) bits |= mask;
  else bits &= ~mask;
  if (CoilDiagnosticsEnabled()) {
    Serial.print(F("COIL,"));
    Serial.print(LoggedCoilName(pin));
    Serial.print(on ? F(",ON,") : F(",OFF,"));
    Serial.println(millis());
  }
}

void WritePlayfieldCoil(uint8_t pin, bool on) {
  if (searchPulse != NO_SEARCH_COIL) {
    if (searchCoils[searchPulse] == pin) return;
    if (on) StopBallSearch(F("PLAYFIELD_ACTIVITY"), true);
  }
  WriteLoggedCoil(pin, on);
}

void StopBallSearchPulse() {
  if (searchPulse == NO_SEARCH_COIL) return;
  WriteLoggedCoil(searchCoils[searchPulse], LOW);
  searchPulse = NO_SEARCH_COIL;
}

void ServiceBallSearchPulse() {
  if (searchPulse == NO_SEARCH_COIL) return;
  const uint8_t pulseMs = searchPulse < 2 ? 12 : 50;
  if (millis() - searchPulseAt >= pulseMs) StopBallSearchPulse();
}

void ReportBallSearch(const __FlashStringHelper* kind, int8_t coil, bool fault) {
  if (!fault && !CoilDiagnosticsEnabled()) return;
  Serial.print(F("BALL_SEARCH,"));
  Serial.print(kind);
  if (coil >= 0) {
    Serial.print(',');
    Serial.print(LoggedCoilName(searchCoils[coil]));
  }
  Serial.print(',');
  Serial.println(millis());
}

void StopBallSearch(const __FlashStringHelper* reason, bool resetBudget) {
  const bool wasSearching = ballSearch.searching();
  StopBallSearchPulse();
  if (resetBudget) ballSearch.activity(millis());
  else ballSearch.pause(millis());
  searchLastCoil = NO_SEARCH_COIL;
  if (wasSearching) ReportBallSearch(reason, -1, false);
}

void ObserveBallSearchSwitch(uint8_t pin, unsigned long now) {
  // Cabinet inputs, tilt and shooter occupancy each have a separate role.
  // Pin 10 is also configured as an output on this cabinet.
  if (pin == leftFlipperButton || pin == rightflipperButton ||
      pin == startButton || pin == ballShooterButton ||
      pin == shooterLaneSwitch || pin == PIN_A12 || pin == d10) return;
  if (searchLastCoil != NO_SEARCH_COIL &&
      pin == searchSwitches[searchLastCoil] &&
      now - searchPulseAt < BALL_SEARCH_SETTLE_MS) return;
  if (troughObservedCount == TROUGH_BALL_COUNT) HoldFullRackDecisions(now);
  StopBallSearch(F("PLAYFIELD_ACTIVITY"), true);
}

void TickBallSearch() {
  if (!FlipperGameplayAllowed() || BIP <= 0 ||
      (troughObservedConfirmed && troughObservedCount == TROUGH_BALL_COUNT)) {
    searchLastStock = -1;
    StopBallSearch(F("PLAY_ENDED"), true);
    return;
  }

  const unsigned long now = millis();
  const bool stockKnown = TroughTrustedPhysicalMatch();
  if (stockKnown && BIS != searchLastStock) {
    searchLastStock = BIS;
    StopBallSearch(F("STOCK_CHANGED"), true);
  }
  if (!stockKnown || !ShooterRouteClear(now) ||
      TroughUfoBusy() || SimDigitalRead(leftFlipperButton) == LOW ||
      SimDigitalRead(rightflipperButton) == LOW) {
    StopBallSearch(F("BLOCKED"), false);
    return;
  }
  // If a playfield coil is finishing a genuine hit, let it do so before
  // scheduling another one. This also covers a hit below the switch scan rate.
  for (uint8_t pin : searchCoils) {
    if (coilCommandBits[pin >> 3] & (1U << (pin & 7))) return;
  }

  const bool wasSearching = ballSearch.searching();
  const uint8_t step = ballSearch.poll(now);
  if (step == BallSearch::noAction) return;
  if (step == BallSearch::reportFailure) {
    ReportBallSearch(F("NOT_FOUND"), -1, true);
    return;
  }
  if (!wasSearching) ReportBallSearch(F("START"), -1, false);
  if (!CoilGuardPulseAllowed(searchCoils[step])) {
    ReportBallSearch(F("GUARD_SKIP"), step, false);
    return;
  }
  searchPulse = step;
  searchLastCoil = step;
  searchPulseAt = millis();
  WriteLoggedCoil(searchCoils[step], HIGH);
  ReportBallSearch(F("PULSE"), step, false);
}

void ReportVukRecovery(const __FlashStringHelper* event, bool fault) {
  if (!fault && !CoilDiagnosticsEnabled()) return;
  Serial.print(F("VUK_RECOVERY,"));
  Serial.print(event);
  Serial.print(',');
  Serial.print(sensorLogRaw[5]);
  Serial.print(',');
  Serial.println(millis());
}
