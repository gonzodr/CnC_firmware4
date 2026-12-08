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

int main() {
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
 assert(BIS==5&&BallTroughCollected());clockNow+=100;
 assert(!BallTroughCollected());

 // A brief closure still invalidates the immediate feed decision.
 reset(4,1);plantEnabled=false;sampledLane=true;scanFor(10);
 sampledLane=false;scanFor(10);assert(!BeginTroughFeedFor(2));
 scanFor(30);assert(BeginTroughFeedFor(2));

 // Actual 3 -> 5 returns arrive in one accepted stock event.
 reset(3,2);BIP=2;save(10000);mask(0x1F);scanFor(510);
 assert(BIS==5&&pendingBallSaves==2);
 scanFor(700);assert(pendingBallSaves==2);

 // The old A4 ADC value 57 can impersonate a return at the old threshold.
 // Two subsequent empty positions after a pulse then contradict that feed.
 reset(4,1);for(int i=0;i<5;i++)analogThreshold[i]=100;
 mask(0x0F);adc[4]=57;scanFor(510);assert(BIS==5);
 plantEnabled=false;
 assert(BeginTroughFeedFor(2)&&BIS==5);
 mask(0x07);adc[3]=136;adc[4]=185;scanFor(90);
 sampledLane=true;scanFor(2400);
 assert(troughSafetyFaultLatched&&troughFaultCode==4&&BIS==5);
 assert(!BeginTroughFeedFor(1)&&!BeginTroughFeedFor(3)&&!BeginTroughFeedFor(4));
 sampledLane=false;mask(0x1F);scanFor(1200);
 assert(!RecoverTroughAfterService()&&!BallTroughCollected());
 serviceAbortActive=true;serviceAbortFullSince=clockNow-600;
 assert(RecoverTroughAfterService()&&TroughTrustedPhysicalMatch());
 for(int i=0;i<5;i++)analogThreshold[i]=30;

 reset(4,1);mask(0x07);scanFor(510);
 assert(BIS==4&&troughSafetyFaultLatched&&troughFaultCode==2);
 mask(0x1F);scanFor(1000);assert(!TroughTrustedPhysicalMatch());
 ResetTrustedTroughForNewGame();scanFor(510);assert(BIS==5&&TroughTrustedPhysicalMatch());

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
