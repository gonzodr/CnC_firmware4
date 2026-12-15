// Compile on a host to exercise the exact scheduler and output routing.
#include "../ball_search.h"
#include <cassert>
#include <sstream>

#define F(text) text
using __FlashStringHelper = char;
constexpr bool LOW = false, HIGH = true;
constexpr uint8_t NUM_DIGITAL_PINS = 70, PIN_A12 = 66;
constexpr uint8_t leftSlingshotCoil = 29, rightSlingshotCoil = 5;
constexpr uint8_t pop1Coil = 33, pop2Coil = 36, pop3Coil = 32;
constexpr uint8_t ballTroughCoil = 67, shooterlaneCoil = 68;
constexpr uint8_t leftSlingshotSwitch = 31, rightSlingshotSwitch = 4;
constexpr uint8_t pop1Switch = 34, pop2Switch = 35, pop3Switch = 39;
constexpr uint8_t leftFlipperButton = 27, rightflipperButton = 26;
constexpr uint8_t startButton = 47, ballShooterButton = 51, shooterLaneSwitch = 13, d10 = 10;

unsigned long now = 0;
unsigned long millis() { return now; }
bool outputs[NUM_DIGITAL_PINS] = {};
bool inputHeld[NUM_DIGITAL_PINS] = {};
bool guardAllows[NUM_DIGITAL_PINS] = {};
bool sensorLogEnabled = false, switchLogEnabled = true, playAllowed = true;
bool troughObservedConfirmed = true, shooterClear = true, vukBusy = false;
int BIP = 1, BIS = 4, troughObservedCount = 4;
constexpr int TROUGH_BALL_COUNT = 5;
int sensorLogRaw[6] = {};

void digitalWrite(uint8_t pin, bool on) { outputs[pin] = on; }
bool SimDigitalRead(uint8_t pin) { return !inputHeld[pin]; }
bool FlipperGameplayAllowed() { return playAllowed; }
bool TroughTrustedPhysicalMatch() { return troughObservedConfirmed; }
bool ShooterRouteClear(unsigned long) { return shooterClear; }
bool TroughUfoBusy() { return vukBusy; }
bool CoilGuardPulseAllowed(uint8_t pin) { return guardAllows[pin]; }
int rackHolds = 0;
void HoldFullRackDecisions(unsigned long) { ++rackHolds; }

struct TestSerial {
  std::ostringstream stream;
  template<class T> void print(T value) { stream << value; }
  template<class T> void println(T value) { stream << value << '\n'; }
} Serial;

void StopBallSearch(const __FlashStringHelper* reason, bool resetBudget);
#include "../m_ball_search.ino"

void assertOutput(int expected) {
  for (int pin = 0; pin < NUM_DIGITAL_PINS; ++pin) {
    assert(outputs[pin] == (pin == expected));
  }
}

int main() {
  for (bool& ready : guardAllows) ready = true;
  TickBallSearch();
  now = BallSearch::idleMs - 1;
  TickBallSearch();
  assertOutput(-1);
  ObserveBallSearchSwitch(leftFlipperButton, now); // Cabinet taps are not ball hits.
  ++now;
  TickBallSearch();
  assertOutput(leftSlingshotCoil);
  WritePlayfieldCoil(leftSlingshotCoil, LOW); // Regular coil expiry cannot cut the search pulse short.
  assertOutput(leftSlingshotCoil);
  ObserveBallSearchSwitch(leftSlingshotSwitch, now); // Ignore this actuator's bounce.
  assertOutput(leftSlingshotCoil);
  ObserveBallSearchSwitch(pop3Switch, now);
  assertOutput(-1);
  assert(Serial.stream.str().find("BALL_SEARCH,PLAYFIELD_ACTIVITY") != std::string::npos);

  now += BallSearch::idleMs;
  TickBallSearch();
  assertOutput(leftSlingshotCoil);
  const unsigned long leftAt = now;
  now += 11;
  ServiceBallSearchPulse();
  assertOutput(leftSlingshotCoil);
  ++now;
  ServiceBallSearchPulse();
  assertOutput(-1);
  now = leftAt + BallSearch::stepMs;
  guardAllows[rightSlingshotCoil] = false;
  TickBallSearch();
  assertOutput(-1);
  assert(Serial.stream.str().find("BALL_SEARCH,GUARD_SKIP,slingR") != std::string::npos);
  now += BallSearch::stepMs;
  TickBallSearch();
  assertOutput(pop1Coil);
  playAllowed = false; // Tilt, UI or minigame takes control.
  TickBallSearch();
  assertOutput(-1);

  playAllowed = true;
  now += BallSearch::idleMs;
  troughObservedCount = BIS = TROUGH_BALL_COUNT; // Full rack.
  ObserveBallSearchSwitch(leftFlipperButton, now);
  assert(rackHolds == 0);
  ObserveBallSearchSwitch(pop3Switch, now);
  assert(rackHolds == 1);
  TickBallSearch();
  assertOutput(-1);
  troughObservedCount = BIS = 4;
  TickBallSearch();
  for (unsigned round = 0; round < BallSearch::maxRounds; ++round) {
    now += round == 0 ? BallSearch::idleMs : BallSearch::roundMs - 50;
    for (uint8_t index = 0; index < BallSearch::coilCount; ++index) {
      TickBallSearch();
      assertOutput(index == 1 ? -1 : searchCoils[index]);
      now += 50;
      ServiceBallSearchPulse();
      assertOutput(-1);
      if (index + 1 < BallSearch::coilCount) now += BallSearch::stepMs - 50;
    }
  }
  now += BallSearch::roundMs - 50;
  TickBallSearch();
  const auto failure = Serial.stream.str();
  assert(failure.find("BALL_SEARCH,NOT_FOUND") != std::string::npos);
  shooterClear = false;
  TickBallSearch();
  shooterClear = true;
  now += 10 * BallSearch::idleMs;
  TickBallSearch();
  assertOutput(-1);
  assert(Serial.stream.str() == failure);
  ObserveBallSearchSwitch(pop1Switch, now);
  now += BallSearch::idleMs;
  TickBallSearch();
  assertOutput(leftSlingshotCoil);
  troughObservedCount = BIS = 3; // A confirmed change in multiball cancels the pulse.
  TickBallSearch();
  assertOutput(-1);
}
