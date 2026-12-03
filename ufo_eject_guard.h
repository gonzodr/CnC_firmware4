#ifndef UFO_EJECT_GUARD_H
#define UFO_EJECT_GUARD_H

#include <stdint.h>

static const uint32_t UFO_EJECT_REARM_MS = 3000UL;
static const uint32_t UFO_CLEAR_STABLE_MS = 150UL;
static const uint16_t UFO_RELEASE_HYSTERESIS = 40U;

// Rearm only after the mechanism has settled AND the sensor stayed empty.
// Explicit flags keep timestamp zero and millis() rollover valid.
struct UfoEjectGuard {
  bool waiting = false;
  bool clearTiming = false;
  uint32_t ejectAt = 0;
  uint32_t clearAt = 0;

  void reset() {
    waiting = false;
    clearTiming = false;
  }

  void begin(uint32_t now) {
    waiting = true;
    clearTiming = false;
    ejectAt = now;
  }

  bool blocks(int sensor, uint16_t threshold, uint32_t now) {
    if (!waiting) return false;
    if (uint32_t(now - ejectAt) < UFO_EJECT_REARM_MS) {
      clearTiming = false;
      return true;
    }
    uint16_t releaseAt = threshold + UFO_RELEASE_HYSTERESIS;
    if (releaseAt > 1023U) releaseAt = 1023U;
    if (sensor < releaseAt) {
      clearTiming = false;
      return true;
    }
    if (!clearTiming) {
      clearTiming = true;
      clearAt = now;
    }
    if (uint32_t(now - clearAt) < UFO_CLEAR_STABLE_MS) return true;
    waiting = false;
    clearTiming = false;
    return false;
  }
};

#endif
