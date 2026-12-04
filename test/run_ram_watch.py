"""Compile the actual RAM watchdog reporting logic against a simulated SRAM.

The real function bodies are cut out of l_ram_watch.ino, so this test cannot
drift away from the firmware. Only the three AVR-specific pieces are stubbed:
the _end linker symbol becomes an array, RamWatchFreeNow() becomes a settable
number, and Serial collects the output. RamWatchPaint() is deliberately NOT
exercised here - it compares a host stack address with the fake array, which
is meaningless off-target; its contracts live in test_ram_watch.py instead.

Run with Python and GCC/Clang, or Visual Studio 2022 Community on Windows.
No board is accessed. Build outputs live in a temporary directory.
"""
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

SOURCE = Path(__file__).resolve().parents[1] / "l_ram_watch.ino"
source = SOURCE.read_text(encoding="utf-8")


def function(name):
    match = re.search(r"^[A-Za-z_][A-Za-z0-9_]* " + name + r"\([^\n]*\) \{", source, re.M)
    assert match, name
    opening = source.index("{", match.start())
    depth, end = 1, opening + 1
    while depth:
        if source[end] == "{":
            depth += 1
        if source[end] == "}":
            depth -= 1
        end += 1
    return source[match.start():end]


def define(name):
    match = re.search(r"^#define " + name + r"\s+(\S+)", source, re.M)
    assert match, name
    return match.group(1)


# The gating constants must come from the firmware too, or the test would
# happily keep passing after somebody retunes them.
STEP = int(define("RAM_WATCH_STEP"))
CANARY = int(define("RAM_WATCH_CANARY"), 16)
PERIOD = int(define("RAM_WATCH_PERIOD").rstrip("UL"))
assert STEP > 0 and PERIOD > 0 and 0 < CANARY < 256

names = ["RamWatchCanaryRun", "RamWatchMinFree", "RamWatchPrint",
         "RamWatchReport", "RamWatchForceReport"]

code = r'''
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <iostream>

#define F(x) x
#define RAM_WATCH_CANARY ''' + hex(CANARY) + r'''
#define RAM_WATCH_MARGIN 96
#define RAM_WATCH_STEP   ''' + str(STEP) + r'''
#define RAM_WATCH_PERIOD ''' + str(PERIOD) + r'''UL

// A hamis SRAM: a _end szimbolum helyett egy tomb.
uint8_t fakeRam[4096];
#define _end (fakeRam[0])

uint16_t ramWatchPainted = 0;
uint16_t ramWatchReported = 0xFFFF;
uint32_t ramWatchNextScan = 0;

uint32_t fakeNow = 0;
uint32_t millis() { return fakeNow; }
uint16_t fakeFreeNow = 0;
uint16_t RamWatchFreeNow() { return fakeFreeNow; }

std::string out;
struct FakeSerial {
  void print(const char* s) { out += s; }
  void print(char c) { out += c; }
  void print(uint16_t v) { out += std::to_string(v); }
  void println(uint16_t v) { out += std::to_string(v); out += "\n"; }
  void println(const char* s) { out += s; out += "\n"; }
} Serial;
'''

code += "\n" + "\n".join(function(n).split("{", 1)[0].strip() + ";" for n in names)
code += "\n" + "\n".join(function(n) for n in names)

code += r'''
// A stack "lenyul" ide: a felso `touched` byte-ot osszefirkaljuk.
void touch(uint16_t painted, uint16_t touched) {
  memset(fakeRam, RAM_WATCH_CANARY, painted);
  for (uint16_t i = 0; i < touched; i++) fakeRam[painted - 1 - i] = 0x11;
}

void expect(const char* want, const char* what) {
  if (out != want) {
    std::cout << "FAIL " << what << ": [" << out << "] != [" << want << "]\n";
    assert(false);
  }
  out.clear();
}

int main() {
  const uint16_t painted = 3000;

  // 1. A szamolas maga: ep kanarik szama a tomb aljarol felfele.
  memset(fakeRam, RAM_WATCH_CANARY, sizeof(fakeRam));
  assert(RamWatchCanaryRun(fakeRam, 10) == 10);
  fakeRam[0] = 0;
  assert(RamWatchCanaryRun(fakeRam, 10) == 0);
  memset(fakeRam, RAM_WATCH_CANARY, sizeof(fakeRam));
  fakeRam[7] = 0;
  assert(RamWatchCanaryRun(fakeRam, 10) == 7);
  // A len hatar ervenyes akkor is, ha utana meg kanari all.
  assert(RamWatchCanaryRun(fakeRam, 5) == 5);

  // 2. Festes nelkul egy szot sem szolunk: a nulla nem "nulla szabad hely",
  //    hanem "nem tudjuk" - es a hazug nulla panikot okozna.
  ramWatchPainted = 0;
  fakeNow = 10 * RAM_WATCH_PERIOD;
  RamWatchReport();
  expect("", "festes nelkul csendben kell lennie");
  RamWatchForceReport();
  expect("RAM,0,0\n", "a kenyszeritett jelentes jelzi a meresi hianyt");

  // 3. Elso valodi jelentes: a 0xFFFF kezdoertekbol a kivonas nem fordul at.
  ramWatchPainted = painted;
  ramWatchReported = 0xFFFF;
  ramWatchNextScan = 0;
  touch(painted, 0);
  fakeFreeNow = 2500;
  fakeNow = 1000;
  RamWatchReport();
  expect("RAM,3000,2500\n", "az elso meres mindig kimegy");

  // 4. Ugyanaz a melypont: nincs ujabb sor, barmennyit hivjak.
  fakeNow += RAM_WATCH_PERIOD;
  RamWatchReport();
  fakeNow += RAM_WATCH_PERIOD;
  RamWatchReport();
  expect("", "valtozatlan melypontnal nem zajongunk");

  // 5. A lepteto kapu: STEP-1 byte romlas meg nem er el jelentest, STEP igen.
  touch(painted, RAM_WATCH_STEP - 1);
  fakeNow += RAM_WATCH_PERIOD;
  RamWatchReport();
  expect("", "STEP alatti romlas nem jelentendo");
  touch(painted, RAM_WATCH_STEP);
  fakeNow += RAM_WATCH_PERIOD;
  RamWatchReport();
  expect(("RAM," + std::to_string(painted - RAM_WATCH_STEP) + ",2500\n").c_str(),
         "STEP-nyi romlas jelentendo");

  // 6. Az idokapu: a periodus letelte elott akkor sem merunk, ha a stack
  //    kozben beszakadt - igy nem terheli a fociklust minden korben.
  touch(painted, 2000);
  RamWatchReport();
  expect("", "a periodus elott nem merunk");
  fakeNow += RAM_WATCH_PERIOD;
  RamWatchReport();
  expect("RAM,1000,2500\n", "a periodus utan a beszakadas kimegy");

  // 7. A millis() atfordulasa (49,7 nap) nem fagyaszthatja le a jelentest.
  //    A kabinet heteket futhat egyben, ezert ez nem elmeleti eset.
  ramWatchNextScan = 0xFFFFFF00UL;
  fakeNow = 0x00000100UL;            // mar atfordult, a kapu letelt
  touch(painted, 2500);
  RamWatchReport();
  expect("RAM,500,2500\n", "atfordulas utan is mernunk kell");

  // 8. A kenyszeritett jelentes atlepi a lepteto es az idokaput is.
  touch(painted, 2501);
  RamWatchForceReport();
  expect("RAM,499,2500\n", "a RAM? mindig valaszol");
  // ... es nem rontja el a melypont-nyilvantartast: a kovetkezo romlas
  // innen szamol, nem a regi, nagyobb erteklol.
  touch(painted, 2501 + RAM_WATCH_STEP - 1);
  fakeNow += RAM_WATCH_PERIOD;
  RamWatchReport();
  expect("", "a RAM? utan a lepteto kapu a friss melypontbol szamol");

  // 9. A kenyszeritett jelentes NEM emelheti vissza a melypontot akkor sem,
  //    ha kozben latszolag "javult" a helyzet (ujrafestes nelkul nem lehet).
  touch(painted, 0);
  RamWatchForceReport();
  expect("RAM,3000,2500\n", "a pillanatnyi allapotot mindig megmutatja");
  fakeNow += RAM_WATCH_PERIOD;
  touch(painted, 2501 + RAM_WATCH_STEP - 1);
  RamWatchReport();
  expect("", "a nyilvantartott melypont nem romolhat vissza");

  std::cout << "RAM watch: canary count, unpainted silence, first report, "
      "step gate, period gate, millis rollover and forced RAM? PASS\n";
}
'''

with tempfile.TemporaryDirectory(prefix="cnc-ram-watch-") as temp:
    root = Path(temp)
    cpp = root / "ram_watch.cpp"
    cpp.write_text(code, encoding="utf-8")
    exe = root / ("ram_watch.exe" if os.name == "nt" else "ram_watch")
    compiler = shutil.which("c++") or shutil.which("g++") or shutil.which("clang++")
    if compiler:
        subprocess.run([compiler, "-std=c++14", str(cpp), "-o", str(exe)], check=True)
    elif os.name == "nt":
        vcvars = (Path(os.environ.get("ProgramFiles", "C:/Program Files")) /
                  "Microsoft Visual Studio/2022/Community/VC/Auxiliary/Build/vcvars64.bat")
        if not vcvars.is_file():
            raise SystemExit("Install GCC, Clang or Visual Studio 2022 Community")
        command = (f'call "{vcvars}" >nul && cl /nologo /EHsc /std:c++14 '
                   f'/Fe:"{exe}" /Fo:"{root / "ram_watch.obj"}" "{cpp}"')
        subprocess.run(command, shell=True, cwd=root, check=True)
    else:
        raise SystemExit("Install GCC or Clang")
    subprocess.run([str(exe)], check=True)
