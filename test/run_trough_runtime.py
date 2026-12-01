"""Compile the actual trough functions with deterministic ADC/time inputs."""
from pathlib import Path
import sys
import os
import shutil
import subprocess
import tempfile

_temporary = tempfile.TemporaryDirectory(prefix="cnc-trough-runtime-")
root = Path(_temporary.name)
source_path = (Path(sys.argv[1]) if len(sys.argv) > 1 else
               Path(__file__).resolve().parents[1] / "CnC_firmware4.ino")
source = source_path.read_text(encoding="utf-8")
def function(name):
    import re
    found = re.search(r"^(?:void|boolean|uint16_t) " + name + r"\([^\n]*\) \{", source, re.M)
    assert found, name
    start = found.start()
    pos = source.index("{", start)
    depth = 1
    end = pos + 1
    while depth:
        if source[end] == "{": depth += 1
        if source[end] == "}": depth -= 1
        end += 1
    return source[start:end]

names = ["ResetBallDrainQualification", "ResetTroughSensorFilters",
         "ResetTrustedTroughForNewGame", "FilterTroughPresence", "DecodeTroughStableMask",
         "SampleTroughSensors", "SetTroughFault", "ClearTroughFault",
         "ReconcileTrustedTrough", "TroughTrustedPhysicalMatch",
         "UpdateTrustedTroughFromStableMask", "MIV"]
if "boolean TroughSensorsSettled(" in source:
    names.append("TroughSensorsSettled")
globals_start = source.index("const uint8_t BALL_DRAIN_CONFIRM_READS")
globals_end = source.index("// Kapcsolhato, gepjatek kozben is futo CSV-szeru diagnosztika.", globals_start)
code = '''#include <cstdint>
#include <cstdio>
using boolean = bool;
constexpr bool LOW=false, HIGH=true;
int BIS=4;
bool BallReadState=false;
int multiball=1;
bool ballsaversw=false;
unsigned long clockNow=0, blinkPrev=0;
unsigned long millis() { return clockNow; }
int adc[5]={0,0,0,0,900};
int ball1,ball2,ball3,ball4,ball5;
int ballPresent1,ballPresent2,ballPresent3,ballPresent4,ballPresent5;
int sensorLogRaw[6];
uint8_t sensorLogRawBIS;
uint16_t analogThreshold[6]={100,100,100,100,100,100};
constexpr int PIN_A0=0,PIN_A1=1,PIN_A2=2,PIN_A3=3,PIN_A4=4;
int AnalogSensorReadStable(int pin) { return adc[pin]; }
bool BallDrainTemporarilyBlocked() { return false; }
void Blinktimer() {
  if(clockNow-blinkPrev>=1000) { blinkPrev=clockNow; BallReadState=!BallReadState; }
}
'''
code += source[globals_start:globals_end]
code += "\n" + "\n".join(function(n).split("{", 1)[0].strip()+";" for n in names)
code += "\n" + "\n".join(function(n) for n in names)
condition_start = source.index("if (BIS == 5 && bisFiveReads >= BALL_DRAIN_CONFIRM_READS")
condition_end = source.index(") {", condition_start)
condition = source[condition_start + 4:condition_end]
code += "\nbool ready() { return " + condition + "; }\n"
multi_start = source.index("if (multiball != 0 && ballsaversw == LOW && BIS >= 4")
multi_end = source.index(") {", multi_start)
code += "\nbool multiReady() { return " + source[multi_start + 4:multi_end] + "; }\n"
code += '''
void setup(int stored) {
  ResetTrustedTroughForNewGame();
  BIS=stored; trustedTroughInitialized=HIGH; troughArrivalArmed=HIGH; ballDrainArmed=HIGH;
  blinkPrev=0; BallReadState=false;
  for(int i=0;i<5;i++) adc[i]=(i<stored)?0:900;
}
int main() {
  setup(4);
  // Four balls stored. A4 goes falsely low, then recovers before the
  // normal drain decision. No actual ball has returned to the trough.
  bool falseDrain=false;
  for(clockNow=1000;clockNow<=2200;clockNow+=10) {
    adc[4]=(clockNow>=1100 && clockNow<1950)?0:900;
    MIV(LOW);
    if(clockNow>=1950 && ready()) { falseDrain=true; break; }
  }
  std::printf("A4 recovered at 1950ms; drain=%d at %lums; BIS=%d mask=%u\\n",
      falseDrain,clockNow,BIS,troughStableMask);
  // A4 alone must not end two-ball multiball (3 balls stored).
  setup(3);
  adc[3]=900; adc[4]=0;
  for(clockNow=3000;clockNow<=6000;clockNow+=10) MIV(HIGH);
  bool twoBallRejected=(BIS==3 && !ready() && troughObservedValid==LOW);
  std::printf("Two-ball multiball, only A4 falsely low: BIS=%d mask=%u rejected=%d\\n",
      BIS,troughStableMask,twoBallRejected);
  setup(4);
  bool shortSpikeRejected=true;
  for(clockNow=1000;clockNow<=2500;clockNow+=10) {
    adc[4]=(clockNow>=1100 && clockNow<1180)?0:900;
    MIV(LOW);
    if(ready() || BIS!=4) shortSpikeRejected=false;
  }
  std::printf("80ms A4 spike rejected=%d\\n",shortSpikeRejected);
  setup(4);
  bool realDrain=false;
  for(clockNow=1000;clockNow<=3000;clockNow+=10) {
    adc[4]=(clockNow>=1100)?0:900;
    MIV(LOW);
    if(ready()) { realDrain=true; break; }
  }
  std::printf("Real final return accepted=%d at %lums\\n",realDrain,clockNow);
  setup(3);
  bool fastMultiDrain=false;
  for(clockNow=1000;clockNow<=3500;clockNow+=10) {
    // Both remaining balls return in one observation window (3 -> 5).
    adc[3]=adc[4]=(clockNow>=1100)?0:900;
    MIV(LOW);
    if(ready()) { fastMultiDrain=true; break; }
  }
  std::printf("Two-ball multiball simultaneous real returns accepted=%d\\n",fastMultiDrain);
  setup(4);
  for(clockNow=1000;clockNow<=1750;clockNow+=10) {
    adc[4]=(clockNow>=1100)?0:900;
    MIV(LOW);
  }
  clockNow=2400;
  bool staleVeto=!ready();
  MIV(LOW);
  bool gapRestarted=!ready();
  std::printf("Old full-trough sample vetoed=%d; confirmation restarted after gap=%d\\n",
      staleVeto,gapRestarted);
  setup(4);
  for(clockNow=1000;clockNow<=1800;clockNow+=10) MIV(HIGH);
  bool realMultiEnd=multiReady();
  clockNow=2000;
  bool oldMultiVeto=!multiReady();
  std::printf("Real single-ball continuation ends multiball=%d; old snapshot vetoed=%d\\n",
      realMultiEnd,oldMultiVeto);
  return (!falseDrain && twoBallRejected && shortSpikeRejected && realDrain &&
      fastMultiDrain && staleVeto && gapRestarted && realMultiEnd && oldMultiVeto) ? 0 : 1;
}
'''
(root / "trough_runtime.cpp").write_text(code, encoding="utf-8")
print("Prepared exact-source trough runtime reproduction")

cpp = root / "trough_runtime.cpp"
exe = root / ("trough_runtime.exe" if os.name == "nt" else "trough_runtime")
compiler = shutil.which("c++") or shutil.which("g++") or shutil.which("clang++")
if compiler:
    subprocess.run([compiler, "-std=c++14", str(cpp), "-o", str(exe)], check=True)
elif os.name == "nt":
    vcvars = (Path(os.environ.get("ProgramFiles", "C:/Program Files")) /
              "Microsoft Visual Studio/2022/Community/VC/Auxiliary/Build/vcvars64.bat")
    if not vcvars.is_file():
        raise SystemExit("Install a C++ compiler (GCC, Clang or Visual Studio Community)")
    command = (f'call "{vcvars}" >nul && cl /nologo /EHsc /std:c++14 '
               f'/Fe:"{exe}" /Fo:"{root / "trough_runtime.obj"}" "{cpp}"')
    subprocess.run(command, shell=True, cwd=root, check=True)
else:
    raise SystemExit("Install a C++ compiler (GCC or Clang)")
subprocess.run([str(exe)], check=True)
