"""Regression checks for highscore exit and bounded servo I2C handling."""

import os
import re
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SKETCH = (ROOT / "CnC_firmware4.ino").read_text(encoding="utf-8")
LIGHTS = (ROOT / "d_light_effects.ino").read_text(encoding="utf-8")
GUI_ROOTS = [Path(os.environ["CNC_GUI_ROOT"])] if "CNC_GUI_ROOT" in os.environ else []
GUI_ROOTS += [
    ROOT.parent / "CnC Pinball GUI V3 Python",
    ROOT.parent / "CnC-Pinball-GUI-V3",
]
GUI_ROOT = next(path for path in GUI_ROOTS if (path / "src" / "state_machine.py").is_file())
GUI = (GUI_ROOT / "src" / "state_machine.py").read_text(encoding="utf-8")


class HighscoreSerialI2CTests(unittest.TestCase):
    def test_gui_newline_exit_is_parsed_by_the_shared_serial_reader(self):
        self.assertIn('send_raw(variant + "\\n")', GUI)
        self.assertIn("PollControlSerial();", SKETCH)
        self.assertNotIn("if (intmon != 2) PollControlSerial();", SKETCH)
        self.assertNotIn("Serial.readString()", SKETCH)
        self.assertIn("if (c == '\\n' || c == '\\r')", LIGHTS)
        self.assertIn("HandleControlCmd(controlBuf);", LIGHTS)
        self.assertIn("millis() - controlLastByteAt >= 200UL", LIGHTS)
        for variant in ("Exit", "Exit1", "Exit2"):
            self.assertIn(f'strcmp(s, "{variant}") == 0', LIGHTS)
        self.assertIn("intmon = 1;", LIGHTS)
        self.assertIn('Serial.println(F("Attract"));', LIGHTS)
        self.assertNotIn("digitalWrite(PIN_A13, LOW); // hardware reset", LIGHTS)

    def test_overlong_command_cannot_execute_a_valid_looking_suffix(self):
        self.assertIn("boolean controlOverflow = LOW;", LIGHTS)
        self.assertIn("controlLen > 0 && controlOverflow != HIGH", LIGHTS)
        self.assertIn("controlOverflow = HIGH;", LIGHTS)
        self.assertRegex(LIGHTS, r"controlLen = 0;\s*controlOverflow = LOW;")

    def test_servo_i2c_is_bounded_and_deferred(self):
        self.assertIn("Wire.setWireTimeout(25000UL, true);", SKETCH)
        self.assertIn("ServiceWeedMeter();", SKETCH)
        self.assertIn("if (player < 1 || player > 4) return;", SKETCH)
        self.assertIn("weedMeterPending = HIGH;", SKETCH)
        self.assertIn("Wire.getWireTimeoutFlag()", SKETCH)
        self.assertIn("Wire.clearWireTimeoutFlag()", SKETCH)
        self.assertIn("++weedMeterAttempts >= 3", SKETCH)
        self.assertIn('Serial.print(F("FAULT,SERVO_I2C,"));', SKETCH)
        send = re.search(r"void weedmetersend\(\) \{(.*?)\n\}", SKETCH, re.DOTALL)
        self.assertIsNotNone(send)
        self.assertNotIn("Wire.endTransmission()", send.group(1))

    def test_basement_audio_and_memory_layout_are_unchanged(self):
        effect_data = (ROOT / "effect_data.h").read_text(encoding="utf-8")
        self.assertIn('section(".fini1")', effect_data)
        self.assertIn("TRK_VO_MULTIBALL_ACAPULCO_A,", SKETCH)
        self.assertIn("TRK_VO_MULTIBALL_MICHOACAN_A,", SKETCH)
        self.assertIn("wTrig.trackPlayPoly(mbLoop[lvl]);", SKETCH)
        self.assertIn("wTrig.trackPlayPoly(firstHitSound);", SKETCH)


class HighscoreKeyRepeatTests(unittest.TestCase):
    """A nevbeiro gombok ismetlesi gatja. Ez a betuleptetes felso sebessege,
    es NEM tartasra ismetel: minden betuhoz le kell engedni a gombot. A gat
    azt szabja meg, milyen surun fogadunk el ket egymast koveto leutest."""

    GATES = (
        ("lfHscSw", "lfHscTimer", "leftFlipperButton"),
        ("rfHscSw", "rfHscTimer", "rightflipperButton"),
        ("shHscSw", "shHscTimer", "ballShooterButton"),
        ("stHscSw", "stHscTimer", "startButton"),
    )

    def test_the_gate_is_a_single_named_constant(self):
        self.assertIn("const unsigned long HISCORE_KEY_REPEAT_MS = 125UL;", SKETCH)

    def test_every_button_uses_the_constant_and_rollover_safe_arithmetic(self):
        # A "millis() - 250 > timer" forma atfordulaskor (49,7 nap) es az elso
        # 250 ms-ban alulcsordul, tehat a gat ott egyaltalan nem gatol. A
        # helyes forma a "millis() - timer > gat".
        for sw, timer, button in self.GATES:
            self.assertRegex(
                SKETCH,
                r"if \(%s == 1 && millis\(\) - %s > HISCORE_KEY_REPEAT_MS &&\s*"
                r"SimDigitalRead\(%s\) == HIGH\) \{" % (sw, timer, button),
                sw,
            )
            self.assertNotIn("millis() - 250 > %s" % timer, SKETCH)

    def test_releasing_the_button_is_still_required(self):
        # Ha a felengedes feltetele kiesne, a tartott gomb automatikusan
        # ismetelne - az egy MAS viselkedes, amit nem kertek, es a 125 ms-os
        # gattal vegigszaladna az abecen.
        for sw, _timer, button in self.GATES:
            self.assertIn("SimDigitalRead(%s) == HIGH" % button, SKETCH, sw)

    def test_the_gui_adds_no_further_rate_limit(self):
        # A firmware gatja csak akkor a tenyleges felso sebesseg, ha a GUI
        # minden bejovo esemenyt egy betulepesre fordit, sajat varakozas nelkul.
        machine = (GUI_ROOT / "src" / "state_machine.py").read_text(encoding="utf-8")
        for kind, call in (("FLIPPER_LEFT", "prev_char"),
                           ("FLIPPER_RIGHT", "next_char")):
            block = re.search(
                r'event\.kind == "%s":(.*?)elif event\.kind == "' % kind,
                machine, re.DOTALL)
            self.assertIsNotNone(block, kind)
            body = block.group(1)
            self.assertIn("self.name_entry.%s()" % call, body)
            self.assertNotIn("time.monotonic()", body)


if __name__ == "__main__":
    unittest.main()
