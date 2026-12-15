// Optional edge log. Uses only the cached observer snapshot. Keep the 10 Hz
// SENSOR_DATA contract intact. The Mega's empty TX ring has 63 free bytes.
struct TroughEdgeSample {
  unsigned long at;
  uint16_t seq, flags, adc[5];
  uint8_t mask, gap;
};
const uint8_t TROUGH_LOG_CAPACITY = 6;
TroughEdgeSample troughEdges[TROUGH_LOG_CAPACITY];
uint8_t troughEdgeHead, troughEdgeCount;
uint16_t troughEdgesLost, troughPrevFlags, troughPrevSeq;
uint8_t troughPrevMask;
unsigned long troughPrevAt;
boolean troughLogPrimed;

void ResetTroughEdgeLog() {
  troughEdgeHead = troughEdgeCount = 0;
  troughEdgesLost = 0;
  troughLogPrimed = LOW;
}

void PollTroughEdgeLog() {
  if (!sensorLogEnabled || !troughSampled) return;
  if (!troughLogPrimed || troughPrevAt != troughLastSampleAt) {
    const unsigned long gap = troughLogPrimed ? troughLastSampleAt - troughPrevAt : 0;
    const uint16_t flags = uint16_t(troughDelivery) |
        (shooterRawClosed << 2) | (shooterLaneClosed << 3) |
        (troughLaneArrivalSeen << 4) | (troughDepartureSeen << 5) |
        (troughObservedValid << 6) | (troughObservedConfirmed << 7) |
        (troughFullPending << 8) | (troughHoldActive << 9) |
        (troughFullConflict << 10) | (uint16_t(troughFaultCode) << 11);
    if (!troughLogPrimed || troughStableMask != troughPrevMask ||
        flags != troughPrevFlags || troughFeedSeq != troughPrevSeq ||
        gap > TROUGH_MAX_SAMPLE_GAP_MS) {
      if (troughEdgeCount < TROUGH_LOG_CAPACITY) {
        TroughEdgeSample& e = troughEdges[(troughEdgeHead + troughEdgeCount) % TROUGH_LOG_CAPACITY];
        e.at = troughLastSampleAt;
        e.seq = troughFeedSeq;
        e.mask = troughStableMask;
        e.flags = flags;
        e.gap = gap > 255UL ? 255 : gap;
        for (uint8_t i = 0; i < 5; ++i) e.adc[i] = sensorLogRaw[i];
        ++troughEdgeCount;
      } else if (troughEdgesLost != 65535U) ++troughEdgesLost;
    }
    troughLogPrimed = HIGH;
    troughPrevAt = troughLastSampleAt;
    troughPrevSeq = troughFeedSeq;
    troughPrevMask = troughStableMask;
    troughPrevFlags = flags;
  }

  // Max 63 bytes including CRLF. Never wait for UART space or delay a coil.
  if (Serial.availableForWrite() < 63) return;
  if (troughEdgeCount) {
    const TroughEdgeSample& e = troughEdges[troughEdgeHead];
    Serial.print(F("T_EDGE,")); Serial.print(e.at);
    Serial.print(','); Serial.print(e.seq);
    Serial.print(','); Serial.print(e.mask);
    Serial.print(','); Serial.print(e.flags);
    Serial.print(','); Serial.print(e.gap);
    for (uint8_t i = 0; i < 5; ++i) {
      Serial.print(','); Serial.print(e.adc[i]);
    }
    Serial.println();
    troughEdgeHead = (troughEdgeHead + 1) % TROUGH_LOG_CAPACITY;
    --troughEdgeCount;
  } else if (troughEdgesLost) {
    Serial.print(F("T_EDGE_LOST,")); Serial.println(troughEdgesLost);
    troughEdgesLost = 0;
  }
}
