"""Compile the actual flipper handlers with deterministic held-button tests.

Run with Python and GCC/Clang, or Visual Studio 2022 Community on Windows.
No board is accessed. Build outputs live in a temporary directory.
"""
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

SOURCE = Path(__file__).resolve().parents[1] / "CnC_firmware4.ino"
source = SOURCE.read_text(encoding="utf-8")

def function(name):
    match = re.search(r"^(?:void|boolean) " + name + r"\([^\n]*\) \{", source, re.M)
    assert match, name
    opening = source.index("{", match.start())
    depth, end = 1, opening + 1
    while depth:
        if source[end] == "{": depth += 1
        if source[end] == "}": depth -= 1
        end += 1
    return source[match.start():end]

# The UI early return skips the button handlers. Its outputs must already
# be off before serial, audio or service I/O can delay the main loop.
loop = function("loop")
assert loop.index("EnforceFlipperState();") < loop.index("CoilGuardReport();")
assert loop.count("EnforceFlipperState();") == 2
assert "DisableFlippers();" in function("DisableGameplayCoilsForService")
drain = function("Ballhandler").split("//// Nextball", 1)[1]
assert drain.index("DisableFlippers();") < drain.index('Serial.println("End");')

names = ["FlipperGameplayAllowed", "DisableFlippers", "EnforceFlipperState",
         "Left_Flipper", "Right_Flipper"]
code = r'''
#include <cassert>
#include <iostream>
#define LOW 0
#define HIGH 1
using boolean = bool;
constexpr int leftFlipperBat=0, rightFlipperBat=1;
constexpr int leftFlipperButton=2, rightflipperButton=3;
int outputs[2]={LOW,LOW}, buttons[4]={HIGH,HIGH,LOW,LOW};
unsigned long now=1000, flipltimer=0, fliprtimer=0;
unsigned long millis() { return now; }
int SimDigitalRead(int pin) { return buttons[pin]; }
void digitalWrite(int pin,int value) { outputs[pin]=value; }
boolean flipl=LOW, flipr=LOW, summaryWaitActive=LOW, firstplay=LOW, ballTilted=LOW;
int intmon=0;
bool munchies=false, standalone=false, mayhem=false, mayhemPlaying=true;
boolean MunchiesOwnsGameLoop() { return munchies; }
boolean StandaloneMunchiesOwnsGameLoop() { return standalone; }
boolean MayhemOwnsGameLifecycle() { return mayhem; }
boolean MayhemScoringEnabled() { return mayhemPlaying; }
'''
code += "\n" + "\n".join(function(n).split("{", 1)[0].strip() + ";" for n in names)
code += "\n" + "\n".join(function(n) for n in names)
code += r'''
void on() { assert(outputs[0]==HIGH && outputs[1]==HIGH); }
void off() {
  assert(outputs[0]==LOW && outputs[1]==LOW);
  assert(flipl==LOW && flipr==LOW && flipltimer==0 && fliprtimer==0);
}
void held() { buttons[2]=buttons[3]=LOW; Left_Flipper(); Right_Flipper(); }
void active() {
  intmon=0; summaryWaitActive=firstplay=ballTilted=LOW;
  munchies=standalone=mayhem=false; mayhemPlaying=true;
}
void latched() {
  outputs[0]=outputs[1]=HIGH; flipl=flipr=HIGH;
  flipltimer=fliprtimer=now;
}
int main() {
  active(); held(); on();
  now+=60000; held(); EnforceFlipperState(); on(); // No hold timeout in live play.

  // Reproduce the reported order: drain drops outputs, then the remaining
  // statements in the SAME frame call both held-button handlers again.
  summaryWaitActive=HIGH; firstplay=HIGH;
  DisableFlippers(); held(); off();
  for(int i=0;i<20;i++) { now+=100; held(); EnforceFlipperState(); off(); }
  summaryWaitActive=LOW; held(); off(); // ACK alone is not the next ball.
  firstplay=LOW; held(); on(); // Next physical ball permits held buttons again.

  // Game over in the same frame used to reenergize outputs and then stop
  // visiting Left/Right_Flipper entirely in attract/name-entry mode.
  intmon=2; held(); off();
  for(int mode=1;mode<=4;mode++) {
    active(); intmon=mode; latched();
    EnforceFlipperState(); off(); // UI early return: no handlers needed.
    held(); off();
  }
  active(); summaryWaitActive=HIGH; latched();
  EnforceFlipperState(); off(); // Summary veto independent of firstplay flag.

  active(); held(); on(); ballTilted=HIGH;
  EnforceFlipperState(); held(); off();
  active(); munchies=true; latched(); EnforceFlipperState(); held(); off();
  active(); standalone=true; latched(); EnforceFlipperState(); held(); off();

  // The actual Mayhem coordinator's scoring/presentation permission is
  // retained: live success transitions stay playable; waiting/settle do not.
  active(); mayhem=true; mayhemPlaying=true; held(); EnforceFlipperState(); on();
  mayhemPlaying=false; EnforceFlipperState(); held(); off();

  // No stale latch may resurrect a released button in the next game.
  buttons[2]=buttons[3]=HIGH; active();
  Left_Flipper(); Right_Flipper(); off();
  buttons[2]=LOW; Left_Flipper();
  assert(outputs[0]==HIGH && outputs[1]==LOW);
  now+=101; buttons[2]=HIGH; Left_Flipper();
  assert(outputs[0]==LOW && flipl==LOW);
  std::cout << "Flipper safety: held drain/game-over, UI early return, summary ACK, "
      "tilt, minigames, Mayhem transitions, live holds and latch reset PASS\n";
}
'''

with tempfile.TemporaryDirectory(prefix="cnc-flipper-safety-", ignore_cleanup_errors=True) as temp:
    root = Path(temp)
    cpp = root / "flipper_safety.cpp"
    cpp.write_text(code, encoding="utf-8")
    exe = root / ("flipper_safety.exe" if os.name == "nt" else "flipper_safety")
    compiler = shutil.which("c++") or shutil.which("g++") or shutil.which("clang++")
    if compiler:
        subprocess.run([compiler, "-std=c++14", str(cpp), "-o", str(exe)], check=True)
    elif os.name == "nt":
        vcvars = (Path(os.environ.get("ProgramFiles", "C:/Program Files")) /
                  "Microsoft Visual Studio/2022/Community/VC/Auxiliary/Build/vcvars64.bat")
        if not vcvars.is_file():
            raise SystemExit("Install GCC, Clang or Visual Studio 2022 Community")
        command = (f'call "{vcvars}" >nul && cl /nologo /EHsc /std:c++14 '
                   f'/Fe:"{exe}" /Fo:"{root / "flipper_safety.obj"}" "{cpp}"')
        subprocess.run(command, shell=True, cwd=root, check=True)
    else:
        raise SystemExit("Install GCC or Clang")
    subprocess.run([str(exe)], check=True)
