// Run the actual switch logger with deterministic cabinet inputs and time.
#include <cassert>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#define F(x) x
#define PROGMEM
#define HIGH 1
#define LOW 0
using boolean = bool;
constexpr uint8_t PIN_A12 = 66;
unsigned long clockMs = 1000;
unsigned long millis() { return clockMs; }
uint8_t pgm_read_byte(const uint8_t* value) { return *value; }
int inputs[80];
int intmon = 1;
int lastPlayfieldEdge = -1;
void ObserveBallSearchSwitch(uint8_t pin, unsigned long) { lastPlayfieldEdge = pin; }
int SimDigitalRead(uint8_t pin) { return inputs[pin]; }
struct SerialStub {
  std::ostringstream out;
  void print(uint8_t value) { out << unsigned(value); }
  template<class T> void print(T value) { out << value; }
  template<class T> void println(T value) { print(value); out << '\n'; }
  void println() { out << '\n'; }
} Serial;
#include "../k_switch_log.ino"

int main() {
  for (int& value : inputs) value = HIGH;
  inputs[PIN_A12] = LOW;
  StartSwitchLog();
  std::string baseline = Serial.out.str();
  assert(baseline.find("SWITCH_LOG,STARTED,4:1,") == 0);
  assert(baseline.find(",66:0\n") != std::string::npos);
  assert(SWITCH_LOG_COUNT == 34);
  Serial.out.str("");
  ServiceSwitchLog();
  assert(Serial.out.str().empty()); // Idle produces no serial traffic.

  inputs[27] = LOW;
  clockMs = 1005;
  ServiceSwitchLog();
  assert(Serial.out.str() == "SW,27,0,1005\n");
  inputs[27] = HIGH;
  clockMs = 1006;
  ServiceSwitchLog();
  assert(Serial.out.str() == "SW,27,0,1005\n"); // Minimum scan interval.
  inputs[PIN_A12] = HIGH;
  clockMs = 1010;
  ServiceSwitchLog();
  assert(Serial.out.str() == "SW,27,0,1005\nSW,27,1,1010\nSW,66,1,1010\n");
  ServiceSwitchLog();
  assert(Serial.out.str() == "SW,27,0,1005\nSW,27,1,1010\nSW,66,1,1010\n");

  StopSwitchLog();
  std::string stopped = Serial.out.str();
  inputs[27] = LOW;
  clockMs = 1020;
  ServiceSwitchLog();
  assert(Serial.out.str() == stopped);
  assert(stopped.find("SWITCH_LOG,STOPPED\n") != std::string::npos);
  Serial.out.str("");
  StartSwitchLog();
  assert(Serial.out.str().find(",27:0,") != std::string::npos);
  Serial.out.str("");
  ServiceSwitchLog();
  assert(Serial.out.str().empty()); // Restart captures a fresh baseline.
  StopSwitchLog();
  Serial.out.str("");
  intmon = 0;
  clockMs += 5;
  ServiceSwitchLog();
  inputs[34] = LOW;
  clockMs += 5;
  ServiceSwitchLog();
  assert(lastPlayfieldEdge == 34);
  assert(Serial.out.str().empty()); // The search scanner doesn't turn logging on.
  std::cout << "Switch logger: baseline, pin IDs, transitions, rate limit, idle, stop/restart PASS\n";
}
