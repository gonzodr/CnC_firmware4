"""Run focused rack/route regressions against the extracted firmware."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from run_ballstack_model import ROOT, generate


MODEL = (ROOT / "test/ballstack_model_runtime.cpp").read_text(encoding="utf-8")
RUNTIME = MODEL.split("void fixedCases()", 1)[0] + r"""
#include <cassert>

void mask(uint8_t present) {
 for(int i=0;i<5;i++) adc[i]=(present&(1U<<i))?2:260;
}

void scanFor(unsigned long duration) {
 const unsigned long start=clockNow;
 while(clockNow-start<duration){UpdateBallTrough();clockNow+=10;}
}

// Keep the plant and shooter honest, overriding only the reported optics.
void falseFullFrom(int start, int end, int total) {
 for(int t=0;t<total;t+=10) {
  updatePlant();
  if(t>=start&&t<end)mask(31);
  UpdateBallTrough();Multiball();Ballhandler();Ballsave();clockNow+=10;
 }
}

int main() {
 // Dec 9: do not end a live ball or overfill two-ball play on false 5/5.
 reset(4,1);falseFullFrom(0,1000,2500);
 assert(!nextMessages&&!feedCommands&&BIS==4&&!troughFaultCode&&!troughFullPending);
 reset(4,1);BIP=2;AutoKick=true;manual=false;multiball=1;save(30000);laneDelay=180;
 falseFullFrom(1300,2100,4200);
 assert(feedCommands==1&&physical[P]==2&&BIS==3&&!troughFaultCode&&!BallSavesPending());

 // A false 5/5 starts either side of the opening stock confirmation.
 for(int at:{100,700}) {
  reset(5);firstplay=true;ballDrainArmed=false;
  falseFullFrom(at,5000,5000);
  assert(troughFullConflict&&troughFaultCode==6&&feedCommands==1&&physical[P]==1);
  runFor(1200);assert(BIS==4&&!troughFaultCode&&!troughFullConflict);
  drain(1);runFor(3500);
  assert(feedCommands==2&&physical[P]==1&&!nextMessages);
 }
 // A replacement may settle at 4/5 while still parked in the lane.
 reset(5);AutoKick=true;manual=false;save(10000);
 falseFullFrom(700,5000,5000);
 assert(troughFullConflict&&troughFaultCode==6&&feedCommands==1&&physical[P]==1);
 runFor(1200);assert(BIS==4&&!troughFaultCode&&!troughFullConflict);

 // A contradiction invalidates even a 60 ms witness from before the fault.
 reset(5);firstplay=true;ballDrainArmed=false;
 for(int t=0;t<5000;t+=10){
  updatePlant();if(t>=100)mask(t<700?0:31);
  UpdateBallTrough();Ballhandler();clockNow+=10;
 }
 assert(troughSafetyFaultLatched&&troughFaultCode==4&&!troughDepartureSeen&&feedCommands==1);
 runFor(1000);assert(troughDepartureSeen&&troughSafetyFaultLatched);
 drain(1);runFor(3200);assert(!troughSafetyFaultLatched&&feedCommands==2);

 reset(5);firstplay=true;ballDrainArmed=false;feedDelay=600000;
 runFor(2200);assert(troughFaultCode==6);
 mask(3);scanFor(510);assert(troughSafetyFaultLatched&&troughFaultCode==4);
 assert(!BeginTroughFeedFor(1));

 // Ongoing playfield hits veto a full rack. Quiet recovery pays exactly once.
 reset(4,1);save(700);mask(31);
 for(int i=0;i<5;i++){HoldFullRackDecisions(clockNow);scanFor(400);Ballhandler();}
 assert(!feedCommands&&!nextMessages&&BIS==4);
 move(P,R);runFor(3000);
 assert(feedCommands==1&&physical[P]==1&&!nextMessages);

 reset(4,1);
 // A0 begins inside the dead band and cannot establish a full rack.
 ResetTrustedTroughForNewGame();
 mask(0x1F);adc[0]=30;scanFor(800);
 assert(!trustedTroughInitialized&&!troughObservedConfirmed);
 adc[0]=2;scanFor(510);assert(BIS==5&&TroughTrustedPhysicalMatch());

 reset(4,1);mask(0x1F);scanFor(80);mask(0x0F);scanFor(700);
 assert(BIS==4&&!BallTroughCollected()&&!troughSafetyFaultLatched); // A4 spike.
 mask(0x17);scanFor(600);
 assert(BIS==4&&!TroughTrustedPhysicalMatch()&&troughFaultCode==1&&!troughSafetyFaultLatched);
 mask(0x0F);scanFor(510);assert(TroughTrustedPhysicalMatch());

 // Both equal-popcount masks remain unqualified. A plausible prefix gets
 // a fresh 500 ms after the last edge even if repeated at the same time.
 reset(3,2);mask(0x15);scanFor(380);mask(0x19);scanFor(370);
 mask(0x07);for(int i=0;i<200;i++)UpdateBallTrough();
 assert(!TroughTrustedPhysicalMatch());
 scanFor(500);assert(!troughObservedConfirmed);
 UpdateBallTrough();assert(TroughTrustedPhysicalMatch());

 // An elapsed interval with no scans cannot confirm a full rack.
 reset(4,1);mask(0x1F);scanFor(480);clockNow+=140;
 assert(!TroughTrustedPhysicalMatch());UpdateBallTrough();scanFor(480);
 assert(BIS==4&&!BallTroughCollected());scanFor(450);
 assert(troughFullPending&&!BallTroughCollected());scanFor(510);
 assert(BIS==5&&BallTroughCollected());clockNow+=100;
 assert(!BallTroughCollected());

 // A brief closure still invalidates the immediate feed decision.
 reset(4,1);plantEnabled=false;sampledLane=true;scanFor(10);
 sampledLane=false;scanFor(10);assert(!BeginTroughFeedFor(2));
 scanFor(30);assert(BeginTroughFeedFor(2));

 // Actual 3 -> 5 returns arrive in one accepted stock event.
 reset(3,2);BIP=2;save(10000);mask(0x1F);scanFor(510);
 assert(BIS==3&&troughFullPending&&pendingBallSaves==0);
 scanFor(700);assert(BIS==5&&pendingBallSaves==2);
 scanFor(700);assert(pendingBallSaves==2);

 // Cabinet Dec 14: a real serve and launch, but every opto stays occupied.
 // The unchanged stock cannot count as a return or earn a replacement.
 reset(5);firstplay=true;ballDrainArmed=false;Ballhandler();
 for(int i=0;i<650;i++){
  updatePlant();mask(0x1F);UpdateBallTrough();Ballhandler();clockNow+=10;
 }
 assert(feedCommands==1&&launchCommands==1&&physical[R]==4&&physical[P]==1);
 assert(troughLaneArrivalSeen&&!troughDepartureSeen&&troughFaultCode==TROUGH_RECHECK_CODE);
 assert(!BallSavesPending()&&nextMessages==0&&endMessages==0);
 // A valid lower count reconciles that same serve without another pulse.
 mask(0x0F);scanFor(510);Ballhandler();
 assert(BIS==4&&TroughTrustedPhysicalMatch()&&troughFaultCode==0&&feedCommands==1);
 // A subsequent real return can still earn and use the normal ball save.
 move(P,R);runFor(2500);
 assert(feedCommands==2&&physical[P]==1&&pendingBallSaves==0);

 // The old A4 ADC value 57 can impersonate a return at the old threshold.
 // Two subsequent empty positions after a pulse then contradict that feed.
 reset(4,1);for(int i=0;i<5;i++)analogThreshold[i]=100;
 mask(0x0F);adc[4]=57;scanFor(1020);assert(BIS==5);
 plantEnabled=false;
 assert(BeginTroughFeedFor(2)&&BIS==5);
 mask(0x07);adc[3]=136;adc[4]=185;scanFor(90);
 sampledLane=true;scanFor(2400);
 assert(troughSafetyFaultLatched&&troughFaultCode==4&&BIS==5);
 assert(!BeginTroughFeedFor(1)&&!BeginTroughFeedFor(3)&&!BeginTroughFeedFor(4));
 BIP=3;save(10000);pendingBallSaves=1;pendingDaveSaves=1;troughSaveReserved=true;
 mask(0x1F);scanFor(1800);
 assert(troughSafetyFaultLatched&&!BallTroughCollected()); // Shooter still occupied.
 sampledLane=false;scanFor(600);
 assert(troughSafetyFaultLatched&&troughFullConflict);
 mask(0x0F);scanFor(510);mask(0x1F);scanFor(600);
 assert(TroughTrustedPhysicalMatch()&&troughFaultCode==0&&shoot==0);
 assert(pendingBallSaves==1&&pendingDaveSaves==1&&!troughSaveReserved);
 assert(ballDrainArmed&&nextMessages==0&&endMessages==0);
 for(int i=0;i<5;i++)analogThreshold[i]=30;

 // The second cabinet game had already sent NEXT when A4 went empty.
 reset(5);firstplay=true;ball=2;ballDrainArmed=false;
 summaryWaitActive=true;summaryWaitStartedAt=clockNow;
 mask(0x0F);scanFor(510);
 assert(BIS==5&&troughSafetyFaultLatched&&troughFaultCode==2);
 mask(0x1F);scanFor(1000);assert(!TroughTrustedPhysicalMatch()); // Delay before recheck.
 physical[H]=1;scanFor(1000);assert(troughSafetyFaultLatched); // VUK still occupied.
 physical[H]=0;scanFor(10);assert(TroughTrustedPhysicalMatch()&&troughFaultCode==0);
 Ballhandler();
 assert(firstplay&&summaryWaitActive&&ball==2&&troughFeedSeq==0&&nextMessages==0);
 summaryWaitActive=false;plantEnabled=false;Ballhandler();
 assert(troughFeedSeq==0);scanFor(TROUGH_SETTLE_MS);Ballhandler();
 assert(troughFeedSeq==1&&ball==2&&nextMessages==0);

 // A ball that was already live still goes through one normal drain
 // confirmation after the rack is restored.
 reset(4,1);mask(0x07);scanFor(510);assert(troughFaultCode==2);
 mask(0x1F);scanFor(1510);assert(TroughTrustedPhysicalMatch());
 Ballhandler();assert(nextMessages==0);
 scanFor(TROUGH_SETTLE_MS);Ballhandler();assert(nextMessages==0);
 scanFor(BALL_DRAIN_CONFIRM_MS);Ballhandler();Ballhandler();
 assert(nextMessages==1&&summaryWaitActive&&ball==2);

 // A fault during the opening serve cannot charge the player for a ball
 // that was never witnessed at the shooter lane.
 reset(5);firstplay=true;ballDrainArmed=false;plantEnabled=false;
 assert(BeginTroughFeedFor(1));mask(0x07);scanFor(810);
 assert(troughFaultCode==4&&troughSafetyFaultLatched&&!firstplay);
 mask(0x1F);scanFor(1500);
 assert(TroughTrustedPhysicalMatch()&&firstplay&&!ballDrainArmed);
 Ballhandler();assert(troughFeedSeq==1);
 scanFor(TROUGH_SETTLE_MS);
 Ballhandler();
 assert(troughFeedSeq==2&&ball==1&&nextMessages==0&&endMessages==0);

 // A return to a partial rack cannot self-clear a fault. The legacy
 // service-abort path still owns recovery while in service.
 reset(4,1);mask(0x07);scanFor(510);
 assert(BIS==4&&troughSafetyFaultLatched&&troughFaultCode==2);
 mask(0x0F);scanFor(2600);assert(!TroughTrustedPhysicalMatch());
 intmon=4;serviceAbortActive=true;mask(0x1F);scanFor(1500);
 assert(troughSafetyFaultLatched);
 serviceAbortFullSince=clockNow-600;
 assert(RecoverTroughAfterService()&&TroughTrustedPhysicalMatch());

 // The held outlane and a brief open bounce leave a single credit. A
 // second outlane can qualify independently while the same save is active.
 reset(3,2);BIP=2;save(1000);
 bool d=false,e=false;unsigned long dAt=0,eAt=0;
 ObserveDaveOutlane(true,&d,&dAt,clockNow);
 ObserveDaveOutlane(false,&d,&dAt,clockNow+5);
 ObserveDaveOutlane(true,&d,&dAt,clockNow+10);
 ObserveDaveOutlane(true,&e,&eAt,clockNow+10);
 assert(expectedSidelaneReturns==2&&pendingDaveSaves==2);
 ExpireDaveReturns(clockNow+DAVE_RETURN_TIMEOUT_MS+20);
 assert(expectedSidelaneReturns==0&&pendingDaveSaves==2);
 std::puts("Rack window, gap, hysteresis, accounting latch, recovery and DAVE edge checks passed.");
}
"""


def main():
    source = (ROOT / "CnC_firmware4.ino").read_text(encoding="utf-8")
    with tempfile.TemporaryDirectory(prefix="cnc-trough-runtime-") as tmp:
        build = Path(tmp)
        cpp = build / "trough_runtime.cpp"
        exe = build / "trough_runtime.exe"
        cpp.write_text(generate(source, RUNTIME), encoding="utf-8")
        compiler = shutil.which("c++") or shutil.which("g++") or shutil.which("clang++")
        if compiler:
            subprocess.run([compiler, "-std=c++14", str(cpp), "-o", str(exe)], check=True)
        elif os.name == "nt":
            vcvars = Path(os.environ["ProgramFiles"]) / (
                "Microsoft Visual Studio/2022/Community/VC/Auxiliary/Build/vcvars64.bat")
            command = f'call "{vcvars}" >nul && cl /nologo /EHsc /std:c++14 /Fe:"{exe}" "{cpp}"'
            subprocess.run(command, shell=True, cwd=build, check=True)
        else:
            raise SystemExit("Install GCC or Clang")
        subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    main()
