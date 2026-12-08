#ifndef UFO_EJECT_GUARD_H
#define UFO_EJECT_GUARD_H

#include <stdint.h>

static const uint32_t UFO_EJECT_REARM_MS = 2000UL;
static const uint32_t UFO_CLEAR_STABLE_MS = 150UL;
static const uint16_t UFO_RELEASE_HYSTERESIS = 40U;
enum VukRecoveryState : uint8_t { VUK_RECOVERY_IDLE, VUK_WAIT_CLEAR, VUK_WAIT_RETRY_CLEAR };

// Rearm only after the mechanism has settled AND the sensor stayed empty.
// Explicit flags keep timestamp zero and millis() rollover valid.
struct UfoEjectGuard {
  bool waiting = false;
  bool clearTiming = false;
  bool cleared = false;
  bool occupiedTiming = false;
  uint32_t ejectAt = 0;
  uint32_t clearAt = 0;
  uint32_t occupiedAt = 0;

  void reset() {
    waiting = false;
    clearTiming = false;
    cleared = false;
    occupiedTiming = false;
  }

  void begin(uint32_t now) {
    reset();
    waiting = true;
    ejectAt = now;
  }

  bool blocks(int sensor, uint16_t threshold, uint32_t now) {
    if (!waiting) return false;
    if (sensor >= threshold) {
      occupiedTiming = false;
    } else if (!occupiedTiming) {
      occupiedTiming = true;
      occupiedAt = now;
    }
    if (!cleared) {
      uint16_t releaseAt = threshold + UFO_RELEASE_HYSTERESIS;
      if (releaseAt > 1023U) releaseAt = 1023U;
      if (sensor < releaseAt) {
        clearTiming = false;
      } else if (!clearTiming) {
        clearTiming = true;
        clearAt = now;
      } else if (uint32_t(now - clearAt) >= UFO_CLEAR_STABLE_MS) {
        // Keep the observed release if another ball enters during cooldown.
        cleared = true;
      }
    }
    if (!cleared || uint32_t(now - ejectAt) < UFO_EJECT_REARM_MS) return true;
    waiting = false;
    clearTiming = false;
    return false;
  }

  void missSample() {
    clearTiming = false;
    occupiedTiming = false;
  }

  bool stillOccupied(uint32_t now, uint32_t stableMs) const {
    return waiting && !cleared && occupiedTiming &&
           uint32_t(now - ejectAt) >= UFO_EJECT_REARM_MS &&
           uint32_t(now - occupiedAt) >= stableMs;
  }
};

#endif
