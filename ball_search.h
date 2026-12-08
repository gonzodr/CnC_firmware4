#ifndef BALL_SEARCH_H
#define BALL_SEARCH_H

#include <stdint.h>

class BallSearch {
 public:
  static const uint32_t idleMs = 15000UL;
  static const uint32_t stepMs = 300UL;
  static const uint32_t roundMs = 1500UL;
  static const uint8_t coilCount = 5;
  static const uint8_t maxRounds = 2;
  static const uint8_t noAction = 255;
  static const uint8_t reportFailure = 254;

  bool searching() const { return nextStep != 0 && !exhausted; }

  void activity(uint32_t now) {
    exhausted = false;
    pause(now);
  }

  // Temporary blockers restart the quiet period, but cannot renew the
  // search budget after an unsuccessful search.
  void pause(uint32_t now) {
    nextStep = 0;
    lastStepAt = now;
  }

  uint8_t poll(uint32_t now) {
    if (exhausted) return noAction;
    const uint32_t elapsed = now - lastStepAt;
    if (nextStep == 0 ? elapsed < idleMs :
        elapsed < (nextStep % coilCount == 0 ? roundMs : stepMs)) {
      return noAction;
    }

    if (nextStep == maxRounds * coilCount) {
      exhausted = true;
      return reportFailure;
    }
    lastStepAt = now;
    return nextStep++ % coilCount;
  }

 private:
  uint32_t lastStepAt = 0;
  uint8_t nextStep = 0;
  bool exhausted = false;
};

#endif
