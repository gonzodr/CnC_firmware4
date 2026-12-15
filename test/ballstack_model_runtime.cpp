// Deterministic physical plant + independent behavioural contracts.
// Firmware bodies are inserted by run_ballstack_model.py without edits.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <algorithm>
#include <string>
#include <vector>
#include <set>
#include <sstream>
#include <stdexcept>
#define F(x) x
using boolean = bool;
constexpr bool LOW=false, HIGH=true;
unsigned long clockNow=10000;
unsigned long millis() { return clockNow; }
int BIS=0, multiball=0;
bool ballsaversw=false;
int adc[5]={0,0,0,0,0}, sensorLogRaw[6];
uint8_t sensorLogRawBIS=0, lastTroughFeedReason=0;
uint16_t troughFeedSeq=0;
boolean shoot=LOW, ufoWheelWaiting=LOW, serviceAbortActive=LOW;
int kick=0, ufoshoot=0;
unsigned long shoottimer2=0, ufoDetectStartedAt=0, serviceAbortFullSince=0;
bool serviceAbortUfoTried=false, serviceAbortShooterTried=false, serviceAbortShooterPulse=false;
unsigned long serviceAbortShooterAt=0;
uint16_t analogThreshold[6]={30,30,30,30,30,100};
constexpr int PIN_A0=0,PIN_A1=1,PIN_A2=2,PIN_A3=3,PIN_A4=4,PIN_A5=5,PIN_A12=12;
constexpr int shooterLaneSwitch=13,ballShooterButton=14,ballTroughCoil=15,shooterlaneCoil=16;
constexpr int leftFlipperBat=17,rightFlipperBat=18,leftSlingshotCoil=19,rightSlingshotCoil=20;
constexpr int pop1Coil=21,pop2Coil=22,pop3Coil=23;
constexpr int ufoCoil=24;
constexpr unsigned long UFO_COIL_PULSE_MS=50;
bool ufoCoilPulseActive=false;
unsigned long ufoCoilPulseStartedAt=0;
UfoEjectGuard ufoEjectGuard;
VukRecoveryState vukRecovery = VUK_RECOVERY_IDLE;
constexpr int LED_BALLSAVE=0,HURRY_ZONE_BALLSAVE=0,GAME_COOP=1,GAME_QUICK=2;
constexpr int TRK_VO_CHONG_EXTRA_BALL_A=1,TRK_CHEECHYEAH=2,TRK_VO_CHEECH_BALL_LAUNCH_A=3;
constexpr int TRK_VO_CHEECH_BALL_SAVE_A=4,TRK_MISSU=5,TRK_LARDASS=6,TRK_BIGJOINT=7,TRK_THEME=8;
constexpr int TRK_MUS_STRAWBERRY2=9,TRK_MUS_ROCKFIGHT=10,TRK_MUS_THAI_STICK=11;
constexpr int TRK_MUS_LABRADOR=12,TRK_MUS_SPACECOKE=13,TRK_DANGER=14,TRK_MELLOWOUT=15;
constexpr int TRK_TILT1=16,TRK_TILT2=17,TRK_TILT3=18;
constexpr unsigned long NORMAL_BALL_SAVE_MS_STANDARD=10000,NORMAL_BALL_SAVE_MS_COOP=5000;
constexpr unsigned long NORMAL_BALL_SAVE_MS_QUICK=15000,SHOOTER_LANE_REKICK_MS=1000,TILT_SETTLE_MS=750;
constexpr int TILT_WARNINGS_ALLOWED=2,UPDATES_PER_SECOND=100;
int BIP=1,ball=1,player=1,numofplayers=1,extraball=0,runningGameMode=0,intmon=0;
bool firstplay=false,startmus=false,maxBallSw=false;
bool AutoKick=false,shooterLaneWasClosed=false,hurryUp=false,initlight=false,Inittable=false,ballTilted=false;
bool tiltContactLatched=false;
unsigned long tiltOpenSince=0,shooterLaneClosedAt=0,kicktimer=0,maxBallSwTimer=0;
unsigned long ballsavetimer=0,ballsavetime=10000,highLoopArmT=0;
int bonusx=0,bonus=0,multiloopsw=0,BrdgLowActive=0,BrdgHighActive=0,tiltWarnings=0;
uint8_t jointStack[5]={},beerCredits[5]={};
unsigned long score[5]={};
namespace Scoring { const int JOINT_POINTS[3]={},JOINT_BONUS[3]={}; }
struct CRGB { static constexpr int Black=0,Red=1; };
int leds[1]={};
bool ledState=false;
struct WavStub {
 void trackPlaySolo(int){} void trackPlayPoly(int){} void stopAllTracks(){}
 void trackPause(int){} void trackLoop(int,int){} void trackResume(int){}
} wTrig;
struct FastStub { void show(){} } FastLED;
bool munchies=false,mayhem=false;
boolean MunchiesOwnsGameLoop(){return munchies;}
boolean MayhemOwnsGameLifecycle(){return mayhem;}
void PlaySpeechRange(int){} void TriggerHurryHit(int){} void PlayBakedEffectOnce(int){}
void DisableFlippers(){} void StopHurryUpLights(){} void StopHurryUpBakedOverlay(){}
void Initlights(){} void inittable(){} void Score(int,int){}
void SendPartyState(){} void SendData(){} void weedmetersend(){} void RestorePartyShotsForPlayer(){}
uint8_t ProgressOwner(){return 1;} uint8_t ScoreOwner(){return 1;}
void StartFullBakedEffect(int,int,bool){} void StopFullBakedEffect(){}
void RunLightEffect(){}
void AbortMunchiesForService(){munchies=false;}
void FinishMayhemStage(boolean){BIP=0;ballsaversw=false;}
void MayhemUpdate(){}
void Blinktimer(){}

// Bins are physical facts; unlike BIS, a command does not move a ball.
enum Bin { R,D,L,P,H,C };
struct Event { unsigned long at; int from,to; };
int physical[6]={5,0,0,0,0,0};
std::vector<Event> events;
bool outputs[25]={},manual=true,tiltSwitch=false;
int feedCommands=0,launchCommands=0,nextMessages=0,endMessages=0,serviceDrainedMessages=0;
int feedDelay=20,laneDelay=170,launchDelay=70,returnDelay=200,weakLaunches=0;
bool plantEnabled=true,noisy=false,edgeBounce=false;
uint32_t randomState=1;
unsigned long transitionAt=0,laneTransitionAt=0,tiltBudget=0;
bool sampledLane=false;
bool returnObscuredDeparture=false, seededOccupiedRoute=false;
unsigned long physicalDepartureAt=0, issuedPulseAt=0, lastPhysicalReturnAt=0;
std::vector<std::string> errors;
std::string trace;
std::set<std::string> seenStates;
std::set<std::pair<int,int>> seenEdges;
void observePhysical(){std::string key;for(int n:physical)key+=std::to_string(n)+",";seenStates.insert(key);}
unsigned rng(){randomState^=randomState<<13;randomState^=randomState>>17;randomState^=randomState<<5;return randomState;}
void fail(const std::string& reason){if(std::find(errors.begin(),errors.end(),reason)==errors.end())errors.push_back(reason);}
void log(const std::string& line){if(trace.size()<10000)trace+=std::to_string(clockNow)+" "+line+"; ";}
void move(int a,int b){
 if(!physical[a]){fail("plant_invalid_move");return;}
 if(a==R && b==D){
  physicalDepartureAt=clockNow;
  if(lastPhysicalReturnAt && lastPhysicalReturnAt-issuedPulseAt<=clockNow-issuedPulseAt)
   returnObscuredDeparture=true;
 }
 if(a==C && b==R){
  lastPhysicalReturnAt=clockNow;
  // The trace can lose the short source witness between scan phase,
  // ADC disturbances and rolling back in before observation.
  if(physicalDepartureAt && clockNow-physicalDepartureAt<=210)
   returnObscuredDeparture=true;
 }
 physical[a]--;physical[b]++;
 if(a==R||b==R)transitionAt=clockNow;
 if(a==L||b==L)laneTransitionAt=clockNow;
 if(a==H)ufoshoot=0; // The simulated UFO owner completes its release.
 int sum=0;for(int n:physical)sum+=n;
 if(sum!=5||physical[D]>1||physical[L]>1||physical[H]>1)fail("physical_conservation");
 seenEdges.insert({a,b});observePhysical();
 log("move "+std::to_string(a)+">"+std::to_string(b));
}
void later(int a,int b,int delayMs){events.push_back({clockNow+static_cast<unsigned long>(delayMs),a,b});}
void updatePlant(){
 for(size_t i=0;i<events.size();){
  if(static_cast<int32_t>(clockNow-events[i].at)<0){i++;continue;}
  Event e=events[i];events.erase(events.begin()+i);
  if((e.to==L&&physical[L])||(e.from==L&&!physical[L])){
   if(e.from==D){e.at=clockNow+20;events.push_back(e);} // Await a blocked lane.
   continue;
  }
  move(e.from,e.to);
 }
 sampledLane=physical[L]>0;
 if(edgeBounce&&clockNow-laneTransitionAt<20&&rng()%3==0)sampledLane=!sampledLane;
 for(int i=0;i<5;i++){
  adc[i]=i<physical[R]?(noisy?int(rng()%5):2):(noisy?180+int(rng()%201):260);
  // Real rearrangement can briefly make a non-contiguous mask. No stuck sensor.
  if(noisy&&clockNow-transitionAt<30&&rng()%4==0)adc[i]=i<physical[R]?260:2;
 }
}
int AnalogSensorReadStable(int pin){return pin==PIN_A5?(physical[H]?2:400):adc[pin];}
bool SimDigitalRead(int pin){
 if(pin==ballShooterButton)return manual?LOW:HIGH;
 if(pin==PIN_A12)return tiltSwitch?LOW:HIGH;
 return sampledLane?LOW:HIGH;
}
extern boolean summaryWaitActive;
extern boolean troughSafetyFaultLatched;
bool troughRecheckingHarness();
void digitalWrite(int pin,int value){
 if(pin<0||pin>=25)return;
 bool rising=value&&!outputs[pin];outputs[pin]=value;
 if(!rising||!plantEnabled)return;
 if(pin==ballTroughCoil){
  if(troughSafetyFaultLatched || troughRecheckingHarness())fail("feed_during_uncertainty");
  issuedPulseAt=clockNow;
  physicalDepartureAt=0;seededOccupiedRoute=false;
  // A return immediately before the command can also be masked by
  // the last ADC scan if the ball is still crossing the optos.
  returnObscuredDeparture=lastPhysicalReturnAt && clockNow-lastPhysicalReturnAt<=60;
  feedCommands++; log("feed reason="+std::to_string(lastTroughFeedReason));
  bool pending=false;for(const Event&e:events)if(e.from==R)pending=true;
  if(physical[L]||physical[D]||pending)fail("feed_into_occupied_route");
  if(!physical[R]){fail("feed_without_stock");return;}
  if(physical[D]+physical[L]+physical[P]+physical[H]+(pending?1:0)>=BIP)fail("feed_above_target");
  if(intmon!=0||summaryWaitActive)fail("feed_outside_play_permission");
  if(!pending&&!physical[D]&&!physical[L]){later(R,D,feedDelay);later(D,L,feedDelay+laneDelay);}
 }
 if(pin==shooterlaneCoil){
  launchCommands++;log("kick");
  if(physical[L]){if(weakLaunches)weakLaunches--;else later(L,P,launchDelay);}
 }
 if(pin==ufoCoil&&physical[H])later(H,P,70);
}
void WriteLoggedCoil(int pin, bool on) { digitalWrite(pin, on); }
// Inserted functions reference summaryWaitActive, declared in the actual globals.
// A forward declaration is sufficient for the plant permission check above.
struct SerialStub {
 void print(const char* x){if(!std::strcmp(x,"Next,"))nextMessages++;}
 void println(const char* x){
  if(!std::strcmp(x,"End"))endMessages++;
  if(!std::strcmp(x,"SERVICE_DRAINED"))serviceDrainedMessages++;
 }
 template<class T> void print(T){} template<class T> void println(T){}
 void flush(){}
} Serial;
void delay(unsigned long ms){
 clockNow+=ms;updatePlant();
 if(tiltBudget&&clockNow>=tiltBudget)throw std::runtime_error("tilt_collection_stalled");
}

// ACTUAL_FIRMWARE_FUNCTIONS

bool troughRecheckingHarness(){return troughDelivery==TROUGH_UNCERTAIN;}

int executed=0,failed=0;
void reset(int stored,int play=0,int held=0,int lane=0){
 clockNow=10000;randomState=1;
 physical[R]=stored;physical[D]=0;physical[L]=lane;physical[P]=play;physical[H]=held;
 physical[C]=5-stored-play-held-lane;
 events.clear();errors.clear();trace.clear();std::fill(outputs,outputs+25,false);
 ufoCoilPulseActive=false;ufoCoilPulseStartedAt=0;ufoEjectGuard.reset();
 plantEnabled=false;noisy=edgeBounce=false;manual=true;tiltSwitch=false;tiltBudget=0;
 feedDelay=20;laneDelay=170;launchDelay=70;returnDelay=200;weakLaunches=0;
 feedCommands=launchCommands=nextMessages=endMessages=serviceDrainedMessages=0;
 physicalDepartureAt=issuedPulseAt=lastPhysicalReturnAt=0;
 returnObscuredDeparture=seededOccupiedRoute=false;
 firstplay=startmus=maxBallSw=AutoKick=shooterLaneWasClosed=false;
 shoot=0;kick=0;ufoshoot=held?1:0;ufoWheelWaiting=false;ufoDetectStartedAt=0;
 serviceAbortActive=serviceAbortUfoTried=serviceAbortShooterTried=serviceAbortShooterPulse=false;
 serviceAbortFullSince=serviceAbortShooterAt=0;troughSafetyFaultLatched=false;
 summaryWaitActive=false;summaryWaitStartedAt=0;summarySession=0;nextBallIsExtra=false;
 ballsaversw=false;ballsavetimer=0;ballsavetime=10000;
 shoottimer2=kicktimer=shooterLaneClosedAt=maxBallSwTimer=0;
 ball=player=numofplayers=1;intmon=extraball=runningGameMode=multiball=0;BIP=1;
 ballTilted=tiltContactLatched=false;tiltOpenSince=0;tiltWarnings=0;
 munchies=mayhem=false;transitionAt=laneTransitionAt=0;troughFeedSeq=0;lastTroughFeedReason=0;
 ResetTrustedTroughForNewGame();
 BIS=stored;trustedTroughInitialized=HIGH;ballDrainArmed=HIGH;
 for(int i=0;i<160;i++){updatePlant();UpdateBallTrough();clockNow+=10;}
 plantEnabled=true;
}
void save(unsigned long duration){StartBallSave(duration);}
void frame(int dt=10){
 updatePlant();
 UpdateBallTrough();
 // Check telemetry before a new feed in this frame could set shoot again.
 if(shoot && troughDelivery==TROUGH_IDLE && TroughFullAndClear(clockNow))
  fail("shoot_telemetry_stuck_after_full_resync");
 int beforeNext=nextMessages+endMessages;
 if(serviceAbortActive)ServiceAbortUpdate();
 else if(intmon==0){
  if(ballTilted)UpdateTiltCollection();
  else if(!munchies){Multiball();Ballhandler();Ballsave();}
 }
 if(nextMessages+endMessages>beforeNext){
  if(physical[R]!=5||physical[D]||physical[L]||physical[P]||physical[H]||physical[C])fail("premature_ball_end");
 }
 if(troughSafetyFaultLatched) {
  if(std::find(errors.begin(),errors.end(),"fault_with_healthy_sensors")==errors.end())
   log("fault="+std::to_string(troughFaultCode)+" stock="+std::to_string(BIS)+
       " measured="+std::to_string(troughObservedCount)+" witness="+
       std::to_string(troughDepartureSeen)+" lane="+std::to_string(troughLaneArrivalSeen));
  fail("fault_with_healthy_sensors");
 }
 if(BIS<0||BIS>5)fail("inventory_out_of_range");
 clockNow+=dt;
}
void runFor(unsigned long duration,int dt=10){unsigned long start=clockNow;while(clockNow-start<duration)frame(dt);}
void drain(int number,int spacing=0){for(int i=0;i<number;i++){move(P,C);later(C,R,returnDelay+i*spacing);}}
void require(bool condition,const char* why){if(!condition)fail(why);}
void result(const std::string& name,bool policy=false){
 executed++;if(!errors.empty())failed++;
 std::string detail;for(const std::string&e:errors){if(!detail.empty())detail+=",";detail+=e;}
 std::printf("RESULT {\"name\":\"%s\",\"ok\":%s,\"policy\":%s,\"detail\":\"%s\",\"feeds\":%d}\n",
  name.c_str(),errors.empty()?"true":"false",policy?"true":"false",detail.c_str(),feedCommands);
 if(!errors.empty())std::printf("TRACE %s %s\n",name.c_str(),trace.c_str());
}

void fixedCases(){
 // Neither the debounce grace interval nor a later edge can lose a serve.
 for(int dt:{10,20})for(int at:{2000,2010,2020,2030,2040,2100}){
  if(at%dt)continue;
  reset(5);firstplay=true;ballDrainArmed=false;laneDelay=at-feedDelay;
  runFor(3000,dt);
  require(troughLaneArrivalSeen && troughLaneArrivalAt-troughFeedStartedAt==(unsigned long)at,
          "lane_edge_lost");
  require((troughDelivery==TROUGH_UNCERTAIN)==(at>2000),"wrong_arrival_class");
  runFor(3000,dt);drain(1);runFor(16000,dt);
  require(physical[P]==1&&feedCommands==2&&!troughFaultCode,"lost_return_after_late_edge");
  result("lane_boundary_"+std::to_string(dt)+"_"+std::to_string(at));
 }

 reset(4,1);save(10000);AutoKick=true;manual=false;move(P,C);later(C,R,400);
 {bool closed=false;unsigned long last=0;
  for(int t=0;t<6000;t+=20){
   frame(20);ObserveDaveOutlane(t==0||t==60,&closed,&last,clockNow);
  }}
 require(feedCommands==1&&physical[P]==1&&!expectedSidelaneReturns&&!BallSavesPending(),
         "one_outlane_two_replacements");result("dave_repeated_edge");

 reset(4,1);save(800);drain(1);runFor(4000);
 require(feedCommands==1&&physical[P]==1&&!nextMessages,"lost_save_during_full_verification");
 result("full_rack_preserves_earned_save");

 reset(5);firstplay=true;ballDrainArmed=false;manual=false;
 later(L,P,400);later(P,C,2000);later(C,R,2200);runFor(12000);
 require(!launchCommands&&!shoot&&nextMessages==1,"idle_shoot_stuck");
 result("uncommanded_lane_exit");

 reset(4,1);drain(1);runFor(1800);
 require(summaryWaitActive,"missing_summary");
 for(int i=0;i<3;i++){
  tiltSwitch=true;Tilt();frame();tiltSwitch=false;
  for(int j=0;j<90;j++){if(!ballTilted)Tilt();frame();}
 }
 runFor(20000);
 require(!ballTilted&&nextMessages==1&&feedCommands==1&&physical[P]==1,
         "summary_tilt_prevented_next_ball");result("tilt_between_balls");

 reset(3,2);BIP=4;AutoKick=true;manual=false;multiball=3;save(30000);
 laneDelay=2400;later(P,L,100);runFor(2500);
 require(feedCommands==1&&physical[L]==1,"slow_serve_unprotected_after_rollback");
 runFor(8000);
 require(feedCommands==2&&physical[P]==4,"rollback_refill_did_not_resume");
 result("rollback_before_very_slow_serve");

 reset(5);firstplay=true;runFor(3500);
 require(physical[P]==1&&feedCommands==1,"first_ball_not_launched_once");result("first_ball");

 reset(4,1);drain(1);runFor(2200);
 require(nextMessages==1&&summaryWaitActive&&ball==2,"normal_end_missing");
 runFor(3000);require(feedCommands==0&&nextMessages==1,"feed_or_duplicate_before_summary_ack");result("summary_wait");
 summaryWaitActive=false;runFor(3500);
 require(feedCommands==1&&physical[P]==1,"next_ball_not_launched");result("summary_release");

 reset(4,1);ball=3;drain(1);runFor(2200);
 require(endMessages==1&&intmon==2&&feedCommands==0,"game_over_missing");result("game_over");

 reset(4,1);extraball=1;drain(1);runFor(2200);summaryWaitActive=false;runFor(3500);
 require(ball==1&&extraball==0&&feedCommands==1,"extra_ball_wrong_round");result("extra_ball");

 reset(4,1);save(20000);drain(1);runFor(5000);
 require(feedCommands==1&&physical[P]==1&&!nextMessages,"save_replacement_missing");result("normal_save");

 for(int target=2;target<=5;target++){
  reset(4,1);BIP=target;multiball=target-1;AutoKick=true;save(30000);
  runFor(14000);
  require(feedCommands==target-1&&physical[P]==target,"target_topup_wrong");
  result("topup_"+std::to_string(target));
 }
 reset(2,3);BIP=3;multiball=2;AutoKick=true;save(30000);drain(3);runFor(15000);
 require(feedCommands==3&&physical[P]==3&&!nextMessages,"all_saved_returns_not_replaced");result("all_three_saved");

 reset(2,3);BIP=3;multiball=2;drain(1);runFor(2000);
 require(multiball==2&&!nextMessages,"multiball_ended_with_two_live");result("multiball_still_two");
 drain(1);runFor(2000);require(multiball==0&&!nextMessages,"multiball_did_not_end_at_one");result("multiball_to_single");
 drain(1);runFor(2000);require(nextMessages==1,"final_drain_missing");result("multiball_final_drain");

 reset(3,2);BIP=2;multiball=1;drain(2);runFor(2500);
 require(multiball==0&&nextMessages==1,"simultaneous_last_two_stalled");result("simultaneous_last_two");

 reset(5);firstplay=true;weakLaunches=1;runFor(5000);
 require(physical[P]==1&&feedCommands==1&&launchCommands>=2,"weak_launch_not_retried");result("weak_launch");

 reset(4,1);AutoKick=true;move(P,L);runFor(2500);
 require(physical[P]==1&&feedCommands==0&&launchCommands==1,"rollback_wrong_accounting");result("rollback");

 reset(5);firstplay=true;laneDelay=1900;runFor(6000);
 require(feedCommands==1&&physical[P]==1,"slow_delivery_wrong");result("slow_delivery");

 reset(3,2);BIP=3;AutoKick=true;manual=false;save(20000);laneDelay=700;
 later(P,L,100);runFor(6000);
 require(physical[P]==3&&feedCommands==1,"rollback_overlapping_delivery_not_resolved");result("rollback_during_delivery");

 reset(3,2);BIP=3;AutoKick=true;manual=false;save(20000);laneDelay=1900;
 later(P,L,100);later(P,C,200);later(C,R,400);runFor(8000);
 require(feedCommands==2,"slow_overlap_extra_feed_attempt");result("rollback_return_slow_delivery");

 reset(4,1);BIP=2;AutoKick=true;manual=true;save(20000);
 runFor(5000,2);
 require(feedCommands==1,"held_button_created_extra_trough_pulse");result("held_button_rescue");

 reset(3,1,1);BIP=2;multiball=1;drain(1);runFor(2500);
 require(!nextMessages&&physical[H]==1,"held_ball_lost");result("ufo_prevents_end");
 move(H,P);ufoshoot=0;runFor(1500);drain(1);runFor(2500);
 require(nextMessages==1,"ufo_release_then_drain_stalled");result("ufo_release");

 reset(3,1,1);BIP=2;multiball=1;munchies=true;drain(1);runFor(2500);
 require(!nextMessages,"minigame_ended_physical_round");munchies=false;move(H,P);ufoshoot=0;
 runFor(2000);drain(1);runFor(2500);require(nextMessages==1,"minigame_resume_lost_return");result("minigame_resume");

 reset(4,1);mayhem=true;drain(1);runFor(2200);
 require(!nextMessages&&!endMessages,"normal_handler_stole_mayhem_end");result("mayhem_ownership");

 // DAVE event is generated when the ball physically enters its outlane.
 reset(4,1);AutoKick=true;save(20000);returnDelay=1600;
 move(P,C);later(C,R,returnDelay);QueueDaveSave(clockNow);runFor(900);
 require(feedCommands==1&&physical[C]==1,"dave_did_not_feed_on_credit");
 runFor(5100);
 require(feedCommands==1&&physical[P]==1,"dave_not_exactly_one_replacement");result("dave_early_return");

 reset(4,1);AutoKick=true;manual=false;save(500);
 move(P,C);later(C,R,3000);QueueDaveSave(clockNow);runFor(7000);
 require(feedCommands==1&&physical[P]==1&&pendingBallSaves==0&&expectedSidelaneReturns==0,
         "late_dave_return_double_counted");result("dave_return_after_expiry");

 reset(2,3);BIP=3;multiball=2;AutoKick=true;manual=false;save(1500);
 move(P,C);later(C,R,5000);QueueDaveSave(clockNow);runFor(1000);
 move(P,C);later(C,R,5000);QueueDaveSave(clockNow);runFor(8000);
 require(feedCommands==2&&physical[P]==3&&pendingBallSaves==0&&expectedSidelaneReturns==0,
         "two_dave_saves_lost_or_duplicated");result("two_dave_saves_across_expiry");

 reset(2,2,0,1);BIP=3;multiball=2;AutoKick=true;manual=false;save(1000);
 drain(2,70);runFor(8000);
 require(feedCommands==2&&physical[P]==3&&pendingBallSaves==0,
         "queued_generic_saves_lost_at_expiry");result("generic_saves_wait_for_lane_across_expiry");

 // A rolling ball visits multiple optos, including two equally populated
 // masks and a briefly plausible prefix. Credit is created only at rest.
 reset(3,1);BIP=2;save(10000);manual=false;
 move(P,C);
 for (const uint8_t mask : {0x17,0x0B,0x0F,0x17}) {
  for (int step=0;step<40;step++) {
   for (int i=0;i<5;i++) adc[i]=(mask&(1U<<i))?2:260;
   UpdateBallTrough();Ballhandler();clockNow+=10;
   require(BIS==3&&!TroughTrustedPhysicalMatch()&&feedCommands==0,"rolling_optos_published_stock");
  }
 }
 move(C,R);runFor(490);
 require(BIS==3,"rolling_optos_inherited_window");
 runFor(410);
 require(BIS==4&&feedCommands==1,"rolling_ball_not_credited_once");
 result("rolling_ball_across_optos");

 // An older ball returns during the new delivery. Acknowledge one release
 // and one return even though the settled inventory is unchanged.
 reset(3,2);BIP=3;AutoKick=true;save(10000);laneDelay=650;
 later(P,C,110);later(C,R,230);
 runFor(100);
 require(BIS==3&&troughDelivery==TROUGH_IN_TRANSIT&&feedCommands==1,"pulse_fabricated_departure");
 runFor(750);
 require(BIS==3&&troughDelivery==TROUGH_IDLE&&pendingBallSaves==1&&feedCommands==1,
         "zero_net_return_not_reconciled_once");
 runFor(5800);
 require(physical[P]==3&&feedCommands==2&&pendingBallSaves==0,"overlap_replacement_missing_or_duplicated");
 result("zero_net_overlap");

 // The source is observable but SW13 never closes. Finishing the
 // pulse and seeing a settled drop cannot authorize that transaction.
 reset(4,1);BIP=2;AutoKick=true;save(10000);laneDelay=4200;
 runFor(3400);
 require(BIS==4&&troughFaultCode==TROUGH_RECHECK_CODE&&troughDelivery==TROUGH_UNCERTAIN&&feedCommands==1,
         "source_without_lane_confirmed_delivery");
 require(!troughSafetyFaultLatched,"recheck_mislabeled_as_latched_fault");
 result("missing_lane_witness_keeps_reservation");
 runFor(3400);
 require(troughDelivery==TROUGH_IDLE && troughFaultCode==0 && feedCommands==1 && physical[P]==2,
         "late_lane_arrival_did_not_recover");
 result("late_lane_arrival_recovers");

 // Legacy lane/ADC alone cannot distinguish this trace from a rollback
 // and a jammed feed. Keep the reservation and suppress further pulses.
 reset(3,2);BIP=3;AutoKick=true;save(15000);feedDelay=70;
 later(P,C,10);later(C,R,70);
 for(int i=0;i<420 && troughDelivery!=TROUGH_UNCERTAIN;i++)frame();
 require(troughFaultCode==TROUGH_RECHECK_CODE&&troughDelivery==TROUGH_UNCERTAIN&&BIS==3&&feedCommands==1,
         "ambiguous_net_zero_was_released");
 result("ambiguous_zero_net_stops");
 ballsaversw=false;
 drain(physical[P]);
 runFor(1000);
 require(troughDelivery==TROUGH_UNCERTAIN && feedCommands==1 && nextMessages==0,
         "recovered_before_recheck_window");
 runFor(3500);
 require(troughDelivery==TROUGH_IDLE && troughFaultCode==0 && nextMessages==1 && feedCommands==1,
         "full_rack_did_not_resume_round");
 result("ambiguous_full_rack_recovers_without_service");

 // A feed and an old return can hide the lower-count observation entirely.
 reset(4,0);AutoKick=true;save(20000);QueueDaveSave(clockNow);returnDelay=40;later(C,R,returnDelay);
 runFor(6000);require(feedCommands==1&&physical[P]==1,"overlap_missed_baseline_stalled");result("overlap_hidden_departure");

 reset(1,4);BIP=5;multiball=5;AutoKick=true;save(20000);
 runFor(500);require(feedCommands==0,"last_ball_not_delayed");runFor(5000);
 require(feedCommands==1&&physical[P]==5,"last_ball_missing");result("last_ball_delay");

 // Explicitly separate proposed entitlement semantics from unconditional safety.
 reset(3,1,0,1);BIP=2;AutoKick=true;manual=false;save(400);
 move(P,C);later(C,R,900);QueueDaveSave(clockNow);
 runFor(250);require(pendingDaveSaves==1,"blocked_dave_request_consumed");result("policy_dave_pending",true);
 runFor(500);manual=true;runFor(5000);
 require(feedCommands==1&&physical[P]==2,"accepted_save_lost_at_deadline");result("policy_dave_deadline",true);

 // Protection deadline must not be extended by the order of loop calls.
 for(int returnAt=100;returnAt<=1200;returnAt+=10){
  reset(2,3);BIP=3;AutoKick=true;manual=false;StartBallSave(1000);
  unsigned long deadline=clockNow+1000;
  move(P,C);later(C,R,returnAt);
  int observedFeeds=0;
  for(int i=0;i<350;i++){
   unsigned long before=clockNow;frame(10);
   if(feedCommands>observedFeeds && before>=deadline && returnAt+500>=1000)
    fail("feed_without_earned_protection");
   observedFeeds=feedCommands;
  }
  if(!errors.empty()){log("return_delay="+std::to_string(returnAt));break;}
 }
 result("expired_save_order");

 reset(4,1);save(30000);drain(1);runFor(2500);
 require(!nextMessages&&!endMessages,"ball_ended_during_save");result("save_blocks_end");

 reset(4,1);save(500);runFor(700);drain(1);runFor(2500);
 require(nextMessages==1&&feedCommands==0,"save_did_not_expire");result("save_expiry_then_drain");

 reset(2,3);BIP=3;multiball=2;drain(3);
 for(int i=0;i<150;i++){
  updatePlant();UpdateBallTrough();
  if(troughObservedConfirmed&&!BallDrainTemporarilyBlocked()&&BIS!=troughObservedCount)fail("non_atomic_confirmed_inventory");
  clockNow+=10;
 }
 runFor(2500);
 require(nextMessages==1,"batch_return_missing");result("atomic_batch_return");

 // Capture/eject are physical transitions, never fresh stock deliveries.
 reset(4,1);move(P,H);ufoshoot=1;runFor(1800);move(H,P);ufoshoot=0;runFor(1800);
 require(!feedCommands&&!nextMessages&&physical[P]==1,"capture_eject_changed_ball_count");result("capture_and_eject");

 // AVR unsigned long is 32 bit. Test the actual pulse arithmetic at rollover.
 if(sizeof(unsigned long)==4){
  reset(5);clockNow=0xFFFFF800UL;shooterSampled=false;for(int i=0;i<160;i++){updatePlant();UpdateBallTrough();clockNow+=10;}
  firstplay=true;runFor(5000);
  require(physical[P]==1&&feedCommands==1,"clock_rollover_stalled");result("millis_rollover");

  reset(4,0,0,1);clockNow=0xFFFFFFEBUL;shoottimer2=clockNow-600;
  shoot=true;
  runFor(2200,100);
  require(kick==0&&shoot==0,"kick_state_stuck_across_rollover_gap");result("millis_rollover_kick_gap");
 }

 // Native Tilt is allowed bounded time, with real plant updates in delay().
 reset(4,1);later(P,C,200);later(C,R,400);tiltWarnings=3;tiltBudget=clockNow+5000;
 try{Tilt();tiltBudget=0;runFor(4500);}catch(const std::exception&e){fail(e.what());}
 require(BIS==5,"tilt_normal_not_collected");result("tilt_normal");
 reset(4,0,1);tiltWarnings=3;tiltBudget=clockNow+5000;
 try{Tilt();tiltBudget=0;runFor(1500);if(physical[P])drain(physical[P]);runFor(2500);}catch(const std::exception&e){fail(e.what());}
 require(physical[R]==5&&nextMessages==1,"tilt_held_ufo_not_collected");
 result("tilt_held_ufo");
 reset(4,0,0,1);manual=false;tiltWarnings=3;tiltBudget=clockNow+5000;
 try{Tilt();tiltBudget=0;runFor(1500);if(physical[P])drain(physical[P]);runFor(2500);}catch(const std::exception&e){fail(e.what());}
 require(physical[R]==5&&nextMessages==1,"tilt_shooter_not_collected");
 result("tilt_occupied_shooter");

 reset(4,1);mayhem=true;manual=false;tiltWarnings=3;Tilt();drain(1);runFor(2500);
 require(!ballTilted&&physical[R]==5&&!feedCommands,"mayhem_tilt_kept_collection_ownership");
 result("tilt_mayhem_collection_release");
 // Enter service while a ball is still on its way from the trough.
 // Its later lane arrival must be collected without a second feed.
 reset(5);firstplay=true;laneDelay=925;
 runFor(90);intmon=4;serviceAbortActive=true;
 require(troughDelivery==TROUGH_IN_TRANSIT&&feedCommands==1,"service_fixture_delivery_missing");
 weakLaunches=1;runFor(2500);
 require(launchCommands==2&&physical[P]==1&&feedCommands==1,"service_missed_late_lane_or_retry");
 drain(1);runFor(2400);
 require(serviceDrainedMessages==1&&troughDelivery==TROUGH_IDLE&&BIS==5&&
         !serviceAbortActive,"service_late_delivery_did_not_collect");
 result("service_collects_in_flight_ball");

 // Coil jam from a full rack: no ball end, no second pulse, service clears it.
 reset(5);firstplay=true;feedDelay=600000;runFor(8000);
 require(feedCommands==1&&troughDelivery==TROUGH_UNCERTAIN&&troughFaultCode==TROUGH_RECHECK_CODE&&
         !troughSafetyFaultLatched&&nextMessages==0,"jammed_first_ball_resolved_without_service");
 events.clear();intmon=4;serviceAbortActive=true;runFor(2500);
 require(serviceDrainedMessages==1&&troughDelivery==TROUGH_IDLE&&BIS==5,"service_did_not_clear_jam");
 result("jam_from_full_rack_holds",true);
 // Jammed DAVE replacement from four; the DAVE ball completes the rack.
 // Model a failed pulse. The owed save must still be served after collection.
 reset(4,1);AutoKick=true;manual=false;save(3000);feedDelay=600000;
 move(P,C);QueueDaveSave(clockNow);runFor(300);
 require(feedCommands==1&&pendingDaveSaves==1,"dave_jam_fixture");
 events.clear();feedDelay=20;later(C,R,2500);
 {bool saw=false;for(int i=0;i<900&&feedCommands<2;i++){frame();if(troughDelivery==TROUGH_UNCERTAIN)saw=true;}
  require(saw,"dave_jam_no_recheck");}
 require(BIS==5 && feedCommands==2 && expectedSidelaneReturns==0 &&
         pendingDaveSaves==1,"full_rack_resync_left_delivery_busy_or_lost_owed_save");
 runFor(9000);
 require(feedCommands==2&&physical[P]==1&&pendingDaveSaves==0&&nextMessages==0&&troughDelivery==TROUGH_IDLE,
         "jammed_dave_save_not_retried_once");
 result("jam_from_four_retries_owed_save");

 // A real departure may be hidden by an exactly simultaneous return.
 // Once all balls are home, pay the unconfirmed save once.
 reset(3,2);BIP=3;AutoKick=true;manual=false;pendingBallSaves=1;feedDelay=70;
 later(P,C,10);later(C,R,70);
 for(int i=0;i<420 && troughDelivery!=TROUGH_UNCERTAIN;i++)frame();
 require(troughDelivery==TROUGH_UNCERTAIN && feedCommands==1 &&
         pendingBallSaves==1,"ambiguous_save_fixture");
 drain(physical[P]);runFor(7000);
 require(feedCommands==2 && physical[P]==1 && pendingBallSaves==0 &&
         nextMessages==0 && troughDelivery==TROUGH_IDLE,"ambiguous_save_lost_or_duplicated");
 result("ambiguous_owed_save_retried_once");
 // The departure witness of an earlier feed must not vouch for the next one.
 reset(3,2);BIP=4;multiball=3;AutoKick=true;manual=false;save(30000);
 for(int i=0;i<2000&&feedCommands<2;i++)frame();
 require(feedCommands==2,"two_feed_fixture");
 move(P,C);later(C,R,60);
 {bool saw=false;for(int i=0;i<400;i++){frame();if(troughDelivery==TROUGH_UNCERTAIN)saw=true;}
  require(saw,"stale_departure_vouched_for_new_feed");}
 result("fresh_departure_per_feed");

 // A DAVE replacement in multiball must not assume its source: a jammed
 // pulse plus another ball rolling back to the lane stays unconfirmed.
 reset(3,2);BIP=2;multiball=1;AutoKick=true;manual=false;save(20000);feedDelay=600000;
 move(P,C);QueueDaveSave(clockNow);
 for(int i=0;i<200&&!feedCommands;i++)frame();
 require(feedCommands==1&&lastTroughFeedReason==3,"multiball_dave_fixture");
 later(P,L,300);
 {bool saw=false;for(int i=0;i<350;i++){frame();if(troughDelivery==TROUGH_UNCERTAIN)saw=true;}
  require(saw,"multiball_dave_trusted_rollback_as_delivery");}
 events.clear();result("multiball_dave_needs_source");
 // A ball stuck between trough and lane: the earlier lane arrival must not vouch for it.
 reset(3,2);BIP=4;multiball=3;AutoKick=true;manual=false;save(30000);
 for(int i=0;i<2000&&!(feedCommands==1&&troughDelivery==TROUGH_IDLE&&physical[P]==3);i++)frame();
 require(feedCommands==1&&physical[P]==3,"stuck_route_fixture");
 laneDelay=600000;
 for(int i=0;i<600&&feedCommands<2;i++)frame();
 {bool saw=false;for(int i=0;i<500;i++){frame();if(troughDelivery==TROUGH_UNCERTAIN)saw=true;}
  require(saw&&feedCommands==2,"stale_lane_arrival_closed_stuck_delivery");}
 events.clear();result("fresh_lane_arrival_per_feed");
 // One delayed scan during recheck must not change its reason or its age.
 reset(3,2);BIP=3;AutoKick=true;manual=false;save(15000);feedDelay=70;
 later(P,C,10);later(C,R,70);
 for(int i=0;i<420 && troughDelivery!=TROUGH_UNCERTAIN;i++)frame();
 const auto recheckStarted=troughFaultSince;
 frame(100);frame();
 require(troughFaultCode==TROUGH_RECHECK_CODE && troughFaultSince==recheckStarted &&
         !troughObservedConfirmed && feedCommands==1,"sample_gap_overwrote_recheck");
 result("recheck_survives_sample_gap");
 // A lost GUI ACK must still release an otherwise ready next ball.
 reset(5);firstplay=true;summaryWaitActive=true;summaryWaitStartedAt=clockNow;
 runFor(14900);
 require(feedCommands==0,"summary_timeout_released_early");
 runFor(3500);
 require(!summaryWaitActive && feedCommands==1 && physical[P]==1,
         "summary_timeout_did_not_release_ball");
 result("summary_timeout_releases_ball");

 // The lane can reopen before a rolling ball comes back. With no older
 // feed timer running, only the lane clearance prevents an early feed.
 reset(3,1,0,1);BIP=3;AutoKick=true;manual=false;save(10000);
 for(int i=0;i<300 && physical[L];i++)frame();
 require(physical[L]==0&&launchCommands==1,"lane_rollback_fixture");
 later(P,L,250);
 runFor(450);
 require(physical[L]==1&&feedCommands==0,"feed_before_delayed_rollback");
 runFor(5500);
 require(physical[P]==3&&feedCommands==1,"lane_never_reopened_for_feed");
 result("delayed_rollback_holds_route");

}

bool verifyCollectionAfterUncertain(){
 if(troughDelivery!=TROUGH_UNCERTAIN || troughFaultCode!=TROUGH_RECHECK_CODE ||
    (!returnObscuredDeparture && !seededOccupiedRoute))return false;
 // Any remaining ambiguity is counted separately and cannot pass as a
 // completed game. An injected stuck route is covered by its fixed case.
 fail("uncertainty_remained_after_collection");
 return true;
}

void randomized(int seeds,bool held){
 int bad=0,ambiguous=0;std::string firstFailure;unsigned long simulatedMs=0;
 std::vector<std::pair<std::string,int>> histogram;
 for(int seed=1;seed<=seeds;seed++){
  reset(4,1);randomState=seed;noisy=true;edgeBounce=true;
  int target=1+int(rng()%5);BIP=target;multiball=target==1?0:target-1;AutoKick=true;manual=held;
  feedDelay=10+rng()%30;laneDelay=60+rng()%1400;launchDelay=60+rng()%90;weakLaunches=(rng()%10==0)?1:0;
  save(30000);runFor(16000,5+rng()%26);
  require(physical[P]==target&&feedCommands==target-1,"random_topup_not_reached");
  // Real multiball loss bursts, while replacements may already be moving.
  for(int burst=0;burst<3;burst++){
   int n=physical[P]?1+rng()%physical[P]:0;
   returnDelay=40+rng()%700;drain(n,rng()%100);runFor(3000,5+rng()%26);
  }
  // End protection deliberately; drain all existing and in-flight balls fairly.
  ballsaversw=false;ballsavetimer=0;
  // Up to five already-earned replacements remain owed at expiry. Allow their
  // serialized delivery (roughly 3 s each) plus return/confirmation time.
  for(int round=0;round<30;round++){
   if(physical[P])drain(physical[P]);
   runFor(1000,5+rng()%26);if(nextMessages)break;
  }
  if(verifyCollectionAfterUncertain()) ambiguous++;
  else require(nextMessages==1,"random_round_stalled_or_duplicate");
  if(!errors.empty()){
   bad++;for(const auto&e:errors){auto it=std::find_if(histogram.begin(),histogram.end(),[&](const std::pair<std::string,int>&p){return p.first==e;});if(it==histogram.end())histogram.push_back({e,1});else it->second++;}
   if(firstFailure.empty()){firstFailure="seed="+std::to_string(seed)+" "+errors[0];std::printf("RANDOM_TRACE held=%d %s %s\n",held,firstFailure.c_str(),trace.c_str());}
  }
  simulatedMs+=clockNow-10000;
 }
 errors.clear();if(bad)fail(firstFailure);
 std::printf("RANDOM held=%d seeds=%d failed=%d uncertain=%d simulated_ms=%lu\n",held,seeds,bad,ambiguous,simulatedMs);
 for(const auto&p:histogram)std::printf("RANDOM_FAILURE held=%d %s %d\n",held,p.first.c_str(),p.second);
 result(held?"randomized_held_button":"randomized_healthy_jitter");
}

// Exhaust the bounded *physical* distributions, not the unbounded product of
// every timer and GUI state. Each seed has an already established rack count.
// Cross with normal/save/collection policy and two scheduler/delivery profiles.
void physicalMatrix(){
 int distributions=0,cells=0,bad=0,ambiguous=0;std::string firstFailure;
 for(int r=0;r<=5;r++)for(int d=0;d<=1;d++)for(int l=0;l<=1;l++)
 for(int p=0;p<=5;p++)for(int h=0;h<=1;h++){
  int c=5-r-d-l-p-h;if(c<0)continue;distributions++;
  for(int profile=0;profile<2;profile++)for(int goal=0;goal<=5;goal++)
  for(int protectedPlay=0;protectedPlay<2;protectedPlay++){
   if(goal==0&&protectedPlay)continue;
   reset(r,p,h,l);physical[D]=d;physical[C]=c;observePhysical();
   BIP=goal;mayhem=goal==0;AutoKick=true;manual=false;
   multiball=goal>1?goal-1:0;noisy=profile==1;randomState=1+cells;
   laneDelay=profile?1900:170;
   if(d){shoot=true;
    troughDelivery=TROUGH_IN_TRANSIT;troughHasFed=true;troughFeedStartedAt=clockNow;
    troughStockBefore=r+1; BIS=r+1; troughDepartureSeen=true;
    seededOccupiedRoute=l!=0;
    later(D,L,laneDelay);}
   for(int i=0;i<c;i++)later(C,R,100+i*70);
   if(h)later(H,P,1500);
   if(protectedPlay)save(30000);
   runFor(14000,profile?30:10);
   ballsaversw=false;ballsavetimer=0;
   for(int i=0;i<12&&!nextMessages;i++){
    if(physical[P])drain(physical[P]);
    runFor(1000,profile?30:10);
    // Reaching the rack physically starts confirmation. A collector must
    // finish the firmware's verification too, including a delayed resync.
    if(goal==0&&physical[R]==5&&BallTroughCollected())break;
   }
   if(verifyCollectionAfterUncertain()) ambiguous++;
   else require(goal==0?(physical[R]==5&&BallTroughCollected()&&!nextMessages):(nextMessages==1),"matrix_collection_stalled");
   std::string cellName="matrix_r"+std::to_string(r)+"d"+std::to_string(d)+"l"+std::to_string(l)+"p"+std::to_string(p)+"h"+std::to_string(h)+"g"+std::to_string(goal)+"s"+std::to_string(protectedPlay)+"t"+std::to_string(profile);
   std::printf("CELL {\"name\":\"%s\",\"ok\":%s,\"detail\":\"%s\"}\n",cellName.c_str(),errors.empty()?"true":"false",errors.empty()?"":errors[0].c_str());
   if(!errors.empty()){
    bad++;
    if(firstFailure.empty()){
     firstFailure="r="+std::to_string(r)+" d="+std::to_string(d)+" l="+std::to_string(l)+" p="+std::to_string(p)+" h="+std::to_string(h)+" goal="+std::to_string(goal)+" save="+std::to_string(protectedPlay)+" profile="+std::to_string(profile)+" "+errors[0];
     std::printf("MATRIX_TRACE %s %s\n",firstFailure.c_str(),trace.c_str());
    }
   }
   cells++;
  }
 }
 errors.clear();if(bad)fail(firstFailure);
 std::printf("MATRIX distributions=%d cells=%d failed=%d uncertain=%d\n",distributions,cells,bad,ambiguous);
 result("physical_distribution_matrix");
}

int main(int argc,char**argv){
 int seeds=argc>1?std::atoi(argv[1]):1000;
 fixedCases();physicalMatrix();randomized(seeds,false);randomized(seeds,true);
 std::printf("SUMMARY groups=%d failed=%d\n",executed,failed);
 std::printf("PHYSICAL_COVERAGE visited_distributions=%zu primitive_moves=%zu\n",seenStates.size(),seenEdges.size());
 return 0;
}
