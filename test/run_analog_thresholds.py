"""Compile the actual threshold loader against a simulated EEPROM.

The thresholds do not live in the firmware source: the service menu writes
them into the Arduino's EEPROM and the firmware reads them at boot, so the
stored record overrides whatever default the code names. Changing the
constant alone would therefore not change the machine at all. The v1 -> v2
conversion is what makes it take effect, and it must do two things exactly
right: move the ballstack sensors to the new default, and carry the VUK's
tuned value over untouched. Both are checked here, with the real function
bodies cut out of h_analog_test.ino.

Run with Python and GCC/Clang, or Visual Studio 2022 Community on Windows.
No board is accessed. Build outputs live in a temporary directory.
"""
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

SOURCE = Path(__file__).resolve().parents[1] / "h_analog_test.ino"
source = SOURCE.read_text(encoding="utf-8")


def function(name):
    match = re.search(r"^(?:static )?[A-Za-z_][A-Za-z0-9_]*\*? " + name + r"\([^\n]*\) \{",
                      source, re.M)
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
    match = re.search(r"^#define " + name + r"\s+([^\s/]+)", source, re.M)
    assert match, name
    return match.group(1)


# A szenzortabla a forras igazsaga: ha valaki atrendezi, a teszt alljon le,
# ne csendben mas indexet ellenorizzen.
sensors = re.findall(r'\{\s*PIN_A\d+,\s*"([^"]+)"\s*\}', source)
assert sensors == ["Ballstack 1", "Ballstack 2", "Ballstack 3",
                   "Ballstack 4", "Ballstack 5", "VUK1"], sensors
COUNT = len(sensors)
VUK = int(define("ANALOG_VUK_INDEX"))
assert sensors[VUK] == "VUK1", (VUK, sensors)
BALL = int(define("ANALOG_DEFAULT_BALLSTACK"))
VUK_DEFAULT = int(define("ANALOG_DEFAULT_VUK"))
VERSION = int(define("AT_EE_VERSION"))
LEGACY = int(define("AT_EE_VERSION_LEGACY"))
assert BALL == 30, "a golyotarolo alapertekenek 30-nak kell lennie"
assert VERSION > LEGACY

names = ["AnalogDefaultThreshold", "AnalogEepromChecksum",
         "AnalogThresholdsSave", "AnalogThresholdsReadRecord",
         "AnalogThresholdsLoad"]

code = r'''
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>

#define LOW 0
#define HIGH 1
using boolean = bool;

#define ANALOG_SENSOR_COUNT ''' + str(COUNT) + r'''U
#define ANALOG_VUK_INDEX ''' + str(VUK) + r'''
#define ANALOG_DEFAULT_BALLSTACK ''' + str(BALL) + r'''
#define ANALOG_DEFAULT_VUK ''' + str(VUK_DEFAULT) + r'''
#define AT_EE_ADDR      ''' + define("AT_EE_ADDR") + r'''
#define AT_EE_MAGIC0    ''' + define("AT_EE_MAGIC0") + r'''
#define AT_EE_MAGIC1    ''' + define("AT_EE_MAGIC1") + r'''
#define AT_EE_VERSION   ''' + str(VERSION) + r'''
#define AT_EE_VERSION_LEGACY ''' + str(LEGACY) + r'''
#define AT_EE_HEADER    ''' + define("AT_EE_HEADER") + r'''
#define AT_EE_SIZE      (AT_EE_HEADER + 2 * ANALOG_SENSOR_COUNT + 1)

uint16_t analogThreshold[ANALOG_SENSOR_COUNT];

// Hamis EEPROM. Az update() - ahogy az igazi is - csak akkor ir, ha az
// erteke valoban valtozik, es szamoljuk az irasokat: egy bootkor futo
// atalakitasnak EGYSZER kell irnia, utana soha.
struct FakeEeprom {
  uint8_t cells[64];
  int writes = 0;
  uint8_t read(int a) const { return cells[a]; }
  void update(int a, uint8_t v) {
    if (cells[a] != v) { cells[a] = v; writes++; }
  }
} EEPROM;
'''

code += "\n" + "\n".join(function(n).split("{", 1)[0].strip() + ";" for n in names)
code += "\n" + "\n".join(function(n) for n in names)

code += r'''
void blank() {
  memset(EEPROM.cells, 0xFF, sizeof(EEPROM.cells));
  EEPROM.writes = 0;
}

// Rekord kiirasa KOZVETLENUL, a firmware Save()-je nelkul: igy a v1
// elrendezes akkor is reprodukalhato, ha a kod mar v2-t ir.
void writeRecord(uint8_t version, uint8_t count, const uint16_t* values,
                 bool goodChecksum = true) {
  blank();
  EEPROM.cells[AT_EE_ADDR + 0] = AT_EE_MAGIC0;
  EEPROM.cells[AT_EE_ADDR + 1] = AT_EE_MAGIC1;
  EEPROM.cells[AT_EE_ADDR + 2] = version;
  EEPROM.cells[AT_EE_ADDR + 3] = count;
  for (unsigned i = 0; i < ANALOG_SENSOR_COUNT; i++) {
    EEPROM.cells[AT_EE_ADDR + AT_EE_HEADER + 2 * i] = (uint8_t)(values[i] & 0xFF);
    EEPROM.cells[AT_EE_ADDR + AT_EE_HEADER + 2 * i + 1] = (uint8_t)(values[i] >> 8);
  }
  uint8_t sum = 0;
  for (unsigned i = 0; i < AT_EE_SIZE - 1; i++) sum += EEPROM.cells[AT_EE_ADDR + i];
  EEPROM.cells[AT_EE_ADDR + AT_EE_SIZE - 1] = goodChecksum ? sum : (uint8_t)(sum + 1);
  EEPROM.writes = 0;
}

void expect(const uint16_t* want, const char* what) {
  for (unsigned i = 0; i < ANALOG_SENSOR_COUNT; i++) {
    if (analogThreshold[i] != want[i]) {
      std::cout << "FAIL " << what << ": szenzor " << i << " = "
                << analogThreshold[i] << ", vart " << want[i] << "\n";
      assert(false);
    }
  }
}

int main() {
  const uint16_t B = ANALOG_DEFAULT_BALLSTACK, V = ANALOG_DEFAULT_VUK;
  const uint16_t defaults[] = {B, B, B, B, B, V};

  // 1. Ures EEPROM (uj panel): alapertekek, es NEM irunk EEPROM-ot - nincs
  //    mit atalakitani, es egy felesleges iras EEPROM-ciklust eget.
  blank();
  AnalogThresholdsLoad();
  expect(defaults, "ures EEPROM");
  assert(EEPROM.writes == 0);

  // 2. A gepen talalt allapot: v1 rekord 90-es golyotarolo-kuszobokkel es
  //    egy behangolt VUK-kal. A golyotarolo 30-ra all, a VUK VALTOZATLAN.
  const uint16_t v1[] = {90, 90, 90, 90, 90, 70};
  writeRecord(AT_EE_VERSION_LEGACY, ANALOG_SENSOR_COUNT, v1);
  AnalogThresholdsLoad();
  const uint16_t migrated[] = {B, B, B, B, B, 70};
  expect(migrated, "v1 atalakitas");
  assert(EEPROM.writes > 0);                              // egyszer ir
  assert(EEPROM.cells[AT_EE_ADDR + 2] == AT_EE_VERSION);  // mar v2

  // 3. Masodik boot: a v2 rekordot olvassa, semmit nem ir ujra, es a VUK
  //    tovabbra is a gepen behangolt ertek.
  EEPROM.writes = 0;
  AnalogThresholdsLoad();
  expect(migrated, "masodik boot");
  assert(EEPROM.writes == 0);

  // 4. Serult checksum: nem bizunk a rekordban, tehat a VUK-ot sem vesszuk
  //    at belole - keptalalgatas helyett alapertek.
  writeRecord(AT_EE_VERSION_LEGACY, ANALOG_SENSOR_COUNT, v1, false);
  AnalogThresholdsLoad();
  expect(defaults, "serult checksum");
  assert(EEPROM.writes == 0);

  // 5. Mas szenzorszam: az elrendezes nem egyezik, nincs atalakitas.
  writeRecord(AT_EE_VERSION_LEGACY, ANALOG_SENSOR_COUNT - 1, v1);
  AnalogThresholdsLoad();
  expect(defaults, "mas szenzorszam");
  assert(EEPROM.writes == 0);

  // 6. A LEGFONTOSABB: egy mar v2-es, a szerviz menuben behangolt rekordot
  //    semmi nem lapithat vissza az alapertekre. Kulonben minden boot
  //    eldobna a gepen elvegzett hangolast.
  const uint16_t tuned[] = {55, 56, 57, 58, 59, 120};
  writeRecord(AT_EE_VERSION, ANALOG_SENSOR_COUNT, tuned);
  AnalogThresholdsLoad();
  expect(tuned, "behangolt v2 rekord");
  assert(EEPROM.writes == 0);

  // 7. Ervenytelen (10 bitbe nem fero) tarolt ertek: arra a szenzorra
  //    alapertek jar, a tobbit nem ronthatja el.
  const uint16_t rossz[] = {90, 90, 90, 90, 90, 5000};
  writeRecord(AT_EE_VERSION_LEGACY, ANALOG_SENSOR_COUNT, rossz);
  AnalogThresholdsLoad();
  expect(defaults, "ervenytelen tarolt ertek");

  // 8. Amit az atalakitas kiirt, azt a sajat olvasonk ervenyesnek latja
  //    (magic, verzio, szenzorszam, checksum) - nem hagyunk felig kesz
  //    rekordot az EEPROM-ban.
  writeRecord(AT_EE_VERSION_LEGACY, ANALOG_SENSOR_COUNT, v1);
  AnalogThresholdsLoad();
  uint16_t visszaolvasott[ANALOG_SENSOR_COUNT];
  for (unsigned i = 0; i < ANALOG_SENSOR_COUNT; i++) visszaolvasott[i] = 0;
  assert(AnalogThresholdsReadRecord(AT_EE_VERSION, visszaolvasott) == HIGH);
  expect(migrated, "az atalakitas utani rekord");
  for (unsigned i = 0; i < ANALOG_SENSOR_COUNT; i++) {
    assert(visszaolvasott[i] == migrated[i]);
  }

  std::cout << "Analog thresholds: blank EEPROM, v1->v2 conversion keeping the "
      "VUK, idempotence, bad checksum, sensor-count change, tuned v2 record "
      "and out-of-range values PASS\n";
}
'''

with tempfile.TemporaryDirectory(prefix="cnc-analog-thr-") as temp:
    root = Path(temp)
    cpp = root / "analog_thresholds.cpp"
    cpp.write_text(code, encoding="utf-8")
    exe = root / ("analog_thresholds.exe" if os.name == "nt" else "analog_thresholds")
    compiler = shutil.which("c++") or shutil.which("g++") or shutil.which("clang++")
    if compiler:
        subprocess.run([compiler, "-std=c++14", str(cpp), "-o", str(exe)], check=True)
    elif os.name == "nt":
        vcvars = (Path(os.environ.get("ProgramFiles", "C:/Program Files")) /
                  "Microsoft Visual Studio/2022/Community/VC/Auxiliary/Build/vcvars64.bat")
        if not vcvars.is_file():
            raise SystemExit("Install GCC, Clang or Visual Studio 2022 Community")
        command = (f'call "{vcvars}" >nul && cl /nologo /EHsc /std:c++14 '
                   f'/Fe:"{exe}" /Fo:"{root / "analog_thresholds.obj"}" "{cpp}"')
        subprocess.run(command, shell=True, cwd=root, check=True)
    else:
        raise SystemExit("Install GCC or Clang")
    subprocess.run([str(exe)], check=True)
