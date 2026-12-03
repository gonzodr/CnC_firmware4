"""Source contracts for the standalone Multiball Mayhem lifecycle."""

import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MAIN = (ROOT / "CnC_firmware4.ino").read_text(encoding="utf-8")
MAYHEM = (ROOT / "i_mayhem_mode.ino").read_text(encoding="utf-8")


class MayhemModeTests(unittest.TestCase):
    def test_reuses_existing_multiball_entry_point(self):
        self.assertIn(
            "StartWeedMultiball(mayhemStage, WEED_MB_FROM_CHALLENGE);",
            MAYHEM,
        )
        self.assertEqual(MAIN.count("boolean StartWeedMultiball("), 1)

    def test_all_four_ball_counts_and_central_balancing_exist(self):
        self.assertIn("BIP = lvl + 2;", MAIN)
        self.assertIn("MAYHEM_BASE_STAGE_MS = 180000UL", MAYHEM)
        self.assertIn("{ 3, 4, 5, 6 }", MAYHEM)
        self.assertIn("BIP = mayhemStage + 2;", MAYHEM)
        self.assertIn("context != WEED_MB_FROM_CHALLENGE", MAIN)

    def test_normal_drain_lifecycle_is_blocked(self):
        self.assertIn(
            "if (!MayhemOwnsGameLifecycle() && ballsaversw == LOW",
            MAIN,
        )
        self.assertIn("MAYHEM_COMPLETE", MAYHEM)
        self.assertIn("MayhemOwnsGameLifecycle() && !MayhemScoringEnabled()", MAIN)

    def test_stage_waits_for_stable_full_trough(self):
        self.assertIn("bisFiveReads >= BALL_DRAIN_CONFIRM_READS", MAYHEM)
        self.assertIn("millis() - bisFiveSince >= BALL_DRAIN_CONFIRM_MS", MAYHEM)
        self.assertIn("if (!MayhemTroughStable()) return;", MAYHEM)

    def test_jackpot_and_result_protocol_are_connected(self):
        self.assertIn("MayhemJackpotCollected(points);", MAIN)
        self.assertIn("if (MayhemFinalJackpotNext()) points *= 2UL;", MAIN)
        for message in (
            "MAYHEM_READY,", "MAYHEM_STAGE,", "MAYHEM_PROGRESS,",
            "MAYHEM_STAGE_END,", "MAYHEM_RESULT,", "MAYHEM_FINISH,",
        ):
            self.assertIn(message, MAYHEM)

    def test_transitions_are_session_guarded_with_bounded_fallback(self):
        self.assertIn('F("MAYHEM_TRANSITION,")', MAYHEM)
        self.assertIn('F("MAYHEM_ACK,")', MAYHEM)
        self.assertIn("session == mayhemPresentationSession && MayhemPresenting()", MAYHEM)
        self.assertIn("MAYHEM_INTRO_TIMEOUT_MS = 15000UL", MAYHEM)
        self.assertIn("MAYHEM_CELEBRATION_TIMEOUT_MS = 6000UL", MAYHEM)

    def test_success_does_not_drain_and_timeout_does_not_advance(self):
        transition = MAYHEM.split("void CompleteMayhemPresentation()", 1)[1].split("void HandleMayhemDone", 1)[0]
        self.assertIn("mayhemStage++; StartMayhemIntro();", transition)
        self.assertNotIn("StopMayhemMultiball();", transition)
        settle = MAYHEM.split("if (mayhemState == MAYHEM_SETTLE)", 1)[1].split("void MayhemEnforceSafety", 1)[0]
        self.assertNotIn("mayhemStage++", settle)
        self.assertIn("FinishMayhemPlayer();", settle)

    def test_bridge_feedback_precedes_score_like_loop(self):
        bridge = MAIN.split("void BridgeCommon(", 1)[1].split("//// End Bridge", 1)[0]
        self.assertLess(bridge.index("PlayJackpotFeedback(jpScr[multiball], 19);"),
                        bridge.index("ScoreJackpot(jpScr[multiball], jpBns[multiball]);"))


if __name__ == "__main__":
    unittest.main()
