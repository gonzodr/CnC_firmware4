// Behavioral tests of the exact guard compiled into the Mega firmware.
#include "../ufo_eject_guard.h"
#include <cassert>
#include <iostream>

int main() {
  UfoEjectGuard guard;
  assert(!guard.blocks(0, 120, 0)); // Initial state accepts the first ball.

  // Cabinet trace: release, then a ball comes back about a second later.
  guard.begin(1000);
  assert(guard.blocks(0, 120, 1000));
  assert(guard.blocks(570, 120, 1100));
  assert(guard.blocks(570, 120, 1250)); // Empty interval recorded during cooldown.
  assert(guard.blocks(0, 120, 2100));
  assert(guard.blocks(0, 120, 2999));
  assert(!guard.blocks(0, 120, 3000)); // The occupied VUK is eligible again.

  guard.begin(5000);
  for (uint32_t now = 5000; now < 20000; now += 10) {
    assert(guard.blocks(1, 120, now)); // Occupied forever: never shoot again.
  }
  assert(guard.blocks(997, 120, 20000));
  assert(guard.blocks(1, 120, 20100)); // Chatter resets clear confirmation.
  assert(guard.blocks(997, 120, 20110));
  assert(guard.blocks(997, 120, 20259));
  assert(!guard.blocks(997, 120, 20260));

  guard.begin(0); // Timestamp zero is not a sentinel.
  assert(guard.blocks(159, 120, 3000)); // Release needs threshold + 40.
  assert(guard.blocks(160, 120, 3010));
  assert(!guard.blocks(160, 120, 3160));

  guard.begin(0);
  assert(guard.blocks(1022, 1000, 3000)); // Saturate release threshold at 1023.
  assert(guard.blocks(1023, 1000, 3010));
  assert(!guard.blocks(1023, 1000, 3160));

  guard.begin(UINT32_MAX - 1000U);
  assert(guard.blocks(997, 120, UINT32_MAX - 999U));
  assert(guard.blocks(997, 120, UINT32_MAX - 849U));
  assert(guard.blocks(0, 120, 998)); // Cooldown spans millis() rollover.
  assert(!guard.blocks(0, 120, 999));

  guard.begin(UINT32_MAX - 2099U);
  assert(guard.blocks(997, 120, UINT32_MAX - 99U));
  assert(guard.blocks(997, 120, 49)); // Clear confirmation also spans rollover.
  assert(!guard.blocks(997, 120, 50));

  guard.begin(1000);
  assert(guard.blocks(997, 120, 1100));
  assert(guard.blocks(997, 120, 1250));
  guard.begin(2050); // Any intentional retry restarts the full cooldown and clear evidence.
  assert(guard.blocks(0, 120, 4050));
  assert(guard.blocks(997, 120, 4060));
  assert(!guard.blocks(997, 120, 4210));

  guard.begin(1000);
  guard.reset();
  assert(!guard.blocks(0, 120, 1001)); // Service abort clears stale state.

  guard.begin(1000);
  guard.blocks(0, 120, 2800);
  assert(!guard.stillOccupied(2999, 150));
  assert(guard.stillOccupied(3000, 150));
  guard.missSample();
  assert(!guard.stillOccupied(3200, 150));
  guard.blocks(0, 120, 3200);
  assert(!guard.stillOccupied(3349, 150));
  assert(guard.stillOccupied(3350, 150));
  guard.blocks(130, 120, 3350); // Hysteresis band is neither clear nor occupied.
  assert(!guard.stillOccupied(3500, 150));
  guard.blocks(500, 120, 3500);
  guard.blocks(500, 120, 3650);
  guard.blocks(0, 120, 3670);
  assert(!guard.stillOccupied(4000, 150)); // A cleared VUK cannot retry an old ball.

  // Reproduce the old bug, using the AVR's exact 32-bit unsigned width.
  const uint32_t cachedNow = 1000;
  const uint32_t laterTimer = 1001;
  assert(uint32_t(cachedNow - laterTimer) == UINT32_MAX);
  assert(uint32_t(cachedNow - laterTimer) >= 2000U);
  const uint32_t nextCycleNow = 1002;
  assert(uint32_t(nextCycleNow - laterTimer) < 1500U);

  std::cout << "UFO guard: cooldown, stable-clear, chatter, hysteresis, "
               "rollover, retry, reset and unsigned-clock regression passed\n";
}
