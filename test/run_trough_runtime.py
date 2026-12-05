"""Compile the actual trough functions with deterministic ADC/time inputs."""
from pathlib import Path
import sys
import os
import shutil
import subprocess
import tempfile

_temporary = tempfile.TemporaryDirectory(prefix="cnc-trough-runtime-", ignore_cleanup_errors=True)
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
names += ["SendTroughSafetyState", "LatchTroughSafetyFault", "ServiceTroughSafety",
          "RecoverTroughAfterService", "BeginTroughFeed", "BeginTroughFeedFor",
          "BallDrainTemporarilyBlocked", "ObserveTroughShooter", "ConfirmTroughLaunch"]
names += ["BallSaveActive", "ResetPendingBallSaves", "RecordTroughReturns"]
if "boolean TroughSensorsSettled(" in source:
    names.append("TroughSensorsSettled")
globals_start = source.index("const uint8_t BALL_DRAIN_CONFIRM_READS")
globals_end = source.index("// Kapcsolhato, gepjatek kozben is futo CSV-szeru diagnosztika.", globals_start)
code = '''#include <cstdint>
#include <cstdio>
#include <cassert>
#include <cstring>
#define F(x) x
using boolean = bool;
constexpr bool LOW=false, HIGH=true;
int BIS=4;
bool BallReadState=false;
int multiball=1;
bool ballsaversw=false;
bool ballTilted=false, sidelaneBallsaverSw=false;
int BIP=1;
unsigned long ballsavetimer=0,ballsavetime=10000;
unsigned long clockNow=0, blinkPrev=0;
unsigned long millis() { return clockNow; }
int adc[5]={0,0,0,0,900};
int ball1,ball2,ball3,ball4,ball5;
int ballPresent1,ballPresent2,ballPresent3,ballPresent4,ballPresent5;
int sensorLogRaw[6];
uint8_t sensorLogRawBIS;
uint16_t troughFeedSeq=0;
uint8_t lastTroughFeedReason=0;
boolean shoot=LOW, ufoWheelWaiting=LOW, serviceAbortActive=LOW;
int kick=0, ufoshoot=0, shooterLaneSwitch=13;
bool shooterClosed=false;
unsigned long shoottimer=0, shoottimer2=0, ufoDetectStartedAt=0, serviceAbortFullSince=0;
int SimDigitalRead(int) { return shooterClosed ? LOW : HIGH; }
boolean MunchiesOwnsGameLoop() { return false; }
struct SerialStub {
  int faults=0, recoveries=0;
  void print(const char* value) {
    if(std::strcmp(value,"TROUGH_SAFETY,FAULT,")==0) faults++;
  }
  void println(const char* value) {
    if(std::strcmp(value,"TROUGH_SAFETY,OK")==0) recoveries++;
  }
  template<class T> void print(T) {}
  template<class T> void println(T) {}
} Serial;
// A kuszob itt SZANDEKOSAN 100, nem a firmware mai alapertek (30): ez a
// blokk a 2026-12-03/04-i hibat reprodukalja ugy, AHOGY TORTENT. Az akkori
// 90/100-as kuszob mellett a rogzitett 57-es A4 szint meg golyonak latszott;
// 30-nal (hiszterezis 12, tehat <=18 kell) mar nem tudna occupancy-t csinalni.
// Ha ezt a szamot atirjak, nem ugyanazt a hibat teszteli tovabb.
uint16_t analogThreshold[6]={100,100,100,100,100,100};
constexpr int PIN_A0=0,PIN_A1=1,PIN_A2=2,PIN_A3=3,PIN_A4=4;
int AnalogSensorReadStable(int pin) { return adc[pin]; }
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
multi_start = source.index("if (multiball != 0 && ballsaversw == LOW && pendingBallSaves == 0 && BIS >= 4")
multi_end = source.index(") {", multi_start)
code += "\nbool multiReady() { return " + source[multi_start + 4:multi_end] + "; }\n"
code += '''
void setup(int stored) {
  shoot=LOW; kick=0; shooterClosed=false; serviceAbortActive=LOW;
  troughSafetyFaultLatched=LOW; // Each isolated case seeds a known healthy baseline.
  ResetTrustedTroughForNewGame();
  BIS=stored; trustedTroughInitialized=HIGH; troughArrivalArmed=HIGH; ballDrainArmed=HIGH;
  blinkPrev=0; BallReadState=false;
  for(int i=0;i<5;i++) adc[i]=(i<stored)?0:900;
}
void stable(int stored, unsigned long duration) {
  for(int i=0;i<5;i++) adc[i]=(i<stored)?0:900;
  unsigned long start=clockNow;
  while(clockNow-start<duration) { MIV(HIGH); clockNow+=10; }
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

  // No departure snapshot and no physical shooter witness: do not feed
  // again, but do not permanently disable a legitimate fast return either.
  setup(5); clockNow=10000; stable(5,1000);
  assert(BeginTroughFeedFor(1));
  uint16_t feeds=troughFeedSeq;
  assert(BIS==4 && troughFeedBaselinePending && !troughArrivalArmed);
  shoot=LOW; stable(5,3000);
  assert(!troughSafetyFaultLatched && troughFeedBaselinePending && BIS==4 && !ready());
  ConfirmTroughLaunch(); // No shooter witness: no fabricated departure credit.
  assert(troughFeedBaselinePending);
  for(int reason=1;reason<=4;reason++) assert(!BeginTroughFeedFor(reason));
  assert(troughFeedSeq==feeds);
  stable(4,2000); stable(5,2000);
  assert(!troughSafetyFaultLatched && ready());
  assert(!RecoverTroughAfterService()); // A full pattern alone is not recovery.

  // The recorded failure: after the first phantom save, A3/A4 are empty
  // (136/185 ADC), then fall together to 34/48. Inventory must freeze at
  // the lower-count contradiction, before that second false-full pattern.
  setup(4); clockNow=20000; stable(4,1000);
  // Recorded A4 level 57 is below the occupancy threshold for long enough
  // to look exactly like a real return. This first bad decision cannot be
  // identified from that channel alone; contain its consequences instead.
  adc[4]=57;
  for(int i=0;i<80;i++) { MIV(HIGH); clockNow+=10; }
  assert(BIS==5);
  assert(BeginTroughFeedFor(2));
  shoot=LOW;
  adc[0]=adc[1]=adc[2]=0; adc[3]=136; adc[4]=185;
  for(int i=0;i<220;i++) { MIV(HIGH); clockNow+=10; }
  // Recorded two-ball field: three stored, yet the cache says four.
  assert(troughSafetyFaultLatched && troughFaultCode==2 && BIS==4);
  int reports=Serial.faults;
  clockNow+=2000; ServiceTroughSafety();
  assert(Serial.faults==reports+1);
  ObserveTroughShooter(HIGH); ConfirmTroughLaunch();
  assert(troughSafetyFaultLatched); // A physical launch cannot clear an actual fault.
  adc[2]=0; adc[3]=34; adc[4]=48;
  for(int i=0;i<200;i++) { MIV(HIGH); clockNow+=10; }
  assert(troughSafetyFaultLatched && BIS==4 && !ready());
  assert(!BeginTroughFeedFor(2) && !BeginTroughFeedFor(3) && !BeginTroughFeedFor(4));
  ClearTroughFault(); assert(troughFaultCode==2);

  // Only an explicit service drain + fresh, settled full rack can recover.
  serviceAbortActive=HIGH; serviceAbortFullSince=clockNow-600;
  stable(4,1000); assert(!RecoverTroughAfterService());
  stable(5,1200); shooterClosed=true; assert(!RecoverTroughAfterService());
  shooterClosed=false; serviceAbortFullSince=clockNow-100;
  assert(!RecoverTroughAfterService());
  serviceAbortFullSince=clockNow-600; assert(RecoverTroughAfterService());
  assert(!troughSafetyFaultLatched && !troughFeedBaselinePending && BIS==5 && troughFaultCode==0);
  int recovered=Serial.recoveries;
  clockNow+=2000; ServiceTroughSafety();
  assert(Serial.recoveries==recovered+1); // Lost OK/reconnect heals the GUI too.

  // A new game acquires all five balls before allowing any launch.
  LatchTroughSafetyFault(2,clockNow);
  ResetTrustedTroughForNewGame(); stable(3,1000);
  assert(troughSafetyFaultLatched && !trustedTroughInitialized && !BeginTroughFeedFor(1));
  stable(5,1000); assert(trustedTroughInitialized && BeginTroughFeedFor(1));
  assert(!BeginTroughFeedFor(2));
  shoot=LOW; stable(4,2200);
  assert(!troughSafetyFaultLatched && !troughFeedBaselinePending && troughArrivalArmed);
  assert(BeginTroughFeedFor(2)); shoot=LOW; stable(3,2200);
  assert(BeginTroughFeedFor(4)); shoot=LOW; stable(2,2200);
  assert(!troughSafetyFaultLatched && troughArrivalArmed);
  stable(3,1000); stable(5,1200); // Multiple monotonic multiball returns.
  assert(!troughSafetyFaultLatched && ready());

  // Real cycle: the ball waits on a closed shooter switch while shoot=1.
  // Departure must be sampled and accepted BEFORE the lane opens, not only
  // after a synthetic test clears all blocking states for two seconds.
  for(int i=0;i<5;i++) analogThreshold[i]=30; // Current cabinet defaults.
  setup(5); clockNow=60000; stable(5,1000);
  ballDrainArmed=LOW; // Real new-game/next-ball state, not an already armed fixture.
  assert(BeginTroughFeedFor(1)); shooterClosed=true;
  ObserveTroughShooter(HIGH); stable(4,700);
  assert(shoot && shooterClosed && !troughFeedBaselinePending && troughArrivalArmed);
  assert(!BeginTroughFeedFor(2)); // Occupied lane still prohibits another feed.
  shoot=LOW; shooterClosed=false; ConfirmTroughLaunch();
  stable(5,2200); // Fast return plus the delivery guard and drain qualification.
  assert(!troughSafetyFaultLatched && BIS==5 && ready() && BeginTroughFeedFor(2));

  // A return can coincide with a feed, hiding the intermediate trough count.
  // This feed's independently observed shooter + completed kick is sufficient.
  setup(5); clockNow=70000; stable(5,1000);
  ballDrainArmed=LOW;
  assert(BeginTroughFeedFor(3)); shooterClosed=true;
  ObserveTroughShooter(HIGH); stable(5,600);
  assert(troughFeedBaselinePending && !troughSafetyFaultLatched);
  shoot=LOW; shooterClosed=false; ConfirmTroughLaunch();
  assert(!troughFeedBaselinePending && troughArrivalArmed);
  stable(5,2200);
  assert(!troughSafetyFaultLatched && ready() && BeginTroughFeedFor(2));

  // Three-ball top-up, actual shooter occupancy on EACH feed, then drains.
  setup(5); clockNow=80000; stable(5,1000);
  for(int target=4;target>=2;--target) {
    assert(BeginTroughFeedFor(2));
    shooterClosed=true; ObserveTroughShooter(HIGH); stable(target,1500);
    shoot=LOW; shooterClosed=false; ConfirmTroughLaunch(); stable(target,700);
    assert(!troughSafetyFaultLatched && BIS==target);
  }
  ballsaversw=LOW; multiball=1;
  stable(3,1000); assert(!multiReady());
  stable(4,1000); assert(multiReady()); // Last remaining live ball ends multiball.
  stable(5,1200); assert(ready()); // Final real drain ends the ball.
  std::printf("Actual launch lifecycle: closed-lane baseline, fast ball-save, overlapping "
              "Dave return, three-ball top-up and final drains PASS\\n");
  std::printf("Safety latches: stuck-full launch, mismatch, save/Dave/SpaceCoke veto, "
              "explicit recovery, new game and legitimate multiball PASS\\n");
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
