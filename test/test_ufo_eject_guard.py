"""Integration contracts for the UFO pulse and post-eject rearm guard.

The guard's actual runtime logic is tested by ufo_eject_guard_test.cpp.
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MAIN = (ROOT / "CnC_firmware4.ino").read_text(encoding="utf-8")
MODE = (ROOT / "g_munchies_mode.ino").read_text(encoding="utf-8")
HEADER = (ROOT / "ufo_eject_guard.h").read_text(encoding="utf-8")


class UfoEjectGuardTests(unittest.TestCase):
    def test_guard_requires_two_seconds_and_stable_clear(self):
        self.assertIn("UFO_EJECT_REARM_MS = 2000UL", HEADER)
        self.assertIn("UFO_CLEAR_STABLE_MS = 150UL", HEADER)
        self.assertIn("UFO_RELEASE_HYSTERESIS = 40U", HEADER)
        self.assertIn('#include "ufo_eject_guard.h"', MAIN)
        self.assertIn("ufoEjectGuard.blocks(", MAIN)

    def test_new_capture_does_not_compare_cached_time_to_newer_timer(self):
        ufo = MAIN.split("void UFOO() {", 1)[1].split("//// End UFO Rutin", 1)[0]
        self.assertRegex(
            ufo,
            re.compile(r"ufoshoottimer = millis\(\);\s*"
                       r"ufoshoottimer2 = ufoshoottimer;(?:(?!\n  \}).)*return;", re.S),
        )
        self.assertNotIn("ufoshoottimer2 = millis();", ufo)
        self.assertLess(ufo.index("UpdateUfoCoilPulse();"),
                        ufo.index("unsigned long now = millis();"))

    def test_cooldown_starts_on_pulse_and_restarts_after_coil_off(self):
        start = re.search(r"void StartUfoCoilPulse\(\) \{(.*?)\n\}", MAIN, re.S).group(1)
        update = re.search(r"void UpdateUfoCoilPulse\(\) \{(.*?)\n\}", MAIN, re.S).group(1)
        self.assertIn("ufoEjectGuard.begin(ufoCoilPulseStartedAt);", start)
        self.assertLess(update.index("WriteLoggedCoil(ufoCoil, LOW);"),
                        update.index("ufoEjectGuard.begin(millis());"))
        self.assertIn("UFO_COIL_PULSE_MS = 50UL", MAIN)

    def test_minigame_uses_same_guarded_pulse_with_one_explicit_retry(self):
        self.assertNotIn("WriteLoggedCoil(ufoCoil, HIGH);", MODE)
        self.assertEqual(MODE.count("StartUfoCoilPulse();"), 2)
        self.assertIn("if (!munchiesEjectRetryStarted", MODE)
        self.assertIn("munchiesEjectRetryStarted = true;", MODE)
        update = MODE.split("void MunchiesUpdate() {", 1)[1]
        self.assertLess(update.index("UpdateUfoCoilPulse();"),
                        update.index("unsigned long now = millis();"))

    def test_service_abort_resets_detection_and_guard(self):
        abort = MAIN.split("void ResetAbortedGameplayState() {", 1)[1].split("\n}", 1)[0]
        self.assertIn("ufoEjectGuard.reset();", abort)
        self.assertIn("ufoDetectStartedAt = 0;", abort)


if __name__ == "__main__":
    unittest.main()
