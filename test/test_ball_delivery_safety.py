"""Regression contracts for physical ball accounting and flipper handoff."""

import re
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MAIN = (ROOT / "CnC_firmware4.ino").read_text(encoding="utf-8")
GUARD = (ROOT / "e_coil_guard.ino").read_text(encoding="utf-8")


class BallDeliverySafetyTests(unittest.TestCase):
    def test_feed_reserves_a_single_transaction_without_changing_stock(self):
        begin = MAIN.split("boolean BeginTroughFeedFor", 1)[1].split("\n}", 1)[0]
        self.assertIn("!TroughTrustedPhysicalMatch()", begin)
        self.assertIn("!ShooterRouteClear(now)", begin)
        self.assertIn("troughStockBefore = BIS;", begin)
        self.assertIn("troughDelivery = TROUGH_PULSE;", begin)
        self.assertIn("WriteLoggedCoil(ballTroughCoil, HIGH);", begin)
        self.assertNotRegex(begin, r"BIS\s*(?:--|[+\-]?=(?!=))")
        self.assertEqual(MAIN.count("WriteLoggedCoil(ballTroughCoil, HIGH);"), 1)

    def test_observation_runs_before_game_mode_and_lifecycle_decisions(self):
        loop = MAIN.split("void loop() {", 1)[1].split("\n}", 1)[0]
        self.assertLess(loop.index("UpdateBallTrough();"), loop.index("intmMode();"))
        self.assertLess(loop.index("UpdateBallTrough();"), loop.index("MunchiesOwnsGameLoop()"))
        self.assertLess(loop.index("UpdateBallTrough();"), loop.index("Multiball();"))

    def test_dave_d_and_e_qualify_credit_independently_of_the_scoring_lockout(self):
        handler = MAIN.split("void Dave_switch() {", 1)[1].split("\n}", 1)[0]
        self.assertIn("ObserveDaveOutlane(dClosed,", handler)
        self.assertIn("ObserveDaveOutlane(eClosed,", handler)
        self.assertLess(handler.index("ObserveDaveOutlane(eClosed,"), handler.index("sltimesw == LOW"))
        self.assertIn("pendingDaveSaves != 0 ? 3", MAIN)

    def test_drain_requires_fresh_full_trough_and_a_clear_route(self):
        collected = MAIN.split("boolean BallTroughCollected() {", 1)[1].split("\n}", 1)[0]
        self.assertIn("TroughTrustedPhysicalMatch()", collected)
        self.assertIn("BIS == TROUGH_BALL_COUNT", collected)
        self.assertIn("!BallDrainTemporarilyBlocked()", collected)

    def test_known_ball_locations_veto_false_drain(self):
        blocked = MAIN.split("boolean BallDrainTemporarilyBlocked() {", 1)[1].split("\n}", 1)[0]
        for state in ("troughDelivery != TROUGH_IDLE", "ShooterRouteClear(now)",
                      "TroughUfoBusy()", "MunchiesOwnsGameLoop()"):
            self.assertIn(state, blocked)

    def test_regular_ufo_eject_is_one_guarded_50ms_pulse(self):
        self.assertIn("UFO_COIL_PULSE_MS = 50UL", MAIN)
        start = re.search(
            r"void StartUfoEjectBallSave\(.*?\) \{(.*?)\n\}",
            MAIN,
            re.DOTALL,
        )
        self.assertIsNotNone(start)
        self.assertIn("StartUfoCoilPulse();", start.group(1))
        ufo = MAIN.split("void UFOO() {", 1)[1].split("//// End UFO Rutin", 1)[0]
        self.assertIn("UpdateUfoCoilPulse();", ufo)
        self.assertNotIn("WriteLoggedCoil(ufoCoil, HIGH);", ufo)

    def test_flippers_are_not_registered_with_coil_guard(self):
        self.assertIn("#define GUARD_COILS 8", GUARD)
        self.assertIn("*c.outReg &= ~c.mask", GUARD)
        self.assertIn("CoilGuardAdd(7, ufoCoil, 200)", GUARD)
        self.assertNotIn("leftFlipperBat", GUARD)
        self.assertNotIn("rightFlipperBat", GUARD)
        self.assertNotIn('"flipL"', GUARD)
        self.assertNotIn('"flipR"', GUARD)

    def test_trough_uses_median_hysteresis_and_a_shared_settle_window(self):
        analog = (ROOT / "h_analog_test.ino").read_text(encoding="utf-8")
        self.assertIn("int samples[7];", analog)
        self.assertIn("return samples[3];", analog)
        for setting in ("TROUGH_SENSOR_HYSTERESIS = 12U", "TROUGH_SETTLE_MS = 500UL",
                        "TROUGH_MAX_SAMPLE_GAP_MS = 30UL"):
            self.assertIn(setting, MAIN)
        self.assertIn("troughStableMask != previousMask", MAIN)

    def test_count_reconciles_a_departure_and_returns_atomically(self):
        reconcile = MAIN.split("void ReconcileTrustedTrough", 1)[1].split("\n}", 1)[0]
        self.assertIn("observed + 1 - troughStockBefore", reconcile)
        self.assertIn("deliveryConfirmed = troughLaneArrivalSeen && sourceSeen", reconcile)
        self.assertIn("LatchTroughSafetyFault(2, now)", reconcile)
        self.assertIn("BIS = observed;\n    RecordTroughReturns(returned, now);", reconcile)

    def test_new_game_acquires_a_fresh_full_rack(self):
        self.assertIn("void ResetTrustedTroughForNewGame()", MAIN)
        self.assertIn("trustedTroughInitialized = LOW;", MAIN)
        self.assertRegex(MAIN, r"(?s)intmon = 0;.*?ResetTrustedTroughForNewGame\(\);.*?ball = 1;")

    def test_sensor_log_protocol_is_switchable_and_rate_limited(self):
        control = (ROOT / "d_light_effects.ino").read_text(encoding="utf-8")
        self.assertIn('strcmp(s, "SENSOR_LOG,START") == 0', control)
        self.assertIn('strcmp(s, "SENSOR_LOG,STOP") == 0', control)
        self.assertIn("SENSOR_LOG_INTERVAL_MS = 100UL", MAIN)
        self.assertIn("SENSOR_LOG,STARTED,ms,a0,a1,a2,a3,a4,a5", MAIN)
        for column in (
            "stableMask", "trustedBIS", "rawBIS", "stateFlags", "bip",
            "intmon", "firstplay", "sidelaneSave", "arrivalArmed",
            "faultCode", "observedCount", "feedSeq", "lastFeedReason",
        ):
            self.assertIn(column, MAIN)
        self.assertIn('Serial.print(F("SENSOR_DATA,"));', MAIN)
        self.assertIn('Serial.print(F("SENSOR_FAULT,"));', MAIN)

    def test_sensor_logging_is_observer_only(self):
        poll = re.search(
            r"void SensorTelemetryPoll\(\) \{(.*?)\n\}", MAIN, re.DOTALL
        )
        self.assertIsNotNone(poll)
        self.assertIn("Serial.print(troughLastSampleAt);", poll.group(1))
        self.assertNotIn("AnalogSensorReadStable(", poll.group(1))
        self.assertNotIn("SampleTroughSensors(", poll.group(1))

    def test_next_ball_waits_for_gui_summary_done(self):
        control = (ROOT / "d_light_effects.ino").read_text(encoding="utf-8")
        self.assertIn("SUMMARY_WAIT_TIMEOUT_MS = 15000UL", MAIN)
        self.assertIn("summaryWaitActive = HIGH;", MAIN)
        self.assertIn('Serial.print(F("Next,"));', MAIN)
        self.assertIn("Serial.println(summarySession);", MAIN)
        self.assertNotIn("delay(4500);", MAIN)
        gate = MAIN.split("boolean BeginTroughFeedFor", 1)[1].split("\n}", 1)[0]
        self.assertIn("summaryWaitActive", gate)
        self.assertIn('strncmp(s, "SUMMARY_DONE,", 13) == 0', control)
        self.assertIn("session == summarySession", control)
        self.assertIn('Serial.print(F("SUMMARY_ACK,"))', control)
        self.assertIn("summaryWaitStartedAt = 0;", MAIN)

    def test_extra_ball_uses_the_same_summary_gate(self):
        self.assertIn("boolean nextBallIsExtra = LOW;", MAIN)
        launch_branch = re.search(
            r"if \(nextBallIsExtra == HIGH\) \{(.*?)\n\s*\}",
            MAIN,
            re.DOTALL,
        )
        self.assertIsNotNone(launch_branch)
        self.assertIn(
            "wTrig.trackPlaySolo(TRK_VO_CHONG_EXTRA_BALL_A)",
            launch_branch.group(1),
        )
        extra_branch = re.search(
            r"else \{\s*extraball = extraball - 1;(.*?)\n\s*\}",
            MAIN,
            re.DOTALL,
        )
        self.assertIsNotNone(extra_branch)
        self.assertIn("nextBallIsExtra = HIGH;", extra_branch.group(1))
        self.assertNotIn("BeginTroughFeedFor(", extra_branch.group(1))


if __name__ == "__main__":
    unittest.main()
