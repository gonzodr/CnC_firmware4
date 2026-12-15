// Host contract for the auxiliary serial stream. No ADC reads or writes to
// the gameplay state exist in the logger.
#include <cassert>
#include <cstdint>
#include <string>
#define F(s) s
using boolean = bool;
constexpr bool LOW=false,HIGH=true;
constexpr unsigned long TROUGH_MAX_SAMPLE_GAP_MS=30;
bool sensorLogEnabled=false,troughSampled=true;
unsigned long troughLastSampleAt=10;
uint16_t troughFeedSeq=65535;
uint8_t troughStableMask=31,troughDelivery=3,troughFaultCode=6;
bool shooterRawClosed=true,shooterLaneClosed=true,troughLaneArrivalSeen=true;
bool troughDepartureSeen=true,troughObservedValid=true,troughObservedConfirmed=true;
bool troughFullPending=true,troughHoldActive=true,troughFullConflict=true;
int sensorLogRaw[]={1023,1023,1023,1023,1023,512};
struct FakeUart {
  int room=63;
  std::string line;
  int availableForWrite(){return room;}
  void print(const char* x){line+=x;}
  void print(char x){line+=x;}
  template<class T> void print(T x){line+=std::to_string(x);}
  void println(){line+="\r\n";assert(line.size()<=63);}
  void println(uint16_t x){print(x);println();}
} Serial;
#include "../n_trough_log.ino"
int main(){
  ResetTroughEdgeLog();PollTroughEdgeLog();assert(Serial.line.empty());
  sensorLogEnabled=true;PollTroughEdgeLog();
  assert(Serial.line=="T_EDGE,10,65535,31,14335,0,1023,1023,1023,1023,1023\r\n");
  Serial.line.clear();troughLastSampleAt+=20;PollTroughEdgeLog();
  assert(Serial.line.empty());
  troughLastSampleAt=4294967295UL;PollTroughEdgeLog();
  assert(Serial.line.size()==63&&Serial.line.find(",255,")!=std::string::npos);
  Serial.line.clear();Serial.room=62;
  for(int i=0;i<8;i++){
    troughLastSampleAt=100+i*10;troughStableMask=i;
    PollTroughEdgeLog();assert(Serial.line.empty());
  }
  Serial.room=63;
  for(int i=0;i<6;i++){
    PollTroughEdgeLog();
    assert(Serial.line.find("T_EDGE,"+std::to_string(100+i*10)+",65535,"+std::to_string(i)+",")==0);
    Serial.line.clear();
  }
  PollTroughEdgeLog();assert(Serial.line=="T_EDGE_LOST,2\r\n");
  Serial.line.clear();PollTroughEdgeLog();assert(Serial.line.empty());
}
