// MULTIBALL MAYHEM challenge coordinator.
// The existing weed multiballs remain the only physical multiball engine.

enum MayhemState : uint8_t {
  MAYHEM_IDLE = 0,
  MAYHEM_WAIT_TROUGH,
  MAYHEM_READY,
  MAYHEM_INTRO,
  MAYHEM_STAGE,
  MAYHEM_JACKPOT,
  MAYHEM_VICTORY,
  MAYHEM_SETTLE,
  MAYHEM_COMPLETE
};

MayhemState mayhemState = MAYHEM_IDLE;
uint8_t mayhemStage = 0;
uint8_t mayhemJackpots = 0;
uint8_t mayhemLastCountdown = 255;
unsigned long mayhemStateStartedAt = 0;
unsigned long mayhemStageDurationMs = 0;
unsigned long mayhemPresentationLastSendAt = 0;
unsigned long mayhemLastJackpotPoints = 0;
uint16_t mayhemPresentationSession = 0;
uint16_t mayhemLastDoneSession = 0;

// Central balancing parameters: safe to tune without touching the lifecycle.
const uint32_t MAYHEM_BASE_STAGE_MS = 180000UL;
const uint32_t MAYHEM_PRESENTATION_RETRY_MS = 500UL;
const uint32_t MAYHEM_INTRO_TIMEOUT_MS = 15000UL;
const uint32_t MAYHEM_CELEBRATION_TIMEOUT_MS = 6000UL;
const uint8_t MAYHEM_REQUIRED_JACKPOTS[4] PROGMEM = { 3, 4, 5, 6 };

boolean MayhemOwnsGameLifecycle() {
  return runningGameMode == GAME_MULTIBALL_MAYHEM && mayhemState != MAYHEM_IDLE;
}

boolean MayhemTroughStable() {
  return shoot == 0 && BIS == 5 &&
         bisFiveReads >= BALL_DRAIN_CONFIRM_READS &&
         millis() - bisFiveSince >= BALL_DRAIN_CONFIRM_MS;
}

uint8_t MayhemRequiredJackpots() {
  return pgm_read_byte(MAYHEM_REQUIRED_JACKPOTS + mayhemStage);
}

boolean MayhemJackpotsEnabled() {
  return MayhemOwnsGameLifecycle() && mayhemState == MAYHEM_STAGE &&
         millis() - mayhemStateStartedAt < mayhemStageDurationMs;
}

boolean MayhemFinalJackpotNext() {
  return MayhemOwnsGameLifecycle() && mayhemState == MAYHEM_STAGE &&
         mayhemJackpots + 1 == MayhemRequiredJackpots();
}

boolean MayhemPresenting() {
  return mayhemState == MAYHEM_INTRO || mayhemState == MAYHEM_JACKPOT ||
         mayhemState == MAYHEM_VICTORY;
}

boolean MayhemScoringEnabled() {
  return MayhemJackpotsEnabled() || MayhemPresenting();
}

void SendMayhemPresentation() {
  Serial.print(F("MAYHEM_TRANSITION,")); Serial.print(mayhemPresentationSession);
  Serial.print(',');
  if (mayhemState == MAYHEM_INTRO) Serial.print(F("INTRO"));
  else if (mayhemState == MAYHEM_VICTORY) Serial.print(F("VICTORY"));
  else Serial.print(F("JACKPOT"));
  Serial.print(','); Serial.print(player);
  Serial.print(','); Serial.print(mayhemStage + 1);
  Serial.print(','); Serial.println(mayhemLastJackpotPoints);
  mayhemPresentationLastSendAt = millis();
}

void BeginMayhemPresentation(uint8_t phase) {
  mayhemState = (MayhemState)phase;
  mayhemPresentationSession++;
  if (mayhemPresentationSession == 0) mayhemPresentationSession = 1;
  mayhemStateStartedAt = millis();
  SendMayhemPresentation();
}

void ResetMayhemForService() {
  mayhemState = MAYHEM_IDLE;
  mayhemJackpots = 0;
  // Keep the session counter: delayed DONE must not finish a new run.
  mayhemLastDoneSession = 0;
}

void SendMayhemReady(uint8_t secondsLeft) {
  Serial.print(F("MAYHEM_READY,"));
  Serial.print(player);
  Serial.print(',');
  Serial.println(secondsLeft);
}

void SendMayhemStage() {
  Serial.print(F("MAYHEM_STAGE,"));
  Serial.print(player);
  Serial.print(',');
  Serial.print(mayhemStage + 1);
  Serial.print(',');
  Serial.print(mayhemStageDurationMs / 1000UL);
  Serial.print(',');
  Serial.println(MayhemRequiredJackpots());
}

void SendMayhemProgress() {
  const uint8_t required = MayhemRequiredJackpots();
  Serial.print(F("MAYHEM_PROGRESS,"));
  Serial.print(mayhemStage + 1);
  Serial.print(',');
  Serial.print(mayhemJackpots);
  Serial.print(',');
  Serial.print(required);
  Serial.print(',');
  Serial.println(mayhemJackpots + 1 == required ? 1 : 0);
}

void StopMayhemMultiballMusic() {
  wTrig.trackPause(TRK_MUS_STRAWBERRY2);
  wTrig.trackLoop(TRK_MUS_STRAWBERRY2, 0);
  wTrig.trackPause(TRK_MUS_ROCKFIGHT);
  wTrig.trackLoop(TRK_MUS_ROCKFIGHT, 0);
  wTrig.trackPause(TRK_MUS_THAI_STICK);
  wTrig.trackLoop(TRK_MUS_THAI_STICK, 0);
  wTrig.trackPause(TRK_MUS_LABRADOR);
  wTrig.trackLoop(TRK_MUS_LABRADOR, 0);
}

void StopMayhemMultiball() {
  ResetPendingBallSaves();
  StopMayhemMultiballMusic();
  wTrig.trackResume(TRK_THEME);
  multiball = 0;
  multiloopsw = 0;
  highLoopArmT = 0;
  BrdgLowActive = LOW;
  BrdgHighActive = LOW;
  BIP = 0; // no refill while returning balls
  ballsaversw = LOW;
  sidelaneBallsaverSw = LOW;
  maxBallSw = LOW;
  troughExpectedSidelaneArrival = LOW;
}

void BeginMayhemPlayer() {
  mayhemStage = 0;
  mayhemJackpots = 0;
  mayhemLastJackpotPoints = 0;
  mayhemLastCountdown = 255;
  ball = 1;
  bonus = 0;
  bonusx = 0;
  BIP = 0;
  firstplay = LOW;
  mayhemState = MAYHEM_WAIT_TROUGH;
  mayhemStateStartedAt = millis();
  Serial.print(F("MAYHEM_PLAYER,"));
  Serial.println(player);
}

void StartMayhemChallenge() {
  player = 1;
  shoot = 0;
  MIV(LOW);
  BeginMayhemPlayer();
}

void StartMayhemIntro() {
  mayhemJackpots = 0;
  mayhemStageDurationMs = MAYHEM_BASE_STAGE_MS;
  StopMayhemMultiballMusic();
  StartWeedMultiball(mayhemStage, WEED_MB_FROM_CHALLENGE);
  // Challenge entry keeps the existing BIP. Higher target is released
  // only after the GUI intro; Ballhandler uses trusted BIS to top up.
  BeginMayhemPresentation(MAYHEM_INTRO);
}

void StartMayhemStage() {
  BIP = mayhemStage + 2; // 2 -> 3 -> 4 -> 5
  highLoopArmT = 0; // shots during the intro cannot arm the next stage
  maxBallSw = LOW;
  troughExpectedSidelaneArrival = LOW;
  mayhemState = MAYHEM_STAGE;
  mayhemStateStartedAt = millis();
  firstplay = LOW;
  SendMayhemStage();
  SendMayhemProgress();
  // Refreshed every frame, so a drain can never end the timed stage.
  ballsaversw = HIGH;
  ballsavetimer = millis();
  ballsavetime = MAYHEM_BASE_STAGE_MS + MAYHEM_INTRO_TIMEOUT_MS;
}

void FinishMayhemStage(boolean won) {
  Serial.print(F("MAYHEM_STAGE_END,"));
  Serial.print(mayhemStage + 1);
  Serial.print(',');
  Serial.print(mayhemJackpots);
  Serial.print(F(",0,"));
  Serial.println(won ? F("WIN") : F("TIMEOUT"));
  StopMayhemMultiball();
  mayhemState = MAYHEM_SETTLE;
  mayhemStateStartedAt = millis();
}

void FinishMayhemPlayer() {
  Serial.print(F("MAYHEM_RESULT,"));
  Serial.print(player);
  Serial.print(',');
  Serial.println(score[player]);

  if (player < numofplayers) {
    player++;
    BeginMayhemPlayer();
    SendData();
    return;
  }

  uint8_t winner = 1;
  for (uint8_t p = 2; p <= numofplayers; p++) {
    if (score[p] > score[winner]) winner = p;
  }
  Serial.print(F("MAYHEM_FINISH,"));
  Serial.println(winner);
  // Keep lifecycle ownership until the GUI finishes results/name entry.
  // intmon=2 prevents future gameplay loops; COMPLETE also protects the
  // remainder of this already-running loop from a normal End/ball launch.
  mayhemState = MAYHEM_COMPLETE;
  intmon = 2;
}

void CompleteMayhemPresentation() {
  if (mayhemState == MAYHEM_INTRO) StartMayhemStage();
  else if (mayhemState == MAYHEM_JACKPOT) {
    if (mayhemStage == 3) BeginMayhemPresentation(MAYHEM_VICTORY);
    else { mayhemStage++; StartMayhemIntro(); }
  }
  else if (mayhemState == MAYHEM_VICTORY) FinishMayhemStage(HIGH);
}

void HandleMayhemDone(const char* command) {
  if (!MayhemOwnsGameLifecycle() || strncmp(command, "MAYHEM_DONE,", 12) != 0) return;
  char* endp;
  unsigned long parsed = strtoul(command + 12, &endp, 10);
  if (*endp != '\0' || parsed == 0 || parsed > 65535UL) return;
  uint16_t session = (uint16_t)parsed;
  if (session == mayhemPresentationSession && MayhemPresenting()) {
    mayhemLastDoneSession = session;
    Serial.print(F("MAYHEM_ACK,")); Serial.println(session);
    CompleteMayhemPresentation();
  }
  else if (session == mayhemLastDoneSession) {
    Serial.print(F("MAYHEM_ACK,")); Serial.println(session);
  }
}

void MayhemJackpotCollected(unsigned long awardedPoints) {
  // ScoreJackpot already accepted the hit before the deadline. Do not
  // sample the clock again after audio/score work and lose that valid hit.
  if (mayhemState != MAYHEM_STAGE) return;
  mayhemJackpots++;
  SendMayhemProgress();
  if (mayhemJackpots + 1 == MayhemRequiredJackpots()) {
    Serial.println(F("MAYHEM_SUPER_LIT"));
  }
  if (mayhemJackpots == MayhemRequiredJackpots()) {
    mayhemLastJackpotPoints = awardedPoints;
    PlayBakedEffectOnce(19); // existing light until dedicated assets exist
    wTrig.trackPlayPoly(TRK_JACKPOT);
    BeginMayhemPresentation(MAYHEM_JACKPOT);
  }
}

void MayhemUpdate() {
  if (!MayhemOwnsGameLifecycle()) return;
  const unsigned long now = millis();
  if (mayhemState == MAYHEM_STAGE || MayhemPresenting()) {
    ballsaversw = HIGH;
    ballsavetimer = now;
  }
  else {
    ballsaversw = sidelaneBallsaverSw = maxBallSw = LOW;
    BIP = 0;
  }

  if (mayhemState == MAYHEM_WAIT_TROUGH) {
    MIV(LOW);
    if (MayhemTroughStable()) {
      mayhemState = MAYHEM_READY;
      mayhemStateStartedAt = now;
      mayhemLastCountdown = 5;
      SendMayhemReady(5);
    }
    return;
  }

  if (mayhemState == MAYHEM_READY) {
    unsigned long elapsed = (now - mayhemStateStartedAt) / 1000UL;
    uint8_t remaining = elapsed >= 5 ? 0 : (uint8_t)(5 - elapsed);
    if (remaining != mayhemLastCountdown) {
      mayhemLastCountdown = remaining;
      SendMayhemReady(remaining);
    }
    if (elapsed >= 5) StartMayhemIntro();
    return;
  }

  if (MayhemPresenting()) {
    const unsigned long limit = mayhemState == MAYHEM_INTRO ?
        MAYHEM_INTRO_TIMEOUT_MS : MAYHEM_CELEBRATION_TIMEOUT_MS;
    if (now - mayhemStateStartedAt >= limit) CompleteMayhemPresentation();
    else if (now - mayhemPresentationLastSendAt >= MAYHEM_PRESENTATION_RETRY_MS)
      SendMayhemPresentation();
    return;
  }

  if (mayhemState == MAYHEM_STAGE) {
    if (now - mayhemStateStartedAt >= mayhemStageDurationMs) {
      FinishMayhemStage(LOW);
    }
    return;
  }

  if (mayhemState == MAYHEM_SETTLE) {
    MIV(LOW);
    if (!MayhemTroughStable()) return;
    FinishMayhemPlayer(); // timeout ends the attempt, not a free next stage
  }
}

void MayhemEnforceSafety() {
  if (!MayhemOwnsGameLifecycle()) return;
  if (mayhemState == MAYHEM_WAIT_TROUGH || mayhemState == MAYHEM_READY ||
      mayhemState == MAYHEM_SETTLE || mayhemState == MAYHEM_COMPLETE) {
    digitalWrite(leftFlipperBat, LOW);
    digitalWrite(rightFlipperBat, LOW);
  }
}
