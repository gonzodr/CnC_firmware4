"""Regression contracts for the SRAM watchdog (l_ram_watch.ino).

The reporting logic itself is executed in run_ram_watch.py. What cannot be
run off-target is checked here: that the painting happens early enough, that
it cannot be interrupted while it overwrites the stack band, and that the
watchdog is actually wired into setup(), loop() and the command parser - a
module nobody calls would pass every other test and measure nothing.
"""

import re
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MAIN = (ROOT / "CnC_firmware4.ino").read_text(encoding="utf-8")
WATCH = (ROOT / "l_ram_watch.ino").read_text(encoding="utf-8")
LIGHTS = (ROOT / "d_light_effects.ino").read_text(encoding="utf-8")


def body(source, signature):
    match = re.search(re.escape(signature) + r"\s*\{", source)
    assert match, signature
    opening = source.index("{", match.start())
    depth, end = 1, opening + 1
    while depth:
        if source[end] == "{":
            depth += 1
        if source[end] == "}":
            depth -= 1
        end += 1
    return source[opening:end]


class RamWatchWiringTests(unittest.TestCase):
    def test_painting_is_the_first_statement_of_setup(self):
        # Barmi, ami a festes ELOTT fut, nyomot hagy a stackben, es azt a
        # festes eltunteti - vagyis a meres csak a festes utani hivasi
        # lancokat latja. A konyvtarak initje (FastLED, Wire, WAV Trigger)
        # eppen a melyebb lancok kozott van, ezert kell elol allnia.
        setup = body(MAIN, "void setup()")
        statements = [
            line.strip() for line in setup.splitlines()
            if line.strip() and not line.strip().startswith("//")
            and line.strip() not in ("{", "}")
        ]
        self.assertEqual(statements[0], "RamWatchPaint();")

    def test_loop_reports_every_frame(self):
        loop = body(MAIN, "void loop()")
        self.assertIn("RamWatchReport();", loop)
        # A fociklus korai return-jei (attract, UI modok) ne kerulhessek meg:
        # a hivas elozze meg az elso feltetelt.
        self.assertLess(loop.index("RamWatchReport();"), loop.index("if (intmon"))

    def test_boot_baseline_is_printed_but_not_in_sim_builds(self):
        self.assertRegex(
            MAIN,
            r"#ifndef SIM_MODE\s*\n\s*Serial\.println\(\"BOOT,NORMAL,115200\"\);"
            r"\s*\n\s*RamWatchPrint\(\);",
        )

    def test_query_command_is_handled(self):
        handler = body(LIGHTS, "void HandleControlCmd(const char* s)")
        self.assertRegex(
            handler,
            r'if \(strcmp\(s, "RAM\?"\) == 0\) \{\s*RamWatchForceReport\(\);'
            r'[^\n]*\s*return;',
        )


class RamWatchPaintingTests(unittest.TestCase):
    def test_painting_runs_with_interrupts_disabled(self):
        # A Timer0 es a CoilGuard megszakitasa a stack-pointer ALA ment. Ha a
        # festes kozben fut egy ISR, a festes felulirja a mentett
        # regisztereket es a visszateresi cimet - random boot-osszeomlas.
        paint = body(WATCH, "void RamWatchPaint()")
        self.assertIn("noInterrupts();", paint)
        self.assertIn("interrupts();", paint)
        self.assertLess(paint.index("noInterrupts();"), paint.index("while (p < top)"))
        self.assertGreater(paint.index("interrupts();\n  ramWatchPainted"),
                           paint.index("while (p < top)"))

    def test_painting_stops_short_of_the_live_stack(self):
        paint = body(WATCH, "void RamWatchPaint()")
        self.assertIn("uint8_t* top = &marker - RAM_WATCH_MARGIN;", paint)
        margin = int(re.search(r"#define RAM_WATCH_MARGIN\s+(\d+)", WATCH).group(1))
        # Egy AVR ISR kontextusmentese es sajat kerete egyutt tobb tiz byte.
        self.assertGreaterEqual(margin, 64)

    def test_painting_starts_above_the_globals(self):
        # A _end az avr-libc szimboluma: a .bss vege. Ha a festes ez ALATT
        # kezdodne, globalis valtozokat irna felul.
        self.assertIn("extern uint8_t _end;", WATCH)
        paint = body(WATCH, "void RamWatchPaint()")
        self.assertIn("uint8_t* p = &_end;", paint)

    def test_unmeasured_state_is_not_reported_as_zero_free(self):
        # A 0 itt azt jelenti: "nem tudjuk". Ha jelentett melypontkent menne
        # ki, az azonnali panikot okozna egy teljesen ep gepen.
        report = body(WATCH, "void RamWatchReport()")
        self.assertRegex(report, r"if \(ramWatchPainted == 0\) \{\s*\n\s*return;")
        self.assertIn("if (ramWatchPainted == 0)", body(WATCH, "uint16_t RamWatchMinFree()"))

    def test_rollover_safe_period_gate_uses_fixed_width_arithmetic(self):
        # A kabinet hetekig futhat egyben: a millis() 49,7 nap utan atfordul.
        self.assertIn("uint32_t ramWatchNextScan", WATCH)
        self.assertIn("(int32_t)(now - ramWatchNextScan) < 0", WATCH)

    def test_no_dynamic_memory_is_introduced(self):
        # Az egesz firmware heap nelkul fut; egy String vagy malloc itt eppen
        # azt a hibaosztalyt hozna be, amit ez a modul merni akar.
        for forbidden in ("String", "malloc(", "new ", "sprintf("):
            self.assertNotIn(forbidden, WATCH)


if __name__ == "__main__":
    unittest.main()
