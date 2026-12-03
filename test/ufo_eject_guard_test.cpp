// Behavioral tests of the exact guard compiled into the Mega firmware.
#include "../ufo_eject_guard.h"
#include <cassert>
#include <iostream>

int main() {
  UfoEjectGuard guard;
  assert(!guard.blocks(0, 120, 0)); // Initial state accepts the first ball.

  guard.begin(1000);
  assert(guard.blocks(997, 120, 1000));
  assert(guard.blocks(997, 120, 3999)); // Empty during cooldown does not rearm.
  assert(guard.blocks(997, 120, 4000)); // Start the 150 ms clear confirmation.
  assert(guard.blocks(997, 120, 4149));
  assert(!guard.blocks(997, 120, 4150));
  assert(!guard.blocks(0, 120, 4151)); // A new real ball is now eligible.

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
  assert(guard.blocks(997, 120, 1998)); // Cooldown spans millis() rollover.
  assert(guard.blocks(997, 120, 1999));
  assert(guard.blocks(997, 120, 2148));
  assert(!guard.blocks(997, 120, 2149));

  guard.begin(UINT32_MAX - 3099U);
  assert(guard.blocks(997, 120, UINT32_MAX - 99U));
  assert(guard.blocks(997, 120, 49)); // Clear confirmation also spans rollover.
  assert(!guard.blocks(997, 120, 50));

  guard.begin(1000);
  assert(guard.blocks(997, 120, 4000));
  guard.begin(4050); // Any intentional retry restarts the full cooldown.
  assert(guard.blocks(997, 120, 7049));
  assert(guard.blocks(997, 120, 7050));
  assert(!guard.blocks(997, 120, 7200));

  guard.begin(1000);
  guard.reset();
  assert(!guard.blocks(0, 120, 1001)); // Service abort clears stale state.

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
