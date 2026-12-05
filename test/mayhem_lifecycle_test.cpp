// Executes the actual challenge coordinator with deterministic cabinet stubs.
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <sstream>
#define F(x) x
#define HIGH 1
#define LOW 0
#define PROGMEM
typedef bool boolean;
unsigned long clockMs = 1000;
unsigned long millis() { return clockMs; }
uint8_t pgm_read_byte(const uint8_t* p) { return *p; }
struct SerialStub {
  std::ostringstream out;
  void print(uint8_t n) { out << unsigned(n); }
  template<class T> void print(T n) { out << n; }
  void println(uint8_t n) { out << unsigned(n) << '\n'; }
  template<class T> void println(T n) { out << n << '\n'; }
} Serial;
enum { GAME_MULTIBALL_MAYHEM = 4, WEED_MB_FROM_CHALLENGE = 2,
       TRK_MUS_STRAWBERRY2, TRK_MUS_ROCKFIGHT, TRK_MUS_THAI_STICK,
       TRK_MUS_LABRADOR, TRK_THEME, TRK_JACKPOT,
       leftFlipperBat = 0, rightFlipperBat = 1 };
struct WavStub {
  int themeResumes = 0;
  void trackPause(int) {} void trackLoop(int, int) {} void trackPlayPoly(int) {}
  void trackResume(int track) { if (track == TRK_THEME) themeResumes++; }
} wTrig;
int runningGameMode = GAME_MULTIBALL_MAYHEM, shoot = 0, BIS = 5;
int bisFiveReads = 4, BALL_DRAIN_CONFIRM_READS = 4;
unsigned long bisFiveSince = 0, BALL_DRAIN_CONFIRM_MS = 400;
int player = 1, numofplayers = 1, ball, bonus, bonusx, intmon;
int multiball, multiloopsw, BrdgLowActive, BrdgHighActive, BIP;
int ballsaversw, sidelaneBallsaverSw, maxBallSw, troughExpectedSidelaneArrival, firstplay;
unsigned long ballsavetimer, ballsavetime, highLoopArmT;
unsigned long score[5] = {};
int outputs[2] = {HIGH, HIGH}, entries = 0;
void digitalWrite(int pin, int value) { outputs[pin] = value; }
void MIV(boolean) {} void SendData() {} void PlayBakedEffectOnce(uint8_t) {}
void ResetPendingBallSaves() {}
boolean StartWeedMultiball(uint8_t stage, uint8_t context) {
  assert(context == WEED_MB_FROM_CHALLENGE);
  entries++;
  multiball = stage + 1;
  ballsaversw = HIGH;
  // The real entry point must preserve BIP in challenge context.
  return true;
}
void StartMayhemStage(); void StartMayhemIntro(); void FinishMayhemStage(boolean);
void SendMayhemPresentation(); void CompleteMayhemPresentation();
#include "../i_mayhem_mode.ino"

void done(uint16_t session) {
  std::string line = "MAYHEM_DONE," + std::to_string(session);
  HandleMayhemDone(line.c_str());
}
unsigned long jackpot(unsigned long base) {
  if (!MayhemJackpotsEnabled()) return 0;
  unsigned long points = MayhemFinalJackpotNext() ? base * 2 : base;
  score[player] += points;
  MayhemJackpotCollected(points);
  return points;
}
void ready() {
  BIS = 5; bisFiveReads = 4; bisFiveSince = clockMs - 500;
  MayhemUpdate();
  assert(mayhemState == MAYHEM_READY);
  clockMs += 5000;
  MayhemUpdate();
  assert(mayhemState == MAYHEM_INTRO && BIP == 0);
  assert(!MayhemJackpotsEnabled());
  done(mayhemPresentationSession);
  assert(mayhemState == MAYHEM_STAGE && BIP == 2);
}

int main() {
  StartMayhemChallenge(); ready();
  for (uint8_t stage = 0; stage < 4; stage++) {
    assert(mayhemStage == stage && BIP == stage + 2);
    assert(mayhemStageDurationMs == 180000UL);
    int oldTarget = BIP;
    BIS = 5 - BIP; // simulate completed physical top-up
    int oldBIS = BIS;
    for (int hit = 1; hit <= stage + 3; hit++) {
      assert(jackpot(15000) == (hit == stage + 3 ? 30000UL : 15000UL));
    }
    assert(mayhemState == MAYHEM_JACKPOT);
    assert(mayhemLastJackpotPoints == 30000UL);
    assert(jackpot(15000) == 0); // no counting during transition
    outputs[0] = outputs[1] = HIGH;
    MayhemEnforceSafety();
    assert(outputs[0] == HIGH && outputs[1] == HIGH);
    clockMs += 4000; MayhemUpdate();
    assert(mayhemState == MAYHEM_JACKPOT); // GUI handshake, not immediate switch
    uint16_t previous = mayhemPresentationSession;
    done(previous);
    assert(BIP == oldTarget && BIS == oldBIS); // no full-trough reset on success
    int oldEntries = entries;
    done(previous); // duplicate DONE must not enter twice
    assert(entries == oldEntries);
    if (stage < 3) {
      assert(mayhemState == MAYHEM_INTRO && mayhemStage == stage + 1);
      MayhemEnforceSafety();
      assert(outputs[0] == HIGH && outputs[1] == HIGH);
      clockMs += 5000;
      done(mayhemPresentationSession);
      assert(BIP == oldTarget + 1 && BIS == oldBIS);
      assert(mayhemStateStartedAt == clockMs); // full 180 s AFTER intro
    }
    else {
      assert(mayhemState == MAYHEM_VICTORY);
      done(mayhemPresentationSession);
      assert(mayhemState == MAYHEM_SETTLE && BIP == 0);
    }
  }
  assert(entries == 4 && wTrig.themeResumes == 1);
  BIS = 4; MayhemUpdate(); assert(mayhemState == MAYHEM_SETTLE);
  BIS = 5; bisFiveSince = clockMs - 500;
  MayhemUpdate(); assert(mayhemState == MAYHEM_COMPLETE && intmon == 2);

  // Timeout ends an attempt; only stable full trough releases the next player.
  ResetMayhemForService(); numofplayers = 2; intmon = 0;
  StartMayhemChallenge(); ready();
  jackpot(15000); BIS = 3;
  clockMs = mayhemStateStartedAt + 180000UL;
  assert(jackpot(15000) == 0); // exactly at deadline is too late
  MayhemUpdate(); MayhemEnforceSafety();
  assert(mayhemState == MAYHEM_SETTLE && mayhemStage == 0 && BIP == 0);
  assert(!MayhemScoringEnabled());
  assert(outputs[0] == LOW && outputs[1] == LOW);
  MayhemUpdate(); assert(player == 1);
  BIS = 5; bisFiveSince = clockMs - 500;
  MayhemUpdate(); assert(player == 2 && mayhemState == MAYHEM_WAIT_TROUGH);
  ready(); assert(mayhemStage == 0 && BIP == 2);

  // Missing GUI has bounded fallback, without spending the stage timer.
  ResetMayhemForService(); StartMayhemChallenge();
  MayhemUpdate(); clockMs += 5000; MayhemUpdate();
  assert(mayhemState == MAYHEM_INTRO);
  uint16_t introSession = mayhemPresentationSession;
  clockMs += 15000; MayhemUpdate();
  assert(mayhemState == MAYHEM_STAGE && mayhemStateStartedAt == clockMs);
  done(introSession); assert(mayhemState == MAYHEM_STAGE);
  jackpot(15000); jackpot(15000); jackpot(15000);
  clockMs += 6000; MayhemUpdate();
  assert(mayhemState == MAYHEM_INTRO && mayhemStage == 1);
  uint16_t pending = mayhemPresentationSession;
  HandleMayhemDone("MAYHEM_DONE,0");
  HandleMayhemDone("MAYHEM_DONE,65536");
  HandleMayhemDone("MAYHEM_DONE,1garbage");
  assert(mayhemPresentationSession == pending && mayhemState == MAYHEM_INTRO);
  ResetMayhemForService(); done(pending);
  assert(mayhemState == MAYHEM_IDLE);
  assert(Serial.out.str().find(",0,WIN") != std::string::npos);
  assert(Serial.out.str().find(",0,TIMEOUT") != std::string::npos);
  std::cout << "Mayhem coordinator: continuous four-stage run, 2x final hit, "
               "live flippers, targets, timeout, multiplayer, retries and fallback PASS\n";
}
