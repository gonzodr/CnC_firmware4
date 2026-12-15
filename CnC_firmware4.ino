////////////////////////////////////
// Cheech & Chong Pinball
// Firmware version 4
////////////////////////////////////
// Catalog:
// Ballhandler - 640
// Timers - 1000
// Light handling - 1090
// Init mode and player select - 1240
// Init table - 1425
// Data send - 1505
// Score - 1530
// Initlights - 1550
// Flippers - 1630
// Slingshots - 1670
// CnC - 1765
// Loop - 1990
// Weed - 2050
// Fish Tank - 2360
// DAVE - 2520
// Gate - 2680
// POPs - 2890
// Bonus X - 3060
// Weed Spinner - 3220
// UFO - 3470
// Cheech and Chong Targets - 3740
// Collectives - 4020
// Gift - 4100
// Bridge Low - 4150
// Bridge High - 4335
// Add Player - 4520
// Hurry Up mode - 4550
// Tilt - 4610

#define FX_CODEC_SUPPORTED 1
#include <FastLED.h>          // For the leds
#include <Wire.h>             // For send data to Servo UNO
#include "wavTrigger.h"       // Repo-local, fix Serial1 backend (TX1=18, RX1=19)
#include "effect_data.h"      // fenyeffekt-adat-tablak (kulon fajlban)
#include "ufo_eject_guard.h"  // kidobas utani szenzor-retesz
#include "ball_search.h"

//////////////////////////////////////////////////////////////////////
// !!! PROBAPADI SZIMULATOR MOD (f_sim_mode.ino) !!!
// Probapadi teszthez vedd ki a kommentet - ELES GEPRE SOHA ne keruljon
// fel bekapcsolva! (sim modban a golyo-infrak szimulalt erteket adnak,
// a valodi erzekeloket a firmware NEM olvassa!)
// A main agon MINDIG kikommentelve tartjuk, mert a gepbeli F7-es
// firmware update automatikusan a main-t huzza es flasheli!
//#define SIM_MODE
// Hard biztonsagi kapu: egy veletlenul helyben maradt #define SIM_MODE vagy
// Arduino IDE extra flag ELES feltolteskor nem eleg a simulatorhoz. A SIM
// buildet csak a test/flash_sim.sh altal adott MASODIK flag engedelyezi.
#if defined(SIM_MODE) && !defined(SIM_BUILD_CONFIRMED)
#warning "SIM_MODE ignored: SIM_BUILD_CONFIRMED is required"
#undef SIM_MODE
#endif
#ifdef SIM_MODE
int simForceLottery = 0; // cinkelt UFO-lotto: 7=SpaceCoke, 8=pontlopas, 9=minigame
#endif
//////////////////////////////////////////////////////////////////////

#define NUM_LEDS 115

// --- LED-index nevek (az Initlights() autoritativ terkepebol) ---
#define LED_DAVE_V               2
#define LED_DAVE_E               3
#define LED_BONUS_X8             6
#define LED_BONUS_X6             7
#define LED_BALLSAVE             8
#define LED_BONUS_X4             9
#define LED_BONUS_X2             10
#define LED_DAVE_A               15
#define LED_DAVE_D               16
#define LED_CNC_AMBIENT          17
#define LED_CNC_C1               18
#define LED_CNC_AMP              19
#define LED_CNC_C2               20
#define LED_LEFT_LOOP_1          21
#define LED_LEFT_LOOP_2          22
#define LED_LEFT_RAMP_AMBIENT    23
#define LED_LEFT_RAMP_1          24
#define LED_LEFT_RAMP_2          25
#define LED_CHONG_IND            26
#define LED_GET_HIGH_1           27
#define LED_GET_HIGH_2           28
#define LED_WEED_W               29
#define LED_WEED_E1              30
#define LED_WEED_E2              31
#define LED_WEED_D               32
#define LED_CHEECH_IND           33
#define LED_RRAMP_ARROW_22       34
#define LED_RRAMP_ARROW_21       35
#define LED_RRAMP_ARROW_12       36
#define LED_RRAMP_ARROW_11       37
#define LED_CHEECH_WHEEL         38
#define LED_CHONG_PIPE           39
#define LED_CHONG_ROACH          40
#define LED_CHEECH_CIGAR         41
#define LED_UFO_ARROW_1          42
#define LED_UFO_ARROW_2          43
#define LED_RIGHT_LOOP_2         44
#define LED_RIGHT_LOOP_1         45
#define LED_MUF_DVR              46
#define LED_CHONG_KEY            47
#define LED_FISH                 48
#define LED_TANK                 49
#define LED_FISHTANK_AMBIENT     50
#define LED_RIGHT_RAMP_AMBIENT   51
#define LED_GATE3_AMBIENT        52
#define LED_GATE3                53
#define LED_GATE32_AMBIENT       54
#define LED_GATE2                55
#define LED_GATE21_AMBIENT       56
#define LED_GATE1                57
#define LED_GATE1_AMBIENT        58
#define LED_ACAPULCO             59
#define LED_MICHOAKAN            60
#define LED_HIGHTABLE_FLASHER    61
#define LED_LABRADOR             62
#define LED_THAI                 63
#define LED_POP1                 64
#define LED_POP2                 65
#define LED_POP3                 66
#define LED_CAR_AMBIENT          67

#define DATA_PIN 3
#define BRIGHTNESS  64

// --- wTrig track-nevek (a WAV-fajlnevekbol) ---
#define TRK_THEME              1
#define TRK_BEER               2
#define TRK_PLUMB              3
#define TRK_CHINGA             4
#define TRK_BLOB               6
#define TRK_PING               10
#define TRK_LARDASS            11
#define TRK_WEED               15
#define TRK_UFO                18
#define TRK_CHEECHYEAH         17
#define TRK_BANANA             19
#define TRK_PUNCH              20
#define TRK_LOOP               21
#define TRK_DAVE               23
#define TRK_GATESUCCESS        27
#define TRK_KVAKK              28
#define TRK_BIGYONG            29
#define TRK_UFO_EJECT_BALL      34
#define TRK_CHEECHBEAUTY       36
#define TRK_CHEECHFART         37
#define TRK_SHOOTOUTUFO        42
#define TRK_UFO_GET_OUT         43
#define TRK_UFOALARM           44
#define TRK_HAPPYUFO           45
#define TRK_MISSU              46
#define TRK_LETSPLAY           47
#define TRK_DAVENOTHERE        51
#define TRK_MUS_THAI_STICK     63
#define TRK_MUS_LABRADOR       64
#define TRK_MUS_MODE_SELECT     66  // 0066_mus_Mode_select_groove.wav
#define TRK_MODE_SELECT_WOOSH   67  // 0067_fx_woosh.wav
#define TRK_MODE_SELECTED       68  // 0068_fx_select_mode.wav
#define TRK_WEEDFULL           72
#define TRK_JACKPOT            73
#define TRK_DANGER             86
#define TRK_MUS_ROCKFIGHT      88
#define TRK_MUS_STRAWBERRY2    89
#define TRK_BOOT               90
#define TRK_FIREWORK           91
#define TRK_SCORE_5000         92
#define TRK_HISCORE_SKIP       102
#define TRK_ADDPLAYER          103
#define TRK_ADDSCORE           104
#define TRK_KEYLEFT            105
#define TRK_KEYRIGHT           106
#define TRK_NEXTLETTER         107
#define TRK_MUS_HURRY          108
#define TRK_MUS_SPACECOKE      109
#define TRK_CHEECH_SPACECOKE   110
#define TRK_MELLOWOUT          111
#define TRK_TILT1              112
#define TRK_TILT2              113
#define TRK_TILT3              114
#define TRK_CHAINWHEEL         117
#define TRK_BIGJOINT           118
#define TRK_LICENSEPLATE       119
#define TRK_WEEDPIPE           120
#define TRK_COCKROACH          121
#define TRK_PIPEWRENCH         122
#define TRK_COLLECT            123
#define TRK_UFO_MINUS_PLAYER1  124  // 0124_fx_ufoMinuspl1.wav
#define TRK_UFO_MINUS_PLAYER2  125  // 0125_fx_ufoMinuspl2.wav
#define TRK_UFO_MINUS_PLAYER3  126  // 0126_fx_ufoMinuspl3.wav
#define TRK_UFO_MINUS_PLAYER4  127  // 0127_fx_ufoMinuspl4.wav
#define TRK_UFO_WHEEL_BG       128
#define TRK_MULTIBALL_EXPLOSION 129

// --- Uj Cheech/Chong es UFO/Alien voice-over csomag (OrigySD 2026) ---
// Az UFO/egyeb esemenyek harom, a jackpotok ket egymas utani hangbol allnak.
// Jackpot: az elso track Cheech, a kovetkezo Chong; egy talalat egy hang.
// A trackek
// 255 fole is mennek, ezert a kezdoazonositok es a lejatszo helper 16 bitesek.
#define TRK_VO_CHEECH_BALL_LAUNCH_A    206
#define TRK_VO_CHEECH_BALL_SAVE_A      215
#define TRK_VO_CHONG_EXTRA_BALL_A     218
#define TRK_VO_CHONG_BEER_COLLECTED_A 230
#define TRK_VO_CHONG_JOINT_ROLLED_1_A 239
#define TRK_VO_UFO_WEED_NEED_BEER_A   224
#define TRK_VO_UFO_WEED_CHOOSE_A      227
#define TRK_VO_UFO_BEER_FULL_A        233
#define TRK_VO_UFO_SPINNER_SHOOT_A    236
#define TRK_VO_UFO_JOINT_ROLLED_2_A   242
#define TRK_VO_UFO_LOVE_PACK_READY_A  245
#define TRK_VO_UFO_NO_WEED_LONG_A     248
#define TRK_VO_UFO_NO_WEED_EJECT_A    251
#define TRK_VO_UFO_NO_WEED_ALARM_A    254
#define TRK_VO_UFO_CASHOUT_15000_A    257
#define TRK_VO_UFO_CASHOUT_20000_A    260
#define TRK_VO_UFO_CASHOUT_25000_A    263
#define TRK_VO_UFO_CASHOUT_30000_A    266
#define TRK_VO_UFO_EXTRA_BALL_LIT_A   275
#define TRK_VO_UFO_FEATURE_WHEEL_A    278
#define TRK_VO_UFO_WHEEL_HURRY_UP_A   284
#define TRK_VO_UFO_WHEEL_MUNCHIES_A   287
#define TRK_VO_UFO_SPACE_COKE_START_A 290
#define TRK_VO_UFO_WHEEL_EXTRA_BALL_A 314
#define TRK_VO_CHEECH_COMBO_A         317
#define TRK_VO_CHONG_COMBO_A          320
#define TRK_VO_CHEECH_HURRY_15000      323
#define TRK_VO_CHEECH_HURRY_25000      324
#define TRK_VO_CHEECH_HURRY_30000      325
#define TRK_VO_CHONG_HURRY_15000       326
#define TRK_VO_CHONG_HURRY_25000       327
#define TRK_VO_CHONG_HURRY_30000       328
#define TRK_CHEECH_MODE_STANDARD       329
#define TRK_CHEECH_MODE_COOP           330
#define TRK_CHEECH_MODE_QUICK          331
#define TRK_CHEECH_MODE_MULTIB         332
#define TRK_CHONG_MODE_STANDARD        333
#define TRK_CHONG_MODE_COOP            334
#define TRK_CHONG_MODE_QUICK           335
#define TRK_CHONG_MODE_MULTIB          336

// Multiball-inditasok: modonkent harom egymas utani A/B/C valtozat.
#define TRK_VO_MULTIBALL_ACAPULCO_A   293
#define TRK_VO_MULTIBALL_MICHOACAN_A  296
#define TRK_VO_MULTIBALL_LABRADOR_A   302
#define TRK_VO_MULTIBALL_THAISTICK_A  311

#define TRK_VO_JACKPOT_10000_A       209
#define TRK_VO_JACKPOT_15000_A       211
#define TRK_VO_JACKPOT_20000_A       213
#define TRK_VO_JACKPOT_25000_A       221
#define TRK_VO_JACKPOT_30000_A       299
#define TRK_VO_JACKPOT_50000_A       305
#define TRK_VO_JACKPOT_100000_A      307

// A Ballhandler mar az elso golyo kilovesekor hasznalja, ezert explicit
// deklaracio kell az Arduino automatikus prototipus-generalasa ele.
void PlaySpeechRange(uint16_t firstTrack, uint8_t count = 3);

// --- Kozponti pontozasi profil (balance pass 1, 2026-08-24) ---
// A direkt pont es a golyovegi bonusz kulon ertek. A Hurry Up szorzojat
// kizarolag a Score() alkalmazza a direkt pontra; a bonusz nem duplazodik.
namespace Scoring {
  const uint8_t HURRY_UP_MULTIPLIER = 2;

  const unsigned long SLING_POINTS = 250UL;
  const unsigned int  SLING_BONUS = 25U;
  const unsigned long POP_POINTS = 250UL;
  const unsigned int  POP_BONUS = 10U;
  const unsigned long SPINNER_POINTS = 250UL;
  const unsigned int  SPINNER_BONUS = 10U;

  const unsigned long GATE_POINTS = 500UL;
  const unsigned int  GATE_BONUS = 25U;

  const unsigned long CNC_LETTER_POINTS = 1500UL;
  const unsigned int  CNC_LETTER_BONUS = 50U;
  const unsigned long CNC_COMPLETE_POINTS = 5000UL;
  const unsigned int  CNC_COMPLETE_BONUS = 500U;
  const unsigned long WEED_LETTER_POINTS = 1000UL;
  const unsigned int  WEED_LETTER_BONUS = 50U;
  // A WEED befejezese multiball-szintenkent tobbet er. Multiball alatt a
  // negy celpont 1-2 masodpercenkent ujra osszejon, ezert szandekosan vegig
  // a hid jackpotja alatt marad: a kezdo is kap folyamatosan pontot, de a
  // hid egyetlen lovesert 3-4x ennyit ad, tehat nem lesz belole pontfarm.
  //                                          mb:    0     1     2      3      4      5
  const unsigned long WEED_COMPLETE_POINTS[6] = { 5000, 6000, 8000, 10000, 12000, 15000 };
  const unsigned int  WEED_COMPLETE_BONUS = 500U;
  const unsigned long FISHTANK_TARGET_POINTS = 1500UL;
  const unsigned int  FISHTANK_TARGET_BONUS = 50U;
  const unsigned long FISHTANK_PAIR_POINTS = 2500UL;
  const unsigned int  FISHTANK_PAIR_BONUS = 250U;
  const unsigned long JOINT_POINTS[3] = { 5000UL, 10000UL, 20000UL };
  const unsigned int  JOINT_BONUS[3] = { 250U, 500U, 1000U };

  const unsigned long LOOP_POINTS = 2500UL;
  const unsigned int  LOOP_BONUS = 250U;
  const unsigned long BRIDGE_POINTS = 1000UL;
  // Hurry Up alatt a hid alapja; a 2x szorzoval ez a kifizetett 10000.
  // Hurry Up alatti fix kifizetesek. A Score() duplaz, ezert itt a FELE all:
  // 7500 -> 15000 (kishid), 12500 -> 25000 (nagyhid), 15000 -> 30000 (loop).
  // Ezekhez a sima pontozo videok mennek (Point5/7/8), nem a jackpot-klipek.
  const unsigned long HURRY_BRIDGE_LOW_POINTS  = 7500UL;
  const unsigned long HURRY_BRIDGE_HIGH_POINTS = 12500UL;
  const unsigned long HURRY_LOOP_POINTS        = 15000UL;
  const unsigned int  BRIDGE_BONUS = 100U;
  const unsigned long INACTIVE_CHARACTER_POINTS = 200UL;
  const unsigned int  INACTIVE_CHARACTER_BONUS = 50U;
  // Multiball alatt a C&C complete eltesszuk kesobbre. Addig a ket karakter
  // erintkezoje eros, de nem gyujt collectible-t.
  const unsigned long MULTIBALL_CHARACTER_POINTS = 5000UL;
  const unsigned int  MULTIBALL_CHARACTER_BONUS = 250U;
  const unsigned long GIFT_CNC_POINTS = 5000UL;
  const unsigned int  GIFT_CNC_BONUS = 500U;
  const unsigned long GIFT_OTHER_POINTS = 5000UL;
  const unsigned int  GIFT_OTHER_BONUS = 100U;
  const unsigned long DRIFT_POINTS = 1500UL;
  const unsigned int  DRIFT_BONUS = 50U;
  const unsigned long MULTIBALL_SPINNER_POINTS = 1000UL;
  const unsigned int  MULTIBALL_SPINNER_BONUS = 10U;
  const unsigned long LOOP_JACKPOT_POINTS = 30000UL;
  const unsigned int  LOOP_JACKPOT_BONUS = 2000U;
  // Nagyhid utan azonnal loop: multiball-szinthez kotott nagy kifizetes.
  // Csak olyan osszegek szerepelnek, amikhez van jackpot-video es -bemondas
  // (a 200000-et a PsychedelicJackpot klip mutatja).
  //                                           mb:  0      1      2      3       4       5
  const unsigned long HIGH_LOOP_COMBO_SCR[6] = { 0, 25000, 30000, 50000, 100000, 200000 };
  const unsigned long UFO_EJECT_POINTS = 0UL;
  const unsigned int  UFO_EJECT_BONUS = 300U;
  const unsigned long COLLECTIBLE_POINTS[3] = { 10000UL, 15000UL, 20000UL };
  const unsigned int  COLLECTIBLE_BONUS[3] = { 500U, 1000U, 2000U };

  // A letezo jackpot-osszegek: mindegyikhez van klip az assets/Videos alatt
  // es bemondas a firmware-ben. A Hurry Up duplazasa nem mindig esik a
  // keszletre (20000-bol 40000, 30000-bol 60000 lenne), ezert a
  // JackpotScorePoints felfele igazit a legkozelebbi letezo osszegre. A
  // regi, kezzel beirt 40000/60000 eset ennek volt ket peldanya - azok az
  // int-korszakbol maradtak, es most kikerultek.
  const unsigned long JACKPOT_TIERS[8] = {
    10000UL, 15000UL, 20000UL, 25000UL, 30000UL, 50000UL, 100000UL, 200000UL
  };

  const unsigned long COMBO_POINTS[6] = {
    2500UL, 5000UL, 7500UL, 10000UL, 15000UL, 20000UL
  };
  const unsigned int COMBO_BONUS[6] = { 100U, 150U, 200U, 250U, 300U, 500U };
}

// A DAVE nem pontfeature: a lane-ek veletlen/mento jelleguek, a teljesites
// egyetlen jutalma a jatek folytatasat segito ball save.
const unsigned long DAVE_BALL_SAVE_MS = 10000UL;
// Celzott híd-lovesre is maradjon ido: a regi 4 mp helyett 5,5 mp.
const unsigned long BRIDGE_COMBO_WINDOW_MS = 5500UL;
// A nagyhid->loop kombo SAJAT, a hidak kozti komboablaktol fuggetlen ideje.
const unsigned long HIGH_LOOP_COMBO_WINDOW_MS = 5000UL;
// Minden VUK-kidobas ugyanazt az 5 mp-es fizikai vedelmet kapja. A
// SpaceCoke 30 mp-e kulon multiball-szabaly, nem erosebb UFO-jutalom.
const unsigned long UFO_EJECT_BALL_SAVE_MS = 5000UL;
const unsigned long SPACECOKE_BALL_SAVE_MS = 30000UL;

#define LED_TYPE    WS2812B
#define COLOR_ORDER RGB
#define UPDATES_PER_SECOND 100
CRGB leds[NUM_LEDS];
CRGBPalette16 currentPalette;
TBlendType    currentBlending;

extern CRGBPalette16 myRedWhiteBluePalette;
extern const TProgmemPalette16 myRedWhiteBluePalette_p PROGMEM;

wavTrigger wTrig;




/////////////////////////////////////////////////////////////////
/// Variables for the gate
// Pins
int gateSwitch1 = 45; // gate 1
int gateSwitch2 = 44; // gate 2
int gateSwitch3 = 40; // gate 3
// Integers
int bonusx = 0;
// Booleans
boolean gatesw1 = LOW;
boolean gatesw2 = LOW;
boolean gatesw3 = LOW;
boolean gateamb1 = LOW;
boolean gateamb2 = LOW;
boolean gateamb3 = LOW;
boolean gateoffsw = LOW;
boolean gatetimesw = LOW;
boolean gsrtimesw = LOW;
boolean gsltimesw = LOW;
    // Bonus multiplier
boolean bonusx1sw = LOW;
boolean bonusx2sw = LOW;
boolean bonusx3sw = LOW;
boolean bonusx4sw = LOW;
// Timers
unsigned long gateambtimer = 0;
unsigned long gateofftimer = 0;
unsigned long gatetimer = 0;
// Arrays
int gatearr[] = { 0, 0, 0, 0, 0 };
/////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////
/// Variables for the POPs
// Pins
int pop1Coil = 33; // output pop1
int pop2Coil = 36; // output pop 2
int pop3Coil = 32; // output pop3
int pop1Switch = 34; // input pop 1
int pop2Switch = 35; // input pop 2
int pop3Switch = 39; // input pop 3
// Booleans
boolean pop1LogicBool = LOW;
boolean pop2LogicBool = LOW;
boolean pop3LogicBool = LOW;
boolean popsw1 = LOW;
boolean popsw2 = LOW;
boolean popsw3 = LOW;
// Timers
unsigned long poptimer1 = 0;
unsigned long poptimer2 = 0;
unsigned long poptimer3 = 0;
unsigned long popSoundTimer = 0;
const unsigned long POP_SOUND_COOLDOWN_MS = 300UL;
/////////////////////////////////////////////////////////////////


/////////////////////////////////////////////////////////////////
/// Variables for the Bridges
// Pins
int bridgeLowSwitch = 53; // Bridgelow
int bridgeHighSwitch = 52; // BridgeHigh
// Booleans
boolean BridgeLowEffbool = LOW;
boolean BrdgHighActive = 0;
boolean BrdgHighSw = 0;
boolean BrdgLowActive = 0;
boolean BrdgLowSw = 0;
// Integers
/////////////////////////////////////////////////////////////////
// MOD-ALLAPOT
//
// Ez a nyolc valtozo donti el, melyik mod fut. Korabban 400 sornyi
// deklaracio kozott voltak szetszorva (411..769), holott csak egyutt
// ertelmesek - a modok kizarasai ugyanis nincsenek egy helyen kimondva.
//
//   multiball     0 = nincs, 1-4 = weed multiball szintek, 5 = SpaceCoke
//   hurryUp       a 60 mp-es 2X mod
//   ufosw         a UFO el: a kovetkezo beeses lottot sorsol
//   spinnersw     0 = ki, 1 = weed megvan (multiball-mero el), 2 = mod fut
//   multiloopsw   loop-jackpot elarmozva (multiballonkent egyszeri)
//   highLoopArmT  a nagyhid utolso jackpotjanak ideje; 0 = nincs armozva
//   lottery       az utolso sorsolas eredmenye, 1-10
//   ufoshoot      a UFO kidobo-allapotgepe, 0-5
//
// A HURRY UP ES A MULTIBALL SOSEM FEDI EGYMAST. Ez nem egyetlen
// feltetelbol jon, hanem haromnak az egyutthatasabol - ezert nehez
// visszakeresni, es ezert all itt:
//   1. A lottot egyetlen helyen sorsoljuk (UFOO), `ufosw == 1 &&
//      multiball == 0` mellett. A Hurry Up (lottery 2) es a SpaceCoke
//      (lottery 7) is CSAK innen johet -> multiball alatt egyik sem indul.
//   2. A sorsolas azonnal ConsumeUfoPartyReward()-ot hiv, ami feltetel
//      nelkul nullazza az ufosw-t ES a spinnersw-t.
//   3. A weed begyujtese csak `multiball == 0 && hurryUp == LOW` mellett
//      allitja vissza oket (Weed) -> Hurry Up alatt mindketto 0 marad,
//      igy sem uj lotto nincs, sem a weed-multiball szintlepes (ami
//      `spinnersw == 1`-hez kotott) nem tud elindulni.
// Kovetkezmeny: multiball-jackpot sosem kap Hurry Up-os duplazast, tehat
// a jackpot-szintlista teteje (200000) a valos maximum.
/////////////////////////////////////////////////////////////////
int multiball = 0;
boolean hurryUp = LOW;
boolean ufosw = 0;
int spinnersw = 0;
boolean multiloopsw = LOW;
unsigned long highLoopArmT = 0;
int lottery = 0;
int ufoshoot = 0;
/////////////////////////////////////////////////////////////////

int BridgeLowEffcounter = 0;
int comboCounter = 0;
// Timers
unsigned long comboTimerH = 0;
unsigned long comboTimerL = 0;
unsigned long BrdgLowT = 0;
unsigned long BrdgHighT = 0;
/////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////
/// Variables for the Fish tank
// Pins
int fishTankSwitch1 = 16; // Fish
int fishTankSwitch2 = 17; // tank
// Booleans
boolean fishoff = LOW;
// Integers
int fishTankLightState1 = 0;
int fishTankLightState2 = 0;
// A sorok jatekosonkent, golyok kozott is megmaradnak. Egy sort a
// ROLL A JOINT loves hasznal fel; harom jointbol lesz a Love Pack.
uint8_t beerCredits[] = { 0, 0, 0, 0, 0 };
uint8_t jointStack[] = { 0, 0, 0, 0, 0 };
boolean weedQualified[] = { LOW, LOW, LOW, LOW, LOW };
// Timers
unsigned long fishtimer = 0;
/////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////
/// Variables for CnC
// Pins
int cncLetterC1st = 14; // Letter 1st C
int cncLetterN = 15; // Letter n
int cncLetterC3rd = 25; // Letter 3rd C
// Booleans
boolean cncoff = LOW;
boolean cnchurryswitch1 = LOW;
boolean cnchurryswitch2 = LOW;
boolean cnchurryswitch3 = LOW;
// Integers
int cncswitch1 = 0;
int cncswitch2 = 0;
int cncswitch3 = 0;
// Timers
unsigned long cnctimer = 0;
unsigned long cnchurryTimer1 = 0;
unsigned long cnchurryTimer2 = 0;
unsigned long cnchurryTimer3 = 0;
/////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////
/// Variables for Dave
// Pins
int daveLaneSwitchA = 50; // A (18-rol atkotve! 18/19 = Serial1 a wavTriggernek)
                          // NEM a 42-re: azon a (kodban nem hasznalt, de
                          // BEKOTOTT) Cheech Alley kapcsolo vezeteke ul!
int daveLaneSwitchD = 49; // D (19-rol atkotve!)
int daveLaneSwitchV = 22; // V
int daveLaneSwitchE = 23; // E
// Booleans
boolean daveoff = LOW;
boolean slltimesw = LOW;
boolean slrtimesw = LOW;
// Integers
// Timers
unsigned long davetimer = 0;
unsigned long slltimer = 0;
unsigned long slrtimer = 0;
// Arrays
int davearr[] = { 0, 0, 0, 0, 0, 0 };
/////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////
/// Variables for Slingshots
// Pins
int rightSlingshotCoil = 29; // Right Slingshot
int leftSlingshotCoil = 28; // Left Slingshot
int leftSlingshotSwitch = 31; // Left Slingshot
int rightSlingshotSwitch = 4; // Right Slingshot
// Booleans
boolean slingl = LOW;
boolean slingr = LOW;
// Timers
unsigned long slingrtimer = 0;
unsigned long slingltimer = 0;
/////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////
/// Variables for Flipper Bats
// Pins
int leftFlipperBat = 41; // Left flipper
int rightFlipperBat = 24; // Right flipper
int rightflipperButton = 26; // Right flipper button
int leftFlipperButton = 27; // Left flipper button
// Booleans
boolean flipl = LOW;
boolean flipr = LOW;
// Timers
unsigned long flipltimer = 0;
unsigned long fliprtimer = 0;
/////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////
/// Variables for Spinner
// Pins
int spinnerSwitch = 38; // get High spinner
int a8 = 2;
// Integers
int cigar = 0;
// Booleans
boolean weedspsw = LOW;
// Integers
/////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////
/// Variables for Weedtable
// Pins

// Arrays
int weedmeter[] = { 180, 180, 180, 180, 180 }; // index 1..4 = players, [0] unused


/////////////////////////////////////////////////////////////////
/// Variables for Balltrough
// Pins
int ballTroughCoil = 5; // ball trough
int a10 = 10;
// Booleans
boolean ballsaversw = HIGH; // Turn on the ballsaver
const uint8_t TROUGH_BALL_COUNT = 5;
const uint16_t TROUGH_SENSOR_HYSTERESIS = 12U;
const unsigned long TROUGH_SAMPLE_PERIOD_MS = 10UL;
const unsigned long TROUGH_MAX_SAMPLE_GAP_MS = 30UL;
const unsigned long TROUGH_SETTLE_MS = 500UL;
const unsigned long TROUGH_FAULT_REPORT_MS = 1000UL;
const unsigned long TROUGH_SAFETY_REPORT_MS = 2000UL;
const unsigned long TROUGH_PULSE_MS = 50UL;
const unsigned long TROUGH_DEPARTURE_WITNESS_MS = 60UL;
const unsigned long TROUGH_ARRIVAL_TIMEOUT_MS = 2000UL;
const unsigned long TROUGH_RECHECK_DELAY_MS = 1000UL;
const uint8_t TROUGH_RECHECK_CODE = 6;
const unsigned long SHOOTER_SWITCH_DEBOUNCE_MS = 25UL;
const unsigned long SHOOTER_CLEAR_MS = 500UL;
const unsigned long BALL_DRAIN_CONFIRM_MS = 400UL;
const unsigned long DAVE_RETURN_TIMEOUT_MS = 8000UL;

uint8_t troughKnownMask = 0;
uint8_t troughStableMask = 0; // Current Schmitt mask, including transient positions.
unsigned long troughMaskSince = 0;
unsigned long troughLastSampleAt = 0;
boolean troughSampled = LOW;
boolean troughObservedValid = LOW;
boolean troughObservedConfirmed = LOW;
uint8_t troughObservedCount = 0;
boolean trustedTroughInitialized = LOW;
boolean ballDrainArmed = LOW;
boolean fullTroughTiming = LOW;
unsigned long fullTroughSince = 0;

boolean shooterSampled = LOW;
boolean shooterRawClosed = LOW;
boolean shooterLaneClosed = LOW;
unsigned long shooterRawSince = 0;
unsigned long shooterOpenedAt = 0;

enum TroughDeliveryPhase : uint8_t {
  TROUGH_IDLE, TROUGH_PULSE, TROUGH_IN_TRANSIT, TROUGH_UNCERTAIN
};
TroughDeliveryPhase troughDelivery = TROUGH_IDLE;
unsigned long troughFeedStartedAt = 0;
boolean troughHasFed = LOW;
uint8_t troughStockBefore = 0;
boolean troughDepartureSeen = LOW;
boolean troughLaneArrivalSeen = LOW;
unsigned long troughLaneArrivalAt = 0;
// A return that fills the rack can end the round or authorize another feed.
// Keep its save entitlement at first confirmation while verifying the rack.
boolean troughFullPending = LOW;
boolean troughFullSave = LOW;
boolean troughHoldActive = LOW;
unsigned long troughHoldStartedAt = 0;
boolean troughFullConflict = LOW;
boolean fullServeRoutePending = LOW;
boolean troughSoleDaveBall = LOW;
boolean troughSaveReserved = LOW;

uint8_t troughFaultCode = 0;
unsigned long troughFaultSince = 0;
boolean troughFaultReported = LOW;
boolean troughSafetyFaultLatched = LOW;
unsigned long troughSafetyLastReportAt = 0;
uint8_t pendingBallSaves = 0;
uint8_t pendingDaveSaves = 0;
uint8_t expectedSidelaneReturns = 0;
unsigned long daveReturnStartedAt[TROUGH_BALL_COUNT];
uint8_t daveReturnHead = 0;

// The GUI's summary ACK and timeout share the first-ball gate.
boolean summaryWaitActive = LOW;
unsigned long summaryWaitStartedAt = 0;
const unsigned long SUMMARY_WAIT_TIMEOUT_MS = 15000UL;
uint16_t summarySession = 0;
boolean nextBallIsExtra = LOW;

// Kapcsolhato, gepjatek kozben is futo CSV-szeru diagnosztika. A GUI csak
// akkor ker adatot, amikor a szervizmenu SENSOR LOG kapcsoloja aktiv.
const unsigned long SENSOR_LOG_INTERVAL_MS = 100UL; // 10 Hz
boolean sensorLogEnabled = LOW;
unsigned long sensorLogLastAt = 0;
int sensorLogRaw[6] = { 0, 0, 0, 0, 0, 0 };
uint8_t sensorLogRawBIS = 0;
uint16_t troughFeedSeq = 0;
uint8_t lastTroughFeedReason = 0;
boolean ballHandlerSkip = 0;
boolean shoot = LOW;
boolean aftermulti = LOW;
boolean startmus = LOW; // Start game music when ball ejected
boolean daveOutlaneDClosed = LOW;
boolean daveOutlaneEClosed = LOW;
unsigned long daveOutlaneDLastClosedAt = 0;
unsigned long daveOutlaneELastClosedAt = 0;
boolean maxBallSw = LOW; // SpaceCoke: az utolso tarolt golyo keslelteto kapcsoloja
// Integers
const uint32_t NORMAL_BALL_SAVE_MS_STANDARD = 10000UL;
const uint32_t NORMAL_BALL_SAVE_MS_COOP = 5000UL;
const uint32_t NORMAL_BALL_SAVE_MS_QUICK = 15000UL;
const uint32_t MULTIBALL_BALL_SAVE_MS = 30000UL;
uint32_t ballsavetime = NORMAL_BALL_SAVE_MS_STANDARD;
int extraball = 0;
boolean extraBallLit = LOW;
boolean coopTeamExtraBallAwarded = LOW;
// A szenzoronkenti kuszobok a h_analog_test.ino-ban elnek (EEPROM-bol
// toltve). Az Arduino preprocesszor csak FUGGVENY-prototipust general
// automatikusan, valtozohoz nem - a .ino-k osszefuzesekor pedig ez a fajl
// van elol, ezert kell ide az explicit extern.
extern uint16_t analogThreshold[];

int BIS = 0;
int BIP;
int player = 1;       // Player
int ball = 1;         // Actual Ball number
int numofplayers = 1; // Number of players

// A selector es a ruleset-policy kozos, tipusos alapja. Ebben a
// merfoldkoben meg csak a Standard aktiv; a tobbi ertek kesobbi lepesben
// kap sajat viselkedest. Az explicit uint8_t alap tipus tartja minimalisan
// az AVR SRAM-igenyt es a soros protokoll meretet.
enum GameMode : uint8_t {
  GAME_STANDARD = 0,
  GAME_COOP,
  GAME_QUICK,
  GAME_MUNCHIES,
  GAME_MULTIBALL_MAYHEM
};

GameMode selectedGameMode = GAME_STANDARD;
// A valasztott mod csak a player-select szerkesztheto allapota. Inditaskor
// kulon lezarjuk az aktiv rulesetet, hogy egy kesobbi selector/reset ag vagy
// memoriaban maradt bemeneti esemeny ne tudja menet kozben Standardra valtani.
GameMode runningGameMode = GAME_STANDARD;
const uint8_t GAME_MODE_COUNT = 5;
const uint8_t GAME_MODE_MASK_ALL = (1U << GAME_MODE_COUNT) - 1U;

enum ArcadeGame : uint8_t {
  ARCADE_MUNCHIES = 0,
  ARCADE_PUFF_N_RIFF,
  ARCADE_GAME_COUNT
};

ArcadeGame selectedArcadeGame = ARCADE_MUNCHIES;
ArcadeGame runningArcadeGame = ARCADE_MUNCHIES;

enum WeedMultiballStartContext : uint8_t {
  WEED_MB_FROM_QUALIFICATION = 0,
  WEED_MB_FROM_CHALLENGE
};

enum MunchiesStartContext : uint8_t {
  MUNCHIES_FROM_VUK = 0,
  MUNCHIES_STANDALONE_CHALLENGE,
  PUFF_STANDALONE_CHALLENGE
};
// Timers
unsigned long shoottimer2 = 0;
unsigned long ballsavetimer = 0;
unsigned long ballHandlerSkipTimer = 0;
unsigned long maxBallSwTimer = 0;
/////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////
/// Variables for Cheech and Chong 
// Pins
int chongSwitch = 7; // Chong Trigger
int cheechSwitch = 12; // Cheech Trigger
// Boolean
boolean chongLightActiveSw = LOW;
boolean cheechLightActiveSw = LOW;
boolean cncCollectionLit[] = { LOW, LOW, LOW, LOW, LOW };
boolean chongoffsw = LOW;
boolean cheechoffsw = LOW;
boolean chongactive = LOW;
boolean CollectSw = 0;
// Integers
// (cheechspeech/chongspeech valtozok megszuntek: a beszedvalasztas mostmar
//  a PlaySpeech() helper + track-tombok dolga)
// Timers
unsigned long cheechoffswtimer = 0;
unsigned long chongoffswtimer = 0;
// Arrays
int cheechCollectives[] = { 0, 0, 0, 0, 0 };
int chongCollectives[] = { 0, 0, 0, 0, 0 };
/////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////
/// Variables for Shooterlane 
// Pins
int shooterLaneSwitch = 13; // shooterlane switch
int shooterlaneCoil = 6; // shooterlane kicker
int ballShooterButton = 51; // ballShooterSwitch
// Booleans
boolean AutoKick = LOW;
boolean kick = LOW;
boolean firstplay = HIGH;
boolean shooterLaneWasClosed = LOW;
// Timers
unsigned long kicktimer = 0;
unsigned long shooterLaneClosedAt = 0;
const unsigned long SHOOTER_LANE_REKICK_MS = 1000UL;
/////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////
/// Variables for Ufo
// Pins
int ufoCoil = 37; // output ufo
// Booleans
boolean ufoInactivesw = 0;
boolean ufoEjectSaveStarted = LOW;
boolean ufoRejectSirenStarted = LOW;
boolean ufoCoilPulseActive = LOW;
unsigned long ufoCoilPulseStartedAt = 0;
const unsigned long UFO_COIL_PULSE_MS = 50UL;
UfoEjectGuard ufoEjectGuard;
VukRecoveryState vukRecovery = VUK_RECOVERY_IDLE;
// Integers
int ufoanalog = 0;
int ufoMinus = 0; // pontlopasnal (lottery 8): a kirabolt jatekos sorszama
enum UfoPartyTier : uint8_t {
  UFO_PARTY_NONE = 0,
  UFO_PARTY_CASHOUT = 1,
  UFO_PARTY_SUPER_CASHOUT = 2,
  UFO_PARTY_FEATURE_WHEEL = 3,
  UFO_PARTY_LOVE_PACK = 4,
  UFO_PARTY_QUICK_RANDOM = 5
};
uint8_t ufoAwardTier = UFO_PARTY_NONE;
uint16_t ufoWheelSession = 0;
boolean ufoWheelWaiting = LOW;
boolean ufoWheelResultVoicePlayed = LOW;
unsigned long ufoWheelStartedAt = 0;
unsigned long ufoWheelLastSendAt = 0;
unsigned long ufoWheelChaseStartedAt = 0;
const unsigned long UFO_WHEEL_RETRY_MS = 500UL;
const unsigned long UFO_WHEEL_RESULT_VOICE_MS = 5000UL;
// A GUI 6 mp-es Wheel sequence-e utan erkezik a DONE; az Extra Ball/Hurry
// eredmenyvideo mar a jutalommal parhuzamosan fut. Kapcsolathibanal 12 mp
// utan is tovabblepunk, hogy a golyo ne ragadjon a VUK-ban.
const unsigned long UFO_WHEEL_TIMEOUT_MS = 12000UL;
const unsigned long UFO_LOTTERY_HOLD_MS = 5500UL;
// Ufo9 PNG frame 117 (~3.5 mp) az elso robbanas. A hangcsomag erre a
// jelenetre van idozitve, nem a VUK kesobbi kidobasara.
const unsigned long SPACECOKE_EXPLOSION_CUE_MS = 3500UL;
boolean spaceCokeAudioPending = LOW;
unsigned long spaceCokeAudioCueAt = 0;
// Timers
unsigned long ufoInactiveTimer = 0;
unsigned long ufoshoottimer = 0;
unsigned long ufoshoottimer2 = 0;
unsigned long ufoDetectStartedAt = 0;
const unsigned long UFO_DETECT_STABLE_MS = 30UL;
/////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////
/// Variables for Weed
// Pins
int d8 = 8;
int d9 = 9;
int d10 = 10;
int d11 = 11;
// Integers
int weedswitch1 = 0;
int weedswitch2 = 0;
int weedswitch3 = 0;
int weedswitch4 = 0;
// Booleans
boolean weedoff = LOW;
boolean weedmultibool = LOW;
boolean weedblastbool = LOW;
/////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////
/// Variables for Loop
// Pins
int loopSwitchTop = 30; // Felső loop
int loopSwitchSide = 43; // loop alsó
// Booleans
boolean looplightbool = LOW;
boolean loopsw = LOW;
boolean loopSideLatched = LOW; // kulon el-retesz: a top utan azonnali side is ervenyes
// Timers
unsigned long looptimer = 0;
unsigned long loopswt = 0;
/////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////
/// Variables for Light Effect
// (Az EffectID tablak az effect_data.h-ba kerultek.)



/////////////////////////////////////////////////////////////////
/// Misc


// int cheechAlleySwitch = "D42"; // cheech alley
int startButton = 47; // start
// int d49 = 49; // unused
int giftsw = 0;
int intmon = 1;
int heysoundcounter = 0;
// Szervizmenu: attractban Bal -> Shoot -> Jobb -> Start nyitja meg.
// A 4-es intmon kizarolag a GUI szervizmenu hardveres vezerlese, nem jatekmod.
uint8_t serviceComboStep = 0;
unsigned long serviceComboLastPress = 0;
boolean serviceLeftHeld = LOW;
boolean serviceRightHeld = LOW;
boolean serviceShootHeld = LOW;
boolean serviceStartHeld = LOW;
const unsigned long SERVICE_COMBO_STEP_TIMEOUT_MS = 2000UL;
unsigned long serviceLeftMenuLastAt = 0;
unsigned long serviceRightMenuLastAt = 0;
const unsigned long SERVICE_LEFT_DEBOUNCE_MS = 220UL;
const unsigned long SERVICE_RIGHT_DEBOUNCE_MS = 140UL;
boolean serviceExitWaitStartRelease = LOW;
// Jatek kozbeni szerviz-belepes: az ot Start csak "elesiti" a kodot,
// maga a Bal -> Shoot -> Jobb -> Start sor inditja a biztonsagos leallitast.
uint8_t serviceGameStartCount = 0;
unsigned long serviceGameLastStartAt = 0;
boolean serviceGameStartHeld = LOW;
boolean serviceGameArmed = LOW;
unsigned long serviceGameArmedAt = 0;
const unsigned long SERVICE_GAME_START_WINDOW_MS = 2500UL;
const unsigned long SERVICE_GAME_ARMED_TIMEOUT_MS = 8000UL;

// Szervizbe lepve a GUI rogton menu-re valt, a firmware pedig a hatterben
// varja meg, hogy minden golyo visszakeruljon a tarba.
boolean serviceAbortActive = LOW;
boolean serviceAbortUfoTried = LOW;
boolean serviceAbortShooterPulse = LOW;
boolean serviceAbortShooterTried = LOW;
unsigned long serviceAbortShooterAt = 0;
unsigned long serviceAbortFullSince = 0;
// Commercial-style plumb-bob tilt: ket figyelmeztetes utan a harmadik,
// kulonallo harangerintes tilteli az aktualis golyot.
const uint8_t TILT_WARNINGS_ALLOWED = 2;
const unsigned long TILT_SETTLE_MS = 750UL;
uint8_t tiltWarnings = 0;
int shootLightCycle;
int colorcode;
int offset = 0;
int effectID = 0;
int weedmulticounter = 0;
int weedblastcounter = 0;
int looplightcounter = 0;
int feny[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
int hurryhitcounter = 0;
// A palettas futofeny elso LED-je: 0, ha a teljes also szalagot festi,
// 68, ha egy baked effekt hasznalja a 0-67 tartomanyt es a futofeny
// csak a folso szalagon (68-114) marad. Regi neve 'fasz' volt.
int runLightStartLed = 0;
int randGift = 0;
boolean hurryhitbool = 0;
boolean shooteffbool = LOW;
boolean blinky = LOW;
boolean ledState = LOW;
boolean cigarState = LOW;
boolean initlight = HIGH;
boolean Inittable = LOW;
boolean sendDsw = LOW;
boolean sltimesw = LOW;
boolean weedtableindicator = LOW;
boolean effect = LOW;
boolean effectState = LOW;
boolean addPlayersw = LOW;
boolean lfHscSw = 0;
boolean rfHscSw = 0;
boolean shHscSw = 0;
boolean stHscSw = 0;
boolean hurryUpState = LOW;
enum HurryLightZone : uint8_t {
  HURRY_ZONE_CNC = 0,
  HURRY_ZONE_CHONG,
  HURRY_ZONE_WEED,
  HURRY_ZONE_CHEECH,
  HURRY_ZONE_FISHTANK,
  HURRY_ZONE_SLING_RIGHT,
  HURRY_ZONE_BALLSAVE,
  HURRY_ZONE_SLING_LEFT,
  HURRY_ZONE_COUNT
};
// Fizikai kor: CnC -> Chong -> WEED -> Cheech -> Fishtank -> jobb sling ->
// bonus/ballsave blokk -> bal sling -> vissza CnC. Az also, korabban
// nevesitetlen LED-ek a ket sling kornyezetenek fenycsovai.
const uint8_t hurryPathLed[] PROGMEM = {
  LED_CNC_AMBIENT, LED_CNC_C1, LED_CNC_AMP, LED_CNC_C2,
  LED_CHONG_IND,
  LED_WEED_W, LED_WEED_E1, LED_WEED_E2, LED_WEED_D,
  LED_CHEECH_IND,
  LED_FISH, LED_TANK, LED_FISHTANK_AMBIENT,
  14, 13, 12, 11,
  LED_BONUS_X2, LED_BONUS_X4, LED_BALLSAVE, LED_BONUS_X6, LED_BONUS_X8,
  5, 4, 1, 0
};
const uint8_t hurryPathZone[] PROGMEM = {
  HURRY_ZONE_CNC, HURRY_ZONE_CNC, HURRY_ZONE_CNC, HURRY_ZONE_CNC,
  HURRY_ZONE_CHONG,
  HURRY_ZONE_WEED, HURRY_ZONE_WEED, HURRY_ZONE_WEED, HURRY_ZONE_WEED,
  HURRY_ZONE_CHEECH,
  HURRY_ZONE_FISHTANK, HURRY_ZONE_FISHTANK, HURRY_ZONE_FISHTANK,
  HURRY_ZONE_SLING_RIGHT, HURRY_ZONE_SLING_RIGHT,
  HURRY_ZONE_SLING_RIGHT, HURRY_ZONE_SLING_RIGHT,
  HURRY_ZONE_BALLSAVE, HURRY_ZONE_BALLSAVE, HURRY_ZONE_BALLSAVE,
  HURRY_ZONE_BALLSAVE, HURRY_ZONE_BALLSAVE,
  HURRY_ZONE_SLING_LEFT, HURRY_ZONE_SLING_LEFT,
  HURRY_ZONE_SLING_LEFT, HURRY_ZONE_SLING_LEFT
};
const uint8_t HURRY_PATH_COUNT = sizeof(hurryPathLed) / sizeof(hurryPathLed[0]);
const unsigned long HURRY_CHASE_STEP_MS = 85UL;
const unsigned long HURRY_HIT_FADE_MS = 1400UL;
unsigned long hurryChaseStartedAt = 0;
unsigned long hurryHitAt[HURRY_ZONE_COUNT] = { 0 };
// Player select mod (intmon == 3)
boolean selArmSw = LOW;
boolean selShootSw = LOW;
boolean selLeftSw = LOW;
boolean selRightSw = LOW;
boolean arcadeMenuActive = LOW;
unsigned long selShootTimer = 0;
unsigned long selTimeoutTimer = 0;
boolean modeSelectGrooveSeenPlaying = LOW;
const unsigned long MODE_SELECT_AUDIO_GRACE_MS = 1000UL;
const unsigned long MODE_SELECT_FALLBACK_TIMEOUT_MS = 180000UL;
const unsigned long MODE_SELECT_CONFIRM_HOLD_MS = 1600UL;
const unsigned long MODE_SELECT_CONFIRM_FADE_MS = 650UL;
const unsigned long MODE_SELECT_CONFIRM_MS =
    MODE_SELECT_CONFIRM_HOLD_MS + MODE_SELECT_CONFIRM_FADE_MS;
unsigned long selLeftTimer = 0;
unsigned long selRightTimer = 0;
unsigned long selModeLastSendAt = 0;
const unsigned long GAME_MODE_SNAPSHOT_MS = 500UL;
boolean weedhurryswitch1 = 0;
boolean weedhurryswitch2 = 0;
boolean weedhurryswitch3 = 0;
boolean weedhurryswitch4 = 0;
boolean tiltContactLatched = LOW;
boolean ballTilted = LOW;


unsigned long weedhurrytimer1 = 0;
unsigned long weedhurrytimer2 = 0;
unsigned long weedhurrytimer3 = 0;
unsigned long weedhurrytimer4 = 0;
unsigned long hurryUpTimer = 0;
// A Hurry Up hossza. Korabban ket helyen bedrotozott 80000 volt; a GUI a
// visszaszamlalashoz megkapja az erteket, igy elég itt atirni.
const unsigned long HURRY_UP_DURATION_MS = 60000UL;
// A nevbeiro gombok ismetlesi gatja: egy leutes utan ennyi ideig nem
// fogadunk el ujat ugyanattol a gombtol (a gomb felengedese is kell).
// Ez a betuleptetes felso sebessege. 2026-12-04: 250 -> 125 ms, mert a
// jatekos pont ketszer olyan gyorsan leptetett volna, mint amit engedett.
// A perges ehhez kepest 1-5 ms, tehat meg mindig nagysagrendekkel alatta van.
const unsigned long HISCORE_KEY_REPEAT_MS = 125UL;
unsigned long stHscTimer = 0;
unsigned long lfHscTimer = 0;
unsigned long rfHscTimer = 0;
unsigned long shHscTimer = 0;
unsigned long addPlayerTimer = 0;
unsigned long CollectTimer = 0;
unsigned long bonus = 0;
unsigned long score[] = {0, 0, 0, 0, 0}; // index 1..4 = players, [0] unused
unsigned long weedm[] = {0, 0, 0, 0, 0};
unsigned long previousMillis = 0;
unsigned long blinkypreviousMillis = 0;
unsigned long cigarpreviousMillis = 0;
unsigned long effectpreviousMillis = 0;
unsigned long weedtimer = 0;
unsigned long sltimer = 0;
unsigned long gsltimer = 0;
unsigned long gsrtimer = 0;
unsigned long bonusxtimer1 = 0;
unsigned long bonusxtimer2 = 0;
unsigned long bonusxtimer3 = 0;
unsigned long bonusxtimer4 = 0;
unsigned long sendDtimer = 0;
unsigned long weedswitchtimer = 0;
unsigned long cigartime = 0;
unsigned long weedtableindicatortimer = 0;
unsigned long hurryUppreviousMillis = 0;
unsigned long heysoundtimer = 0;
unsigned long tiltOpenSince = 0;
const long interval = 100; // Ledstate blinktime intervall


void setup() {
  // Elso dolgunk: a szabad SRAM befestese, hogy a stack melysege
  // utolag mergeto legyen (l_ram_watch.ino). Semmi mast nem hiv.
  RamWatchPaint();
  AnalogThresholdsLoad(); // EEPROM-ban tarolt szenzor-kuszobok (h_analog_test.ino)

  FastLED.addLeds<LED_TYPE, DATA_PIN, COLOR_ORDER>(leds, NUM_LEDS).setCorrection( TypicalLEDStrip );
  FastLED.setBrightness(  BRIGHTNESS );

  currentPalette = RainbowColors_p;
  //  currentPalette = SetupBlackAndWhiteStripedPalette();
  currentBlending = NOBLEND;

  Wire.begin();
  // Az AVR Wire I2C-hibanal kulonben vegtelenul varhatna a szervo UNO-ra.
  Wire.setWireTimeout(25000UL, true);
  Serial.begin(115200); // a Python GUI-hoz igazitva (a regi 9800 a 9600 elgepelese volt)

  pinMode(PIN_A0, INPUT); // Ball 1
  pinMode(PIN_A1, INPUT); // Ball 2
  pinMode(PIN_A2, INPUT); // Ball 3
  pinMode(PIN_A3, INPUT); // Ball 4
  pinMode(PIN_A4, INPUT); // Ball 5
  pinMode(PIN_A5, INPUT); // UFO
  pinMode(a8, OUTPUT);
  pinMode(a10, INPUT);
  pinMode(PIN_A12, INPUT_PULLUP); // Tilt SW
  pinMode(PIN_A13, OUTPUT); // Reset
  pinMode(rightSlingshotSwitch, INPUT_PULLUP);
  pinMode(ballTroughCoil, OUTPUT);
  pinMode(shooterlaneCoil, OUTPUT);
  pinMode(chongSwitch, INPUT_PULLUP);
  pinMode(d8, INPUT_PULLUP);
  pinMode(d9, INPUT_PULLUP);
  pinMode(d10, INPUT_PULLUP);
  pinMode(d11, INPUT_PULLUP);
  pinMode(cheechSwitch, INPUT_PULLUP);
  pinMode(shooterLaneSwitch, INPUT_PULLUP);
  pinMode(cncLetterC1st, INPUT_PULLUP);
  pinMode(cncLetterN, INPUT_PULLUP);
  pinMode(fishTankSwitch1, INPUT_PULLUP);
  pinMode(fishTankSwitch2, INPUT_PULLUP);
  pinMode(daveLaneSwitchA, INPUT_PULLUP);
  pinMode(daveLaneSwitchD, INPUT_PULLUP);
  // Pin 20 and 21 is reserved for Wire
  pinMode(daveLaneSwitchV, INPUT_PULLUP);
  pinMode(daveLaneSwitchE, INPUT_PULLUP);
  pinMode(rightFlipperBat, OUTPUT);
  pinMode(cncLetterC3rd, INPUT_PULLUP);
  pinMode(rightflipperButton, INPUT_PULLUP);
  pinMode(leftFlipperButton, INPUT_PULLUP);
  pinMode(rightSlingshotCoil, OUTPUT);
  pinMode(leftSlingshotCoil, OUTPUT);
  pinMode(loopSwitchTop, INPUT_PULLUP);
  pinMode(rightSlingshotSwitch, INPUT_PULLUP);
  pinMode(leftSlingshotSwitch, INPUT_PULLUP);
  pinMode(pop3Coil, OUTPUT);
  pinMode(pop1Coil, OUTPUT);
  pinMode(pop1Switch, INPUT_PULLUP);
  pinMode(pop2Switch, INPUT_PULLUP);
  pinMode(pop2Coil, OUTPUT);
  pinMode(ufoCoil, OUTPUT);
  pinMode(spinnerSwitch, INPUT_PULLUP);
  pinMode(pop3Switch, INPUT_PULLUP);
  pinMode(gateSwitch3, INPUT_PULLUP);
  pinMode(leftFlipperBat, OUTPUT);
  //pinMode(cheechAlleySwitch, INPUT_PULLUP);
  pinMode(loopSwitchSide, INPUT_PULLUP);
  pinMode(gateSwitch2, INPUT_PULLUP);
  pinMode(gateSwitch1, INPUT_PULLUP);
  // pin 18 (TX1) es 19 (RX1) a wavTrigger Serial1-e, ne hasznald masra!
  // pin 46 es 48 felszabadult (regen AltSoftSerial volt rajtuk)
  pinMode(startButton, INPUT_PULLUP);
  //pinMode(d49, INPUT_PULLUP);
  pinMode(bridgeLowSwitch, INPUT_PULLUP);
  pinMode(ballShooterButton, INPUT_PULLUP);
  pinMode(bridgeHighSwitch, INPUT_PULLUP);
  //pinMode(d53, INPUT_PULLUP);

  // Minden nagyaramu kimenet determinisztikusan LOW legyen meg a WAV Trigger
  // egy masodperces init-varakozasa es a CoilGuard megszakitas inditasa elott.
  // Ez a bootloaderbol/elozo sketchbol maradt PORT-latch impulzust is kizarja.
  const uint8_t coilOutputs[] = {
    (uint8_t)ballTroughCoil, (uint8_t)shooterlaneCoil,
    (uint8_t)leftSlingshotCoil, (uint8_t)rightSlingshotCoil,
    (uint8_t)pop1Coil, (uint8_t)pop2Coil, (uint8_t)pop3Coil,
    (uint8_t)ufoCoil, (uint8_t)leftFlipperBat, (uint8_t)rightFlipperBat
  };
  for (uint8_t i = 0; i < sizeof(coilOutputs); i++) {
    digitalWrite(coilOutputs[i], LOW);
  }

  //// Wav Trigger Init
  wTrig.start();
  delay(1000);
  wTrig.setReporting(true); // a mode-select zene valodi veget figyeljuk
  wTrig.stopAllTracks();
  wTrig.masterGain(0);
  wTrig.trackPlayPoly(TRK_BOOT);

#ifndef SIM_MODE
  Serial.println("BOOT,NORMAL,115200");
  RamWatchPrint(); // alapvonal: ennyi szabad hely volt bootkor
#endif

  
  CoilGuardInit(); // tekercsvedelem (e_coil_guard.ino) - a pinMode-ok UTAN kell!
  SimInit();       // probapadi szimulator (f_sim_mode.ino) - eles buildben ures

  heysoundtimer = millis();
  digitalWrite(PIN_A13, HIGH);
}

void loop() {
  ServiceBallSearchPulse();
  EnforceFlipperState(); // UI/summary must drop held flippers before any slow I/O.
  CoilGuardReport(); // jelzi a sorosra, ha a tekercsvedelem kozbelepett
  RamWatchReport(); // csak uj SRAM-melypontnal szolal meg (l_ram_watch.ino)
  SimPoll();         // probapadi szimulator lepteto - eles buildben ures
  UpdateBallTrough(); // Physical observation also runs during UI and minigame ownership.
  AnalogTestPoll();  // analog teszt-stream a szerviz menunek (h_analog_test.ino)
  PollControlSerial(); // Highscore Exit es LT/MG parancsok kozos sorparserben.
  ServiceTroughSafety(); // Fault reporting is independent of sensor logging.
  SensorTelemetryPoll(); // kapcsolhato 10 Hz-es nyers tar/UFO diagnosztika
  ServiceSwitchLog();    // kapcsolhato, el-vezerelt digitalis bemenet-naplo
  PollTroughEdgeLog();
  ServiceWeedMeter(); // Legfeljebb 25 ms-os I2C probalkozas a jateklogika elott.

  if (intmon != 0) { // 1 = attract, 2 = hiscore/nevbevitel, 3 = player select
    StopBallSearch(F("PLAY_ENDED"), true);
    intmMode();
    if (intmon != 0) {
      // Az attract/UI modokban nem futhat a shooter auto-kick es mas
      // jatektekercs-logika, de a kozosen hasznalt LED-kirajzolasnak igen:
      // kulonben highscore utan a firmware visszavalt ugyan attractra,
      // csak a palya fagyott fenykep marad.
      static int attractLightIndex = 0;
      attractLightIndex++;
      FillLEDsFromPaletteColors(attractLightIndex, 0);
      RunLightTest();
      FastLED.show();
      delay(1000 / UPDATES_PER_SECOND);
      return;
    }
  }


  if (intmon == LOW) {
    if (PollGameplayServiceEntry()) return;
    StandaloneMunchiesUpdate();
    if (ballTilted == HIGH) {
      UpdateTiltCollection();
    }
    else if (StandaloneMunchiesOwnsGameLoop()) {
      // A standalone challenge sajat lifecycle-ja alatt nincs fizikai
      // golyojatek; ugyanaz a MunchiesUpdate kezeli a cabinet inputot.
      if (MunchiesOwnsGameLoop()) MunchiesUpdate();
      DisableGameplayCoilsForService();
      WriteLoggedCoil(ufoCoil, LOW);
    }
    else if (MunchiesOwnsGameLoop()) {
      // A golyo a VUK-ban parkol: a fizikai jateklogika es a flippertekercsek
      // szunetelnek, de a soros input, watchdog es tekercsvedelem tovabb fut.
      MunchiesUpdate();
    }
    else {
      MayhemUpdate();
      // Az egyszeri Initlights() nem eleg az overlayek ala: a teljesen
      // statikus LED-ek alapjat minden frame-ben ujra fel kell epiteni.
      RestoreStaticPlayfieldLeds();
      Multiball();
      Loopshoot();
      Ballhandler();
      Weed();
      Pops();
      Weedspinner();
      Gate();
      Initlights();
      Blinktimer();
      Left_Flipper();
      Right_Flipper();
      Right_Slingshot();
      Left_Slingshot();
      CnC();
      Fishtank();
      Chong_switch();
      Cheech_switch();
      UFOO();
      Dave_switch();
      BonusXLed();
      SendData();
      Ballsave();
      Collectives();
      BridgeLow();
      BridgeHigh();
      HurryUp();
      Tilt();
      MayhemEnforceSafety();
      GiftRunlight();     // gift-fazis futofeny az inaktiv postokon (Weed/CnC/Fishtank UTAN!)
#ifdef FX_PROFILE
      unsigned long fxProfileStart = micros();
#endif
      RunOverlayEffect(); // overlay/canvas effekt: rarajzol a jatek-fenyre (subsystemek UTAN!)
      RunLightEffect();   // full fenyeffekt-motor (effect == HIGH eseten atveszi a palyat)
      RunUfoWheelChaseLights(); // a Wheel szines pixelei ALATT latszo korbefuto fenynyalab
      RunHurryUpLights(); // proceduralis chase + lassan kihunyo talalati retegek
      RunHurryUpBakedOverlay(); // ID6 legfelso reteg; fekete/magenta = atlatszo
#ifdef FX_PROFILE
      static unsigned long fxProfileMax = 0, fxProfileReport = 0;
      unsigned long fxProfileElapsed = micros() - fxProfileStart;
      if (fxProfileElapsed > fxProfileMax) fxProfileMax = fxProfileElapsed;
      if (millis() - fxProfileReport >= 1000UL) {
        Serial.print("FX_US_MAX,"); Serial.println(fxProfileMax);
        fxProfileMax = 0; fxProfileReport = millis();
      }
#endif
    }
  }

  {
    static int startIndex = 0;
    startIndex = startIndex + 1; /* motion speed */

    // A palettas futofeny mindig fut. effect==LOW: a runLightStartLed-tol (0 vagy 68 a
    // jatekallapottol fuggoen). effect==HIGH: a baked effekt birtokolja a
    // 0-67-et, de a 68-114 felso szalag TOVABB fut (start = 68), hogy ne
    // alljon meg a baked animacio ~masodpercei alatt.
    FillLEDsFromPaletteColors(startIndex, (effect == LOW) ? runLightStartLed : 68);
  }
  TickBallSearch();
  EnforceFlipperState(); // Also cover a mode change during this gameplay pass.
  RunMunchiesLights(); // minijatek alatt a legutolso jatekfeny-reteg
  RunLightTest(); // szerviz-menu light test: ha aktiv, feluliria a leds[]-et (loopolva, csak vizualis)
  FastLED.show();
  // A FastLED.delay() a varakozas alatt ismetelten show()-t hivhat. WS2812-n
  // a show megszakitasokat tilt (~3.5 ms / 115 LED), ezert a folyamatos
  // ujrakuldes a Mega soros RX byte-jait elvesztette (AT_SAVE / MG_ALIVE).
  // A sima delay alatt az UART megszakitasok elnek, a parser a kovetkezo
  // loopban hianytalanul kiolvassa a hardveres puffert.
  delay(1000 / UPDATES_PER_SECOND);



}

///////////////////////////////////
///////////////////////////////////
//// BALLHANDLER
///////////////////////////////////
///////////////////////////////////

void ResetBallDrainQualification() {
  fullTroughTiming = LOW;
  ballDrainArmed = LOW;
}

void ResetTroughSensorFilters() {
  fullServeRoutePending = LOW;
  troughFullPending = LOW;
  troughFullConflict = LOW;
  troughKnownMask = 0;
  troughStableMask = 0;
  troughSampled = LOW;
  troughObservedValid = LOW;
  troughObservedConfirmed = LOW;
  troughDepartureSeen = LOW;
  fullTroughTiming = LOW;
}

void ResetTrustedTroughForNewGame() {
  troughHoldActive = LOW;
  ResetPendingBallSaves();
  trustedTroughInitialized = LOW;
  troughDelivery = TROUGH_IDLE;
  troughHasFed = LOW;
  troughLaneArrivalSeen = LOW;
  shooterSampled = LOW;
  WriteLoggedCoil(ballTroughCoil, LOW);
  shoot = LOW;
  if (!troughSafetyFaultLatched) ClearTroughFault();
  ResetTroughSensorFilters();
  ResetBallDrainQualification();
}

void SampleTroughSensors(unsigned long now, boolean continuous) {
  const uint8_t pins[] = {PIN_A0, PIN_A1, PIN_A2, PIN_A3, PIN_A4, PIN_A5};
  const uint8_t previousMask = troughStableMask;
  const uint8_t previousKnown = troughKnownMask;
  sensorLogRawBIS = 0;
  for (uint8_t i = 0; i < sizeof(pins); i++) {
    const uint16_t value = AnalogSensorReadStable(pins[i]);
    sensorLogRaw[i] = value;
    if (i == TROUGH_BALL_COUNT) break;
    const uint16_t threshold = analogThreshold[i];
    if (value < threshold) sensorLogRawBIS++;
    const uint8_t bit = 1U << i;
    const uint16_t lower = threshold > TROUGH_SENSOR_HYSTERESIS
        ? threshold - TROUGH_SENSOR_HYSTERESIS : 0;
    const uint16_t upper = threshold + TROUGH_SENSOR_HYSTERESIS < 1023U
        ? threshold + TROUGH_SENSOR_HYSTERESIS : 1023U;
    if (value <= lower) {
      troughStableMask |= bit;
      troughKnownMask |= bit;
    } else if (value >= upper) {
      troughStableMask &= ~bit;
      troughKnownMask |= bit;
    }
  }
  if (!continuous || troughStableMask != previousMask || troughKnownMask != previousKnown) {
    troughFullPending = LOW;
    troughMaskSince = now;
    fullTroughTiming = LOW;
  }
  uint8_t count = 0;
  for (uint8_t bits = troughStableMask; bits != 0; bits >>= 1) count += bits & 1U;
  troughObservedCount = count;
  troughObservedValid = troughKnownMask == 0x1FU && troughStableMask == (1U << count) - 1U;
  troughObservedConfirmed = troughObservedValid && now - troughMaskSince >= TROUGH_SETTLE_MS;
}

void ObserveTroughShooter(unsigned long now, boolean continuous) {
  const boolean closed = SimDigitalRead(shooterLaneSwitch) == LOW;
  if (!shooterSampled) {
    shooterSampled = HIGH;
    shooterLaneClosed = closed;
    shooterOpenedAt = now;
  }
  if (!continuous || closed != shooterRawClosed) {
    shooterRawClosed = closed;
    shooterRawSince = now;
  }
  if (closed == shooterLaneClosed || now - shooterRawSince < SHOOTER_SWITCH_DEBOUNCE_MS) return;
  shooterLaneClosed = closed;
  if (!closed) {
    shooterOpenedAt = now;
    // Telemetry only. The transaction and the debounced route gate decisions.
    shoot = LOW;
  } else if (troughDelivery != TROUGH_IDLE && !troughLaneArrivalSeen) {
    // Capture the first edge even if debounce finishes inside the timeout
    // grace interval. The delivery state machine classifies it below.
    troughLaneArrivalAt = shooterRawSince;
    troughLaneArrivalSeen = HIGH;
  }
}

boolean TroughSampleFresh(unsigned long now) {
  return troughSampled && now - troughLastSampleAt <= TROUGH_MAX_SAMPLE_GAP_MS;
}

boolean ShooterRouteClear(unsigned long now) {
  return TroughSampleFresh(now) && !shooterLaneClosed && !shooterRawClosed &&
         SimDigitalRead(shooterLaneSwitch) == HIGH && kick == 0 &&
         now - shooterRawSince >= SHOOTER_SWITCH_DEBOUNCE_MS &&
         now - shooterOpenedAt >= SHOOTER_CLEAR_MS;
}

boolean TroughUfoBusy() {
  return sensorLogRaw[5] < analogThreshold[5] || ufoCoilPulseActive || ufoshoot != 0 ||
         ufoDetectStartedAt != 0 || ufoWheelWaiting == HIGH;
}

void SetTroughFault(uint8_t code, unsigned long now) {
  if (troughSafetyFaultLatched == HIGH) return;
  if (troughFaultCode != code) {
    troughFaultCode = code;
    troughFaultSince = now;
    troughFaultReported = LOW;
  }
}

void ClearTroughFault() {
  if (troughSafetyFaultLatched == HIGH) return;
  troughFaultCode = 0;
  troughFaultSince = 0;
  troughFaultReported = LOW;
}

void SendTroughSafetyState() {
  Serial.print(F("TROUGH_SAFETY,FAULT,"));
  Serial.print(troughFaultCode);
  Serial.print(','); Serial.print(BIS);
  Serial.print(','); Serial.print(troughObservedCount);
  Serial.print(','); Serial.println(troughFeedSeq);
  troughSafetyLastReportAt = millis();
}

void LatchTroughSafetyFault(uint8_t code, unsigned long now) {
  if (troughSafetyFaultLatched == HIGH) return;
  SetTroughFault(code, now);
  troughSafetyFaultLatched = HIGH;
  // Evidence from before the contradiction cannot vouch for a recovery.
  if (code == 4) troughDepartureSeen = LOW;
  // Keep the prior ball's eligibility, but discard its full-rack timer.
  // The safety latch blocks both drain and feed until the rack is proven.
  fullTroughTiming = LOW;
  SendTroughSafetyState();
}

void BeginTroughRecheck(unsigned long now) {
  troughDelivery = TROUGH_UNCERTAIN;
  SetTroughFault(TROUGH_RECHECK_CODE, now);
  fullTroughTiming = LOW;
  SendTroughSafetyState();
  Serial.print(F("TROUGH_RECHECK,")); Serial.print(TROUGH_RECHECK_CODE);
  Serial.print(F(",WAITING,"));
  if (!troughLaneArrivalSeen) Serial.print(F("LANE_ARRIVAL_UNCONFIRMED"));
  else if (troughFullConflict) Serial.print(F("RACK_LANE_CONFLICT"));
  else if (troughLaneArrivalAt - troughFeedStartedAt > TROUGH_ARRIVAL_TIMEOUT_MS)
    Serial.print(F("LATE_LANE_ARRIVAL"));
  else Serial.print(F("SOURCE_DEPARTURE_UNCONFIRMED"));
  Serial.print(F(",feed=")); Serial.print(troughFeedSeq);
  Serial.print(F(",before=")); Serial.print(troughStockBefore);
  Serial.print(F(",observed=")); Serial.print(troughObservedCount);
  Serial.print(F(",mask=")); Serial.print(troughStableMask);
  Serial.print(F(",confirmed=")); Serial.print(troughObservedConfirmed ? 1 : 0);
  Serial.print(F(",lane_seen=")); Serial.print(troughLaneArrivalSeen ? 1 : 0);
  Serial.print(F(",source_seen=")); Serial.print(troughDepartureSeen ? 1 : 0);
  Serial.print(F(",recheck_delay_ms=")); Serial.println(TROUGH_RECHECK_DELAY_MS);
}

void ServiceTroughSafety() {
  if (millis() - troughSafetyLastReportAt < TROUGH_SAFETY_REPORT_MS) return;
  if (troughSafetyFaultLatched == HIGH || troughDelivery == TROUGH_UNCERTAIN) {
    SendTroughSafetyState();
  } else if (trustedTroughInitialized == HIGH) {
    // Resynchronize a reconnected GUI, including a lost recovery message.
    Serial.println(F("TROUGH_SAFETY,OK"));
    troughSafetyLastReportAt = millis();
  }
}

boolean TroughFullAndClear(unsigned long now) {
  return troughObservedConfirmed && troughObservedCount == TROUGH_BALL_COUNT &&
         ShooterRouteClear(now) && !TroughUfoBusy();
}

void HoldFullRackDecisions(unsigned long now) {
  troughHoldStartedAt = now;
  troughHoldActive = HIGH;
  fullTroughTiming = LOW;
}

boolean FullRackOnHold(unsigned long now) {
  if (troughHoldActive && now - troughHoldStartedAt >= TROUGH_SETTLE_MS)
    troughHoldActive = LOW;
  return troughHoldActive;
}

boolean QualifyFullReturn(unsigned long now) {
  if (!TroughFullAndClear(now) || troughFullConflict) return false;
  if (!troughFullPending) {
    troughFullPending = HIGH;
    troughFullSave = BallSaveActiveAt(now);
  }
  // Keep the 500 ms optical filter. Require a second uninterrupted window
  // before spending a full-rack return. A new mask/gap cancels the candidate.
  return now - troughMaskSince > 2UL * TROUGH_SETTLE_MS && !FullRackOnHold(now);
}

boolean RecoverTroughAfterService() {
  const unsigned long now = millis();
  if (!serviceAbortActive || serviceAbortFullSince == 0 ||
      now - serviceAbortFullSince < TROUGH_SETTLE_MS || !TroughFullAndClear(now)) return false;
  BIS = TROUGH_BALL_COUNT;
  ResetPendingBallSaves();
  troughFullPending = troughFullConflict = troughHoldActive = LOW;
  fullServeRoutePending = LOW;
  trustedTroughInitialized = HIGH;
  troughSafetyFaultLatched = LOW;
  troughDelivery = TROUGH_IDLE;
  troughHasFed = LOW;
  shoot = LOW;
  ClearTroughFault();
  ResetBallDrainQualification();
  Serial.println(F("TROUGH_SAFETY,OK"));
  troughSafetyLastReportAt = now;
  return true;
}

boolean TroughTrustedPhysicalMatch() {
  return !troughSafetyFaultLatched && troughDelivery == TROUGH_IDLE &&
         trustedTroughInitialized && troughObservedConfirmed &&
         troughObservedCount == BIS && TroughSampleFresh(millis());
}

void RecoverLatchedTrough(unsigned long now) {
  if (intmon != 0 || (troughFaultCode != 2 && troughFaultCode != 4) ||
      now - troughFaultSince < TROUGH_RECHECK_DELAY_MS + TROUGH_SETTLE_MS ||
      !TroughFullAndClear(now) || FullRackOnHold(now) || troughFullConflict) return;
  // A 5 -> 0/1/2/3 contradiction and a lane arrival cannot be resolved
  // by another uncorroborated full reading. Service may explicitly resync.
  if (troughFaultCode == 4 && troughStockBefore == TROUGH_BALL_COUNT &&
      troughLaneArrivalSeen && !troughDepartureSeen) return;

  const uint8_t recoveredCode = troughFaultCode;
  fullServeRoutePending = LOW;
  HoldFullRackDecisions(now);
  // The full rack gives a trustworthy baseline, but doesn't attribute any
  // returns or prove a reserved save was delivered. Leave credits owed.
  if (recoveredCode == 4 && lastTroughFeedReason == 1) {
    // An opening serve without a lane arrival must retry the same ball.
    // A witnessed launch can settle through the usual full-rack drain gate.
    firstplay = !troughLaneArrivalSeen;
    ballDrainArmed = troughLaneArrivalSeen;
  }
  BIS = TROUGH_BALL_COUNT;
  trustedTroughInitialized = HIGH;
  troughDelivery = TROUGH_IDLE;
  troughSaveReserved = LOW;
  shoot = LOW;
  troughSafetyFaultLatched = LOW;
  ClearTroughFault();
  Serial.print(F("TROUGH_RECHECK,")); Serial.print(recoveredCode);
  Serial.print(F(",RECOVERED,FULL_RACK_RESYNC,feed=")); Serial.print(troughFeedSeq);
  Serial.print(F(",stock=")); Serial.println(BIS);
  Serial.println(F("TROUGH_SAFETY,OK"));
  troughSafetyLastReportAt = now;
}

boolean TroughFeedSourceSeen() {
  // A lane arrival with the rack still reading full cannot prove a return.
  // Require a witnessed drop before accepting a full-to-full delivery.
  return troughDepartureSeen || troughSoleDaveBall ||
         (troughStockBefore == TROUGH_BALL_COUNT && troughObservedValid &&
          troughObservedCount < TROUGH_BALL_COUNT);
}

void ReconcileTrustedTrough(uint8_t observed, unsigned long now) {
  if (troughSafetyFaultLatched) {
    RecoverLatchedTrough(now);
    return;
  }
  if (!trustedTroughInitialized) {
    if (!TroughFullAndClear(now)) return;
    BIS = observed;
    trustedTroughInitialized = HIGH;
    troughSafetyFaultLatched = LOW;
    ClearTroughFault();
    Serial.println(F("TROUGH_SAFETY,OK"));
    troughSafetyLastReportAt = now;
    return;
  }
  if (troughDelivery == TROUGH_PULSE) return;

  const boolean rechecking = troughDelivery == TROUGH_UNCERTAIN;
  if (rechecking && now - troughFaultSince < TROUGH_RECHECK_DELAY_MS + TROUGH_SETTLE_MS) return;
  if (troughDelivery == TROUGH_IN_TRANSIT || rechecking) {
    // The intermediate one-ball drop can witness departure even if the
    // settled stock has since risen. From a full rack (or a sole DAVE ball in
    // the return chute) no other ball can explain a fresh lane arrival.
    const boolean sourceSeen = TroughFeedSourceSeen();
    const boolean deliveryConfirmed = troughLaneArrivalSeen && sourceSeen &&
                                      observed + 1 >= troughStockBefore;
    // Five accounted-for balls allow resync even when the original delivery
    // cannot be attributed. Keep its reserved save owed in that case.
    const boolean resyncFullRack = rechecking && troughStockBefore < TROUGH_BALL_COUNT &&
                                   TroughFullAndClear(now);
    if (!deliveryConfirmed && !resyncFullRack) return;
    if (observed == TROUGH_BALL_COUNT && !QualifyFullReturn(now)) return;

    const uint8_t returned = deliveryConfirmed ? observed + 1 - troughStockBefore
                                              : observed - troughStockBefore;
    if (deliveryConfirmed && troughSaveReserved) {
      if (lastTroughFeedReason == 3 && pendingDaveSaves != 0) pendingDaveSaves--;
      if (lastTroughFeedReason != 3 && pendingBallSaves != 0) pendingBallSaves--;
    }
    troughSaveReserved = LOW;
    troughDelivery = TROUGH_IDLE;
    // A reconciled full rack already proved the lane and UFO are clear.
    // A failed feed never gets a shooter kick to clear this flag.
    if (observed == TROUGH_BALL_COUNT) shoot = LOW;
    ballDrainArmed = HIGH;
    BIS = observed;
    RecordTroughReturns(returned, now);
    if (rechecking) {
      Serial.print(F("TROUGH_RECHECK,")); Serial.print(TROUGH_RECHECK_CODE);
      Serial.print(F(",RECOVERED,"));
      Serial.print(deliveryConfirmed ? F("DELIVERY_CONFIRMED") : F("FULL_RACK_RESYNC"));
      Serial.print(F(",feed=")); Serial.print(troughFeedSeq);
      Serial.print(F(",stock=")); Serial.println(BIS);
      Serial.println(F("TROUGH_SAFETY,OK"));
      troughSafetyLastReportAt = now;
    }
  } else {
    if (observed < BIS) {
      LatchTroughSafetyFault(2, now);
      return;
    }
    if (observed > BIS) {
      if (observed == TROUGH_BALL_COUNT && !QualifyFullReturn(now)) return;
      const uint8_t returned = observed - BIS;
      BIS = observed;
      RecordTroughReturns(returned, now);
    }
  }
  ClearTroughFault();
}

void UpdateBallTrough() {
  const unsigned long now = millis();
  if (troughDelivery == TROUGH_PULSE && now - troughFeedStartedAt >= TROUGH_PULSE_MS) {
    WriteLoggedCoil(ballTroughCoil, LOW);
    troughDelivery = TROUGH_IN_TRANSIT;
    firstplay = LOW;
  }
  if (troughSampled && now - troughLastSampleAt < TROUGH_SAMPLE_PERIOD_MS) return;
  const boolean continuous = TroughSampleFresh(now);
  if (troughSampled && !continuous) NoteTroughSampleGap(now);
  SampleTroughSensors(now, continuous);
  ObserveTroughShooter(now, continuous);
  troughLastSampleAt = now;
  troughSampled = HIGH;
  ExpireDaveReturns(now);
  FullRackOnHold(now);

  // With a full starting rack even a replacement must leave the lane
  // before it can return. For an opening serve also wait for route
  // clearance. Its 4/5 stock may have settled before the player launched.
  if (fullServeRoutePending && troughLaneArrivalSeen) {
    if (troughObservedValid && troughObservedCount == TROUGH_BALL_COUNT) {
      if (troughObservedConfirmed && troughDelivery == TROUGH_IDLE && !troughSafetyFaultLatched) {
        troughFullConflict = HIGH;
        troughDepartureSeen = LOW;
        BeginTroughRecheck(now);
      } else if (troughDelivery != TROUGH_IDLE) {
        troughFullConflict = HIGH;
        troughDepartureSeen = LOW;
      }
    } else if (lastTroughFeedReason == 1 ? ShooterRouteClear(now) :
               (!shooterLaneClosed && !shooterRawClosed)) {
      fullServeRoutePending = LOW;
    }
  }

  if ((troughDelivery == TROUGH_IN_TRANSIT || troughDelivery == TROUGH_UNCERTAIN) &&
      troughObservedValid &&
      troughObservedCount + 1 == troughStockBefore &&
      now - troughMaskSince >= TROUGH_DEPARTURE_WITNESS_MS) {
    // Corroboration for the lane edge only. The shared 500 ms window
    // still governs stock, return credit, a new pulse and ball end.
    troughDepartureSeen = HIGH;
    troughFullConflict = LOW;
  }
  // A late contradiction takes priority even during the delayed code-6 retry.
  if (!troughSafetyFaultLatched && troughObservedConfirmed &&
      (troughDelivery == TROUGH_IN_TRANSIT || troughDelivery == TROUGH_UNCERTAIN) &&
      troughObservedCount + 1 < troughStockBefore) {
    troughDelivery = TROUGH_UNCERTAIN;
    LatchTroughSafetyFault(4, now);
  }
  if (troughDelivery == TROUGH_IN_TRANSIT && troughLaneArrivalSeen &&
      troughLaneArrivalAt - troughFeedStartedAt > TROUGH_ARRIVAL_TIMEOUT_MS)
    BeginTroughRecheck(now);
  if (troughObservedConfirmed) ReconcileTrustedTrough(troughObservedCount, now);
  if (troughDelivery == TROUGH_IN_TRANSIT) {
    // When both witnesses are available the optical window can finish
    // independently. Until reconciliation the route and the request stay locked.
    const boolean sourceSeen = TroughFeedSourceSeen();
    const unsigned long limit = TROUGH_ARRIVAL_TIMEOUT_MS + (troughLaneArrivalSeen
        ? TROUGH_SETTLE_MS : SHOOTER_SWITCH_DEBOUNCE_MS + TROUGH_MAX_SAMPLE_GAP_MS);
    if ((!troughLaneArrivalSeen || !sourceSeen) && now - troughFeedStartedAt > limit) {
      BeginTroughRecheck(now);
    }
  }
  if (troughDelivery != TROUGH_UNCERTAIN && troughKnownMask == 0x1FU && !troughObservedValid &&
      now - troughMaskSince >= TROUGH_SETTLE_MS) SetTroughFault(1, now);

  if (TroughTrustedPhysicalMatch() && TroughFullAndClear(now) &&
      !BallDrainTemporarilyBlocked()) {
    if (!fullTroughTiming) fullTroughSince = now;
    fullTroughTiming = HIGH;
  } else {
    fullTroughTiming = LOW;
  }
}

uint16_t TroughSensorStateFlags() {
  // A GUI CSV-bontasahoz rogzitett bitkiosztas:
  // 0=stock unavailable, 1=shoot, 2=kick, 3=shooter switch, 4=UFO busy,
  // 5=ballsave, 6=multiball, 7=drain armed.
  // 8=latched accounting fault, 9=delivery outstanding.
  uint16_t flags = 0;
  if (!troughObservedConfirmed || troughDelivery != TROUGH_IDLE || troughFullPending ||
      troughSafetyFaultLatched || troughHoldActive) flags |= (1U << 0);
  if (shoot != 0) flags |= (1U << 1);
  if (kick != 0) flags |= (1U << 2);
  if (shooterLaneClosed) flags |= (1U << 3);
  if (TroughUfoBusy()) flags |= (1U << 4);
  if (ballsaversw == HIGH) flags |= (1U << 5);
  if (multiball != 0) flags |= (1U << 6);
  if (ballDrainArmed == HIGH) flags |= (1U << 7);
  if (troughSafetyFaultLatched == HIGH) flags |= (1U << 8);
  if (troughDelivery != TROUGH_IDLE) flags |= (1U << 9);
  return flags;
}

void StartSensorTelemetry() {
  ResetTroughEdgeLog();
  sensorLogEnabled = HIGH;
  sensorLogLastAt = 0;
  troughFaultReported = LOW;
  // a0..a5 a 7 mintas median ADC-ertek (nem kuszobolt 0/1 allapot).
  Serial.println(F("SENSOR_LOG,STARTED,ms,a0,a1,a2,a3,a4,a5,stableMask,trustedBIS,rawBIS,stateFlags,bip,intmon,firstplay,sidelaneSave,arrivalArmed,faultCode,observedCount,feedSeq,lastFeedReason"));
}

void StopSensorTelemetry() {
  sensorLogEnabled = LOW;
  Serial.println(F("SENSOR_LOG,STOPPED"));
}

void SensorTelemetryPoll() {
  if (sensorLogEnabled == LOW) return;
  const unsigned long now = millis();
  if (sensorLogLastAt != 0 && now - sensorLogLastAt < SENSOR_LOG_INTERVAL_MS) return;
  sensorLogLastAt = now;

  // The main-loop scan owns A0–A5. Report its timestamp and cached values.

  Serial.print(F("SENSOR_DATA,"));
  Serial.print(troughLastSampleAt);
  for (uint8_t i = 0; i < 6; i++) {
    Serial.print(',');
    Serial.print(sensorLogRaw[i]);
  }
  Serial.print(',');
  Serial.print(troughStableMask);
  Serial.print(',');
  Serial.print(BIS);
  Serial.print(',');
  Serial.print(sensorLogRawBIS);
  Serial.print(',');
  Serial.print(TroughSensorStateFlags());
  Serial.print(',');
  Serial.print(BIP);
  Serial.print(',');
  Serial.print(intmon);
  Serial.print(',');
  Serial.print(firstplay ? 1 : 0);
  Serial.print(',');
  Serial.print(pendingDaveSaves != 0 ? 1 : 0);
  Serial.print(',');
  Serial.print(ballDrainArmed ? 1 : 0);
  Serial.print(',');
  Serial.print(troughFaultCode);
  Serial.print(',');
  Serial.print(troughObservedCount);
  Serial.print(',');
  Serial.print(troughFeedSeq);
  Serial.print(',');
  Serial.println(lastTroughFeedReason);

  if (troughFaultCode != 0 && troughFaultReported == LOW &&
      now - troughFaultSince >= TROUGH_FAULT_REPORT_MS) {
    Serial.print(F("SENSOR_FAULT,"));
    Serial.print(now);
    Serial.print(',');
    Serial.print(troughFaultCode);
    Serial.print(',');
    Serial.print(troughStableMask);
    Serial.print(',');
    Serial.print(BIS);
    Serial.print(',');
    Serial.println(troughObservedCount);
    troughFaultReported = HIGH;
  }
}

boolean BallSaveActiveAt(unsigned long now) {
  return ballsaversw == HIGH && ballsavetimer != 0 && BIP > 0 &&
         ballTilted == LOW && now - ballsavetimer < ballsavetime;
}

boolean BallSaveActive() {
  return BallSaveActiveAt(millis());
}

void ResetPendingBallSaves() {
  troughFullSave = LOW;
  pendingBallSaves = 0;
  pendingDaveSaves = 0;
  expectedSidelaneReturns = 0;
  daveReturnHead = 0;
  troughSaveReserved = LOW;
}

void ConsumeDaveReturn() {
  daveReturnHead = (daveReturnHead + 1) % TROUGH_BALL_COUNT;
  expectedSidelaneReturns--;
}

void ExpireDaveReturns(unsigned long now) {
  while (expectedSidelaneReturns != 0 &&
         now - daveReturnStartedAt[daveReturnHead] >= DAVE_RETURN_TIMEOUT_MS) {
    ConsumeDaveReturn();
    Serial.println(F("TROUGH_DAVE,RETURN_TIMEOUT"));
  }
}

uint8_t BallSaveDeficit() {
  const int missing = BIS + BIP + expectedSidelaneReturns - TROUGH_BALL_COUNT;
  if (missing <= 0) return 0;
  return missing > TROUGH_BALL_COUNT ? TROUGH_BALL_COUNT : missing;
}

void QueueDaveSave(unsigned long now) {
  if (!BallSaveActiveAt(now) || expectedSidelaneReturns >= TROUGH_BALL_COUNT) return;
  // BIS still includes an unconfirmed serve. Only subtract the lane when
  // it is already accounted for. A ball in the VUK cannot hit an outlane.
  const int available = TROUGH_BALL_COUNT - BIS -
      (troughDelivery == TROUGH_IDLE && shooterLaneClosed ? 1 : 0) -
      (sensorLogRaw[5] < analogThreshold[5] ? 1 : 0);
  if (!trustedTroughInitialized || expectedSidelaneReturns >= available) return;
  const uint8_t tail = (daveReturnHead + expectedSidelaneReturns) % TROUGH_BALL_COUNT;
  daveReturnStartedAt[tail] = now;
  expectedSidelaneReturns++;
  if (pendingDaveSaves + pendingBallSaves < BallSaveDeficit()) pendingDaveSaves++;
}

void RecordTroughReturns(uint8_t returned, unsigned long now) {
  const boolean eligible = troughFullPending ? troughFullSave : BallSaveActiveAt(now);
  troughFullPending = LOW;
  // DAVE already earned its replacement as the ball left the playfield.
  while (returned != 0 && expectedSidelaneReturns != 0) {
    returned--;
    ConsumeDaveReturn();
  }
  if (!eligible || ballTilted || BIP <= 0) return;
  const uint8_t deficit = BallSaveDeficit();
  while (returned != 0 && pendingDaveSaves + pendingBallSaves < deficit) {
    pendingBallSaves++;
    returned--;
  }
}

boolean BallSavesPending() {
  return pendingBallSaves != 0 || pendingDaveSaves != 0;
}

boolean BeginTroughFeedFor(uint8_t reason) {
  const unsigned long now = millis();
  if (BIS == TROUGH_BALL_COUNT && FullRackOnHold(now)) return false;
  // With another ball out, an early lane edge may be a rollback. Allow
  // the entire arrival window plus route clearance before another feed.
  const unsigned long spacing = TROUGH_ARRIVAL_TIMEOUT_MS +
      (troughStockBefore < TROUGH_BALL_COUNT ? SHOOTER_CLEAR_MS : 0UL);
  if (intmon != 0 || ballTilted || summaryWaitActive || MunchiesOwnsGameLoop() ||
      BIS <= 0 ||
      !TroughTrustedPhysicalMatch() || !ShooterRouteClear(now) ||
      (troughHasFed && now - troughFeedStartedAt < spacing)) return false;

  troughFeedSeq++;
  if (troughFeedSeq == 0) troughFeedSeq = 1;
  lastTroughFeedReason = reason;
  fullServeRoutePending = BIS == TROUGH_BALL_COUNT;
  troughStockBefore = BIS;
  troughSoleDaveBall = reason == 3 && BIS == TROUGH_BALL_COUNT - 1 &&
                       expectedSidelaneReturns == 1;
  troughSaveReserved = (reason == 3) || (reason != 1 && pendingBallSaves != 0);
  troughDepartureSeen = LOW;
  troughLaneArrivalSeen = LOW;
  troughFullConflict = LOW;
  troughObservedConfirmed = LOW;
  troughMaskSince = now;
  fullTroughTiming = LOW;
  troughHasFed = HIGH;
  troughFeedStartedAt = now;
  troughDelivery = TROUGH_PULSE;
  shoottimer2 = now;
  shoot = HIGH;
  WriteLoggedCoil(ballTroughCoil, HIGH);
  return true;
}

boolean BallDrainTemporarilyBlocked() {
  const unsigned long now = millis();
  return troughSafetyFaultLatched || troughDelivery != TROUGH_IDLE || troughFullPending ||
         (BIS == TROUGH_BALL_COUNT && FullRackOnHold(now)) ||
         (troughHasFed && now - troughFeedStartedAt < TROUGH_ARRIVAL_TIMEOUT_MS) ||
         !ShooterRouteClear(now) || TroughUfoBusy() || MunchiesOwnsGameLoop();
}

boolean BallTroughCollected() {
  return TroughTrustedPhysicalMatch() && BIS == TROUGH_BALL_COUNT &&
         fullTroughTiming && millis() - fullTroughSince >= BALL_DRAIN_CONFIRM_MS &&
         !BallDrainTemporarilyBlocked();
}

void NoteTroughSampleGap(unsigned long now) {
  // A missed scan invalidates temporal evidence. Report persistent loss
  // separately from an impossible rack mask or an unexplained departure.
  if (troughFaultCode == 0) SetTroughFault(5, now);
}

void Ballhandler() {
   boolean ballSaveFeedStarted = LOW;
   Ballsave();
   if (summaryWaitActive == HIGH &&
       millis() - summaryWaitStartedAt >= SUMMARY_WAIT_TIMEOUT_MS) {
     summaryWaitActive = LOW;
     summaryWaitStartedAt = 0;
     Serial.print(F("SUMMARY_TIMEOUT,"));
     Serial.println(summarySession);
   }

    /////////////////
    //// Firstball
    ////////////////

    if (firstplay && BIS == TROUGH_BALL_COUNT && BIP > 0 && BeginTroughFeedFor(1)) {
      if (nextBallIsExtra == HIGH) {
        nextBallIsExtra = LOW;
        // Az Extra Ball fix, felismerheto inditohangja csak a tenyleges
        // kiadaskor induljon, ne a summary kepernyo alatt.
        wTrig.trackPlaySolo(TRK_VO_CHONG_EXTRA_BALL_A);
      }
      // Az elso normal golyo a klasszikus "yeah man" hangot kapja; a
      // masodik es harmadik a kulon ball-launch A/B/C csomagbol valaszt.
      else if (ball == 1) {
        wTrig.trackPlayPoly(TRK_CHEECHYEAH);
      }
      else {
        PlaySpeechRange(TRK_VO_CHEECH_BALL_LAUNCH_A);
      }
    }


    /////////////////
    //// Ballsave
    ////////////////

    if (!firstplay && !ballTilted && BIP > 0 && TroughTrustedPhysicalMatch()) {
      const uint8_t deficit = BallSaveDeficit();
      if (pendingDaveSaves > deficit) pendingDaveSaves = deficit;
      if (pendingBallSaves > deficit - pendingDaveSaves) pendingBallSaves = deficit - pendingDaveSaves;
      const boolean refillNeeded = BallSavesPending() ||
          (BallSaveActive() && BIS + BIP > TROUGH_BALL_COUNT);
      if (!refillNeeded) maxBallSw = LOW;
      if (refillNeeded && BIS > 0) {
        boolean delayReady = HIGH;
        if (BIP == 5 && BIS == 1) {
          if (maxBallSw == LOW) {
            maxBallSw = HIGH;
            maxBallSwTimer = millis();
          }
          delayReady = millis() - maxBallSwTimer >= 1000UL;
        }
        const uint8_t reason = pendingDaveSaves != 0 ? 3 : ((BIP == 5) ? 4 : 2);
        if (delayReady && BeginTroughFeedFor(reason)) {
          maxBallSw = LOW;
          ballSaveFeedStarted = HIGH;
          TriggerHurryHit(HURRY_ZONE_BALLSAVE);
          if (firstplay == LOW) startmus = LOW;
        }
      }
      if (ballSaveFeedStarted == HIGH && firstplay == LOW && multiball == 0) {
        PlaySpeechRange(TRK_VO_CHEECH_BALL_SAVE_A);
      }
    }

    ///////////////
    //// Nextball
    //////////////

    if (!MayhemOwnsGameLifecycle() && !ballsaversw && !BallSavesPending() &&
        !firstplay && BallTroughCollected() && ballDrainArmed) {
        ResetBallDrainQualification();
        ResetPendingBallSaves();
        DisableFlippers();
        wTrig.stopAllTracks();
        hurryUp = LOW;
        StopHurryUpLights();
        StopHurryUpBakedOverlay();
        maxBallSw = LOW;
              BIP = 1;

        if (numofplayers == player && ball == 3 && extraball == 0) {
          Serial.println("End");
          delay(20);
          wTrig.trackPlayPoly(TRK_MISSU);
        }
        else {
          summaryWaitActive = HIGH;
          summaryWaitStartedAt = millis();
          summarySession++;
          if (summarySession == 0) summarySession = 1;
          Serial.print(F("Next,"));
          Serial.println(summarySession);
          delay(20);
          Serial.flush();
          wTrig.trackPlaySolo(TRK_LARDASS);
        }
        shoottimer2 = millis();

        firstplay = HIGH;
        AutoKick = LOW;
        initlight = HIGH;
        Initlights();
        Inittable = HIGH;
        inittable();

        // Commercial tilt: az aktualis golyo felhalmozott bonusza elvész.
        // Az inittable() szandekosan mar e blokk elott lefut, ezert a
        // ballTilted flaget csak ITT, a bonus dontese utan szabad torolni.
        // A jatekos utolso golyoja utan a betarazott (az UFO altal el nem
        // vett) joint a bonuszban fizet. Csak az egy-jointos allapot juthat
        // ide: kettot es harmat mar az UFO elvesz. A bonuszba tesszuk, hogy
        // a bonusz-szorzo is vonatkozzon ra.
        const uint8_t progressOwner = ProgressOwner();
        const boolean settleHeldJoint =
          (ball == 3 && extraball == 0 &&
           (runningGameMode != GAME_COOP || player == numofplayers));
        if (settleHeldJoint && jointStack[progressOwner] > 0) {
          uint8_t heldIndex = jointStack[progressOwner] - 1;
          if (heldIndex > 2) heldIndex = 2;
          Score(Scoring::JOINT_POINTS[heldIndex], Scoring::JOINT_BONUS[heldIndex]);
          wTrig.trackPlayPoly(TRK_BIGJOINT);
          uint8_t heldBeers = jointStack[progressOwner];
          jointStack[progressOwner] = 0;
          beerCredits[progressOwner] = (beerCredits[progressOwner] > heldBeers)
                                  ? (uint8_t)(beerCredits[progressOwner] - heldBeers) : 0;
          SendPartyState();
        }

        if (ballTilted == LOW) {
          if (bonusx == 1) {
            bonus = bonus * 2;
          }
          if (bonusx == 2) {
            bonus = bonus * 4;
          }
          if (bonusx == 3) {
            bonus = bonus * 6;
          }
          if (bonusx == 4) {
            bonus = bonus * 8;
          }
          const uint8_t scoreOwner = ScoreOwner();
          score[scoreOwner] = score[scoreOwner] + bonus;
          if (bonus > 0) {
            PlayBakedEffectOnce(35); // Ball End Bonus Count
          }
        }
        bonusx = 0;
        bonus = 0;
        if (ballTilted == HIGH) StopFullBakedEffect();
        ballTilted = LOW;
        SendData();
        if (extraball == 0)
        {
          player = player + 1;
          startmus = HIGH;
          firstplay = HIGH;
          if (player > numofplayers) {
            player = 1;
            ball = ball + 1;
            if (ball == 4) {
              initlight = HIGH;
              Initlights();
              intmon = 2;
            }
            else {
              // Ugyanazon a normal inditasi agon menjen at az uj kor elso
              // jatekosa is. A kozvetlen shoot=1 atlepte a BALL_LAUNCH
              // bemondast (egyjatekos modban emiatt a 2./3. golyo is nema volt).
              shoot = 0;
            }
          }
        }
        else {
          extraball = extraball - 1;
          // A tenyleges kiadast es az Extra Ball hangjat is a GUI
          // SUMMARY_DONE valasza utan a kozos firstplay ag vegzi.
          nextBallIsExtra = HIGH;
          startmus = HIGH;
          firstplay = HIGH;
        }
        if (intmon == 0) {
          weedmetersend(); // a player mar a valid 1..4 tartomanyba visszafordult
          RestorePartyShotsForPlayer();
          SendPartyState();
        }
    }


  const unsigned long shooterNow = millis();

  // A visszagurulo golyo uj zarasa inditja az 1 mp-es varakozast. Ha a
  // kontaktus felenged, a varakozas torlodik; ures savra nem rugunk ra.
  if (shooterLaneClosed) {
    if (shooterLaneWasClosed == LOW) {
      shooterLaneWasClosed = HIGH;
      shooterLaneClosedAt = shooterNow;
    }
  }
  else {
    shooterLaneWasClosed = LOW;
    shooterLaneClosedAt = 0;
  }

  if (shooterLaneClosed && shooterRawClosed && SimDigitalRead(shooterLaneSwitch) == LOW &&
      kick == 0 && troughDelivery != TROUGH_PULSE) {
    if (AutoKick == LOW && SimDigitalRead(ballShooterButton) == LOW &&
        shooterNow - shoottimer2 > 500UL) {
      kick = 1;
      kicktimer = shooterNow;
      AutoKick = HIGH;
      // Ha a golyo a gyenge rugas utan rajta marad a kapcsolon, innen
      // szamitva kapjon egy teljes masodpercet az ujrarugasig.
      shooterLaneClosedAt = shooterNow;
      if (ballTilted == LOW) StartNormalBallSave();
    }
    else if (AutoKick == HIGH &&
             shooterNow - shooterLaneClosedAt >= SHOOTER_LANE_REKICK_MS &&
             shooterNow - kicktimer >= SHOOTER_LANE_REKICK_MS) {
      kick = 1;
      kicktimer = shooterNow;
      shooterLaneClosedAt = shooterNow;
    }
  }



  if (kick == 1) {
    WriteLoggedCoil(shooterlaneCoil, HIGH);
    if (millis() - kicktimer >= 50UL) {
      WriteLoggedCoil(shooterlaneCoil, LOW);

      // A tema es a Shooter (ID3) csak az aktualis golyo ELSO kilovesenek
      // visszajelzese. A flaget itt elfogyasztjuk, igy egy visszagurulas
      // automatikus ujrarugasa es a ball-save visszaadasa teljesen csendes.
      if (startmus == HIGH) {
        wTrig.trackPlayPoly(TRK_THEME);
        startmus = LOW;
        PlayBakedEffectOnce(3);
      }
      kick = 0;
      shoot = 0;
    }
  }

}

/////////////////////////////////////////////////
//// Ballsaver
/////////////////////////////////////////////////

void Ballsave() {
  // kanonikus, rollover-biztos forma: eltelt-e mar a ballsave-ido?
  // A '!= 0' ort azert kell, hogy a be-nem-allitott (0) timer inaktivnak
  // szamitson - pont ugy, ahogy a regi '+30000'-es forma is tette.
  if (BallSaveActive()) {
    Blinktimer();
    if (ledState == LOW) {
      leds[LED_BALLSAVE] = CRGB::Black; // x4
    }
    if (ledState == HIGH) {
      leds[LED_BALLSAVE] = CRGB::Red; // x4
    }
  }
  else {
    ballsaversw = LOW;
    // Accepted saves are scoped to this ball; only completion/abort clears them.
  }
  if (ballsaversw == LOW) {
    leds[LED_BALLSAVE] = CRGB::Black; // x4
  }
}

/////////////////////////////////////////////////
//// Multiball
/////////////////////////////////////////////////
void Multiball() {
  // BIS >= 4: ha ket golyo egy mintaveteli ablakban (1s) folyik le, a BIS 3-rol
  // egybol 5-re ugrik es a == 4 sosem teljesulne -> a multiball beragadna!
  if (multiball != 0 && ballsaversw == LOW && !BallSavesPending() && BIS >= 4 &&
      TroughTrustedPhysicalMatch() && !BallDrainTemporarilyBlocked()) {
    if (multiball == 1) {
      wTrig.trackPause(TRK_MUS_STRAWBERRY2);
      wTrig.trackLoop(TRK_MUS_STRAWBERRY2, 0);
      wTrig.trackResume(TRK_THEME);
    }
    if (multiball == 2) {
      wTrig.trackPause(TRK_MUS_ROCKFIGHT);
      wTrig.trackLoop(TRK_MUS_ROCKFIGHT, 0);
      wTrig.trackResume(TRK_THEME);
    }
    if (multiball == 3) {
      wTrig.trackPause(TRK_MUS_THAI_STICK);
      wTrig.trackLoop(TRK_MUS_THAI_STICK, 0);
      wTrig.trackResume(TRK_THEME);
    }
    if (multiball == 4) {
      wTrig.trackPause(TRK_MUS_LABRADOR);
      wTrig.trackLoop(TRK_MUS_LABRADOR, 0);
      wTrig.trackResume(TRK_THEME);
    }
    if (multiball == 5) {
      wTrig.trackPause(TRK_MUS_SPACECOKE);
      wTrig.trackLoop(TRK_MUS_SPACECOKE, 0);
      wTrig.trackResume(TRK_THEME);
    }
    PlayBakedEffectOnce(28); // Multiball End: informalo, nem unneplo
    multiball = 0;
    RestorePartyShotsForPlayer();
    SendPartyState();
    multiloopsw = 0;
    highLoopArmT = 0;
    BIP = 1;
    BrdgLowActive = LOW;
    BrdgHighActive = LOW;
  }
}



/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Ballhadler rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////


/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Timers
/////////////////////////////////////////////////
/////////////////////////////////////////////////
void Blinktimer() {
  unsigned long currentMillis = millis();
  unsigned long blinkycurrentMillis = millis();
  unsigned long cigarcurrentMillis = millis();
  unsigned long effectcurrentMillis = millis();
  unsigned long hurryUpcurrentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    // save the last time you blinked the LED
    previousMillis = currentMillis;

    // if the LED is off turn it on and vice-versa:
    if (ledState == LOW) {
      ledState = HIGH;
    } else {
      ledState = LOW;
    }
  }
  if (blinkycurrentMillis - blinkypreviousMillis >= 500) {
    // save the last time you blinked the LED
    blinkypreviousMillis = blinkycurrentMillis;

    // if the LED is off turn it on and vice-versa:
    if (blinky == LOW) {
      blinky = HIGH;
    } else {
      blinky = LOW;
    }
  }
  if (cigarcurrentMillis - cigarpreviousMillis >= 50) {
    // save the last time you blinked the LED
    cigarpreviousMillis = cigarcurrentMillis;

    // if the LED is off turn it on and vice-versa:
    if (cigarState == LOW) {
      cigarState = HIGH;
    } else {
      cigarState = LOW;
    }
  }
  if (effectcurrentMillis - effectpreviousMillis >= 30) {
    // save the last time you blinked the LED
    effectpreviousMillis = effectcurrentMillis;

    // if the LED is off turn it on and vice-versa:
    if (effectState == LOW) {
      effectState = HIGH;
    } else {
      effectState = LOW;
    }
  }
  if (hurryUpcurrentMillis - hurryUppreviousMillis >= 1500) {
    // save the last time you blinked the LED
    hurryUppreviousMillis = hurryUpcurrentMillis;

    // if the LED is off turn it on and vice-versa:
    if (hurryUpState == LOW) {
      hurryUpState = HIGH;
    } else {
      hurryUpState = LOW;
    }
  }
}
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Times rutins
/////////////////////////////////////////////////
/////////////////////////////////////////////////

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Light handling
/////////////////////////////////////////////////
/////////////////////////////////////////////////

void FillLEDsFromPaletteColors(uint8_t colorIndex, int startLed) {
    uint8_t brightness = 255;

    for (int i = startLed; i < NUM_LEDS; i++) {
        leds[i] = ColorFromPalette(currentPalette, colorIndex, brightness, currentBlending);
        colorIndex += 3;
    }
}

void ChangePalettePeriodically() {
    uint8_t secondHand = (millis() / 1000) % 60;
    static uint8_t lastSecond = 99;

    if (lastSecond != secondHand) {
        lastSecond = secondHand;
        if (secondHand == 0) {
            currentPalette = RainbowColors_p;
            currentBlending = LINEARBLEND;
        }
        if (secondHand == 10) {
            currentPalette = RainbowStripeColors_p;
            currentBlending = NOBLEND;
        }
        if (secondHand == 15) {
            currentPalette = RainbowStripeColors_p;
            currentBlending = LINEARBLEND;
        }
        if (secondHand == 20) {
            SetupPurpleAndGreenPalette();
            currentBlending = LINEARBLEND;
        }
        if (secondHand == 25) {
            SetupTotallyRandomPalette();
            currentBlending = LINEARBLEND;
        }
        if (secondHand == 30) {
            SetupBlackAndWhiteStripedPalette();
            currentBlending = NOBLEND;
        }
        if (secondHand == 35) {
            SetupBlackAndWhiteStripedPalette();
            currentBlending = LINEARBLEND;
        }
        if (secondHand == 40) {
            currentPalette = CloudColors_p;
            currentBlending = LINEARBLEND;
        }
        if (secondHand == 45) {
            currentPalette = PartyColors_p;
            currentBlending = LINEARBLEND;
        }
        if (secondHand == 50) {
            currentPalette = myRedWhiteBluePalette_p;
            currentBlending = NOBLEND;
        }
        if (secondHand == 55) {
            currentPalette = myRedWhiteBluePalette_p;
            currentBlending = LINEARBLEND;
        }
    }
}

// This function fills the palette with totally random colors.
void SetupTotallyRandomPalette() {
    for (int i = 0; i < 16; i++) {
        currentPalette[i] = CHSV(random8(), 255, random8());
    }
}

// This function sets up a palette of black and white stripes,
// using code.  Since the palette is effectively an array of
// sixteen CRGB colors, the various fill_* functions can be used
// to set them up.

void SetupBlackAndGreenStripedPalette() {
    // 'black out' all 16 palette entries...
    fill_solid(currentPalette, 16, CRGB::Black);
    // and set every fourth one to white.
    currentPalette[0] = CRGB::Red;
    currentPalette[4] = CRGB::Red;
    currentPalette[8] = CRGB::Red;
    currentPalette[12] = CRGB::Red;

}

void SetupBlackAndWhiteStripedPalette() {
    // 'black out' all 16 palette entries...
    fill_solid(currentPalette, 16, CRGB::Black);
    // and set every fourth one to white.
    currentPalette[0] = CRGB(255, 255, 255);
    currentPalette[4] = CRGB::White;
    currentPalette[8] = CRGB::White;
    currentPalette[12] = CRGB::White;

}

// This function sets up a palette of purple and green stripes.
void SetupPurpleAndGreenPalette() {
    CRGB purple = CHSV(HUE_PURPLE, 255, 255);
    CRGB green = CHSV(HUE_GREEN, 255, 255);
    CRGB black = CRGB::Black;

    currentPalette = CRGBPalette16(
        green, green, black, black,
        purple, purple, black, black,
        green, green, black, black,
        purple, purple, black, black);
}


// This example shows how to set up a static color palette
// which is stored in PROGMEM (flash), which is almost always more
// plentiful than RAM.  A static PROGMEM palette like this
// takes up 64 bytes of flash.
const TProgmemPalette16 myRedWhiteBluePalette_p PROGMEM =
{
  CRGB::Red,
  CRGB::Gray, // 'white' is too bright compared to red and blue
  CRGB::Blue,
  CRGB::Black,

  CRGB::Red,
  CRGB::Gray,
  CRGB::Blue,
  CRGB::Black,

  CRGB::Red,
  CRGB::Red,
  CRGB::Gray,
  CRGB::Gray,
  CRGB::Blue,
  CRGB::Blue,
  CRGB::Black,
  CRGB::Black
};
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Light handling Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// intm mode and player select
/////////////////////////////////////////////////
/////////////////////////////////////////////////

boolean ServiceButtonPressed(int pin, boolean* held) {
  if (SimDigitalRead(pin) == LOW) {
    if (*held == LOW) {
      *held = HIGH;
      return HIGH;
    }
  }
  else {
    *held = LOW;
  }
  return LOW;
}

void ResetServiceCombo() {
  serviceComboStep = 0;
  serviceComboLastPress = 0;
}

// A tenyleges negygombos kod. Az attract es a jatek kozbeni, elotte elesitett
// belepes ugyanazt hasznalja.
boolean PollServiceCode() {
  const unsigned long now = millis();
  if (serviceComboStep != 0 &&
      now - serviceComboLastPress > SERVICE_COMBO_STEP_TIMEOUT_MS) {
    ResetServiceCombo();
  }

  // 1=Bal, 2=Shoot, 3=Jobb, 4=Start. Egy hibas gomb ujrakezdi a sort,
  // de a Bal rogton lehet az uj elso lepes.
  uint8_t press = 0;
  if (ServiceButtonPressed(leftFlipperButton, &serviceLeftHeld)) press = 1;
  else if (ServiceButtonPressed(ballShooterButton, &serviceShootHeld)) press = 2;
  else if (ServiceButtonPressed(rightflipperButton, &serviceRightHeld)) press = 3;
  else if (ServiceButtonPressed(startButton, &serviceStartHeld)) press = 4;
  if (press == 0) return LOW;

  static const uint8_t sequence[4] = { 1, 2, 3, 4 };
  if (press == sequence[serviceComboStep]) {
    serviceComboStep++;
    serviceComboLastPress = now;
    if (serviceComboStep == 4) {
      ResetServiceCombo();
      return HIGH;
    }
  }
  else {
    serviceComboStep = (press == 1) ? 1 : 0;
    serviceComboLastPress = serviceComboStep ? now : 0;
  }
  return LOW;
}

void DisableGameplayCoilsForService() {
  StopBallSearch(F("PLAY_ENDED"), true);
  DisableFlippers();
  WriteLoggedCoil(leftSlingshotCoil, LOW);
  WriteLoggedCoil(rightSlingshotCoil, LOW);
  WriteLoggedCoil(pop1Coil, LOW);
  WriteLoggedCoil(pop2Coil, LOW);
  WriteLoggedCoil(pop3Coil, LOW);
  WriteLoggedCoil(ballTroughCoil, LOW);
  WriteLoggedCoil(shooterlaneCoil, LOW);
}

// A jatek kozbeni szervizbelepes GAME OVER, nem szunet. Minden olyan
// allapotot torlunk, amely egy uj jatekba jutalmat, modot vagy kigyujtott
// progresszt vihetne at. A szerviz/drain sajat valtozoit ez nem erinti.
void ResetAbortedGameplayState() {
  ResetMayhemForService();
  ResetPendingBallSaves();
  extraball = 0;
  summaryWaitActive = LOW;
  summaryWaitStartedAt = 0;
  nextBallIsExtra = LOW;
  extraBallLit = LOW;
  coopTeamExtraBallAwarded = LOW;
  ballsaversw = LOW;
  ballsavetimer = 0;
  hurryUp = LOW;
  hurryUpTimer = 0;
  StopHurryUpLights();
  StopHurryUpBakedOverlay();
  multiball = 0;
  BIP = 1;
  multiloopsw = LOW;
  highLoopArmT = 0;
  lottery = 0;
  ufoMinus = 0;
  ufoAwardTier = UFO_PARTY_NONE;
  ufoWheelWaiting = LOW;
  ufoWheelResultVoicePlayed = LOW;
  spaceCokeAudioPending = LOW;
  StopUfoCoilPulse();
  ufoEjectGuard.reset();
  vukRecovery = VUK_RECOVERY_IDLE;
  ufoDetectStartedAt = 0;
  ufosw = LOW;
  ufoshoot = 0;
  spinnersw = 0;
  BrdgLowActive = LOW;
  BrdgHighActive = LOW;
  BrdgLowSw = LOW;
  BrdgHighSw = LOW;
  comboTimerH = 0;
  comboTimerL = 0;
  comboCounter = 0;

  cncswitch1 = cncswitch2 = cncswitch3 = 0;
  weedswitch1 = weedswitch2 = weedswitch3 = weedswitch4 = 0;
  fishTankLightState1 = fishTankLightState2 = 0;
  cncoff = LOW;
  weedoff = LOW;
  fishoff = LOW;
  chongLightActiveSw = LOW;
  cheechLightActiveSw = LOW;
  CollectSw = LOW;
  daveoff = LOW;
  davearr[1] = davearr[2] = davearr[3] = davearr[4] = 0;
  gatearr[1] = gatearr[2] = gatearr[3] = 0;
  giftsw = 0;

  for (uint8_t p = 0; p <= 4; p++) {
    score[p] = 0;
    weedm[p] = 0;
    weedmeter[p] = 180;
    beerCredits[p] = 0;
    jointStack[p] = 0;
    weedQualified[p] = LOW;
    cncCollectionLit[p] = LOW;
    cheechCollectives[p] = 0;
    chongCollectives[p] = 0;
  }
  bonus = 0;
  bonusx = 0;
  bonusx1sw = bonusx2sw = bonusx3sw = bonusx4sw = LOW;
  ballTilted = LOW;
  Inittable = LOW;
  shoot = LOW;
  maxBallSw = LOW;
  ResetBallDrainQualification();
  kick = LOW;
  AutoKick = LOW;
  firstplay = HIGH;
  ball = 1;
  player = 1;
  numofplayers = 1;
  runningGameMode = GAME_STANDARD;
  ResetLightEffectsForAttract();
}

void BeginServiceAbort() {
  serviceGameArmed = LOW;
  serviceGameStartCount = 0;
  serviceAbortActive = HIGH;
  serviceAbortUfoTried = LOW;
  serviceAbortShooterPulse = LOW;
  serviceAbortShooterTried = LOW;
  serviceAbortShooterAt = 0;
  serviceAbortFullSince = 0;

  // Minden jatekmod azonnal megszakad; a GUI a SERVICE_MENU_ENTER-re mar
  // ebben a frame-ben menu-re valt, nem var a drainre.
  AbortMunchiesForService();
  ResetAbortedGameplayState();
  // Keep the delivery open while service collects the ball already issued.
  if (troughDelivery == TROUGH_PULSE) troughDelivery = TROUGH_IN_TRANSIT;
  wTrig.stopAllTracks();
  DisableGameplayCoilsForService();
  intmon = 4;
  Serial.println(F("SERVICE_MENU_ENTER"));
}

void ServiceAbortUpdate() {
  if (!serviceAbortActive) return;
  const unsigned long now = millis();

  // Keep collecting even if a ball reaches the VUK or lane after menu entry.
  UpdateUfoCoilPulse();
  if (ufoCoilPulseActive) return;
  if (!serviceAbortShooterPulse && TroughSampleFresh(now) &&
      sensorLogRaw[5] < analogThreshold[5] &&
      (!serviceAbortUfoTried || now - ufoCoilPulseStartedAt >= UFO_EJECT_REARM_MS)) {
    serviceAbortUfoTried = HIGH;
    StartUfoCoilPulse();
    return;
  }
  if (!serviceAbortShooterPulse && shooterLaneClosed && shooterRawClosed &&
      SimDigitalRead(shooterLaneSwitch) == LOW &&
      (!serviceAbortShooterTried || now - serviceAbortShooterAt >= SHOOTER_LANE_REKICK_MS)) {
    serviceAbortShooterPulse = HIGH;
    serviceAbortShooterTried = HIGH;
    serviceAbortShooterAt = now;
    WriteLoggedCoil(shooterlaneCoil, HIGH);
    return;
  }
  if (serviceAbortShooterPulse) {
    if (now - serviceAbortShooterAt >= 50UL) {
      WriteLoggedCoil(shooterlaneCoil, LOW);
      serviceAbortShooterPulse = LOW;
    }
    return;
  }

  // A tar szenzorait szervizben is olvassuk. Ha mind az ot golyo stabilan
  // visszaert, a jatek mar attract-kesz, de az intmon=4 marad: igy a GUI
  // menuje es a negy fizikai gomb tovabbra is hasznalhato a kilepesig.
  if (TroughFullAndClear(now)) {
    if (serviceAbortFullSince == 0) serviceAbortFullSince = now;
    if (now - serviceAbortFullSince >= TROUGH_SETTLE_MS) {
      if (!RecoverTroughAfterService()) return;
      serviceAbortActive = LOW;
      BIP = 1;
      ball = 1;
      player = 1;
      numofplayers = 1;
      firstplay = HIGH;
      Serial.println(F("SERVICE_DRAINED"));
    }
  }
  else {
    serviceAbortFullSince = 0;
  }
}

boolean PollAttractServiceCombo() {
  if (PollServiceCode()) {
    intmon = 4;
    Serial.println(F("SERVICE_MENU_ENTER"));
    return HIGH; // a zaro Start nem indithat jatekosvalasztot
  }
  return LOW;
}

boolean PollGameplayServiceEntry() {
  const unsigned long now = millis();
  if (!serviceGameArmed && ServiceButtonPressed(startButton, &serviceGameStartHeld)) {
    if (now - serviceGameLastStartAt > SERVICE_GAME_START_WINDOW_MS) {
      serviceGameStartCount = 0;
    }
    serviceGameLastStartAt = now;
    if (serviceGameStartCount < 5) serviceGameStartCount++;
    if (serviceGameStartCount == 5) {
      serviceGameStartCount = 0;
      serviceGameArmed = HIGH;
      serviceGameArmedAt = now;
      serviceStartHeld = HIGH; // The fifth press arms the code, it is not part of it.
      ResetServiceCombo();
      Serial.println(F("SERVICE_ARMED"));
    }
  }

  if (!serviceGameArmed) return LOW;
  if (now - serviceGameArmedAt > SERVICE_GAME_ARMED_TIMEOUT_MS) {
    serviceGameArmed = LOW;
    ResetServiceCombo();
    Serial.println(F("SERVICE_DISARMED"));
    return LOW;
  }
  if (PollServiceCode()) {
    BeginServiceAbort();
    return HIGH;
  }
  return LOW;
}

void ServiceMenuInputPoll() {
  const unsigned long now = millis();
  if (ServiceButtonPressed(leftFlipperButton, &serviceLeftHeld) &&
      now - serviceLeftMenuLastAt >= SERVICE_LEFT_DEBOUNCE_MS) {
    serviceLeftMenuLastAt = now;
    Serial.println(F("SERVICE_LEFT"));
  }
  if (ServiceButtonPressed(rightflipperButton, &serviceRightHeld) &&
      now - serviceRightMenuLastAt >= SERVICE_RIGHT_DEBOUNCE_MS) {
    serviceRightMenuLastAt = now;
    Serial.println(F("SERVICE_RIGHT"));
  }
  if (ServiceButtonPressed(startButton, &serviceStartHeld))
    Serial.println(F("SERVICE_CONFIRM"));
  if (ServiceButtonPressed(ballShooterButton, &serviceShootHeld))
    Serial.println(F("SERVICE_BACK"));
}

uint8_t AvailableGameModeMask(uint8_t playerCount) {
  uint8_t mask = GAME_MODE_MASK_ALL;
  if (playerCount < 2) mask &= ~(1U << GAME_COOP);
  return mask;
}

boolean IsGameModeAvailable(uint8_t mode, uint8_t playerCount) {
  if (mode >= GAME_MODE_COUNT) return false;
  return (AvailableGameModeMask(playerCount) & (1U << mode)) != 0;
}

void NormalizeSelectedGameMode() {
  if (!IsGameModeAvailable((uint8_t)selectedGameMode, (uint8_t)numofplayers)) {
    selectedGameMode = GAME_STANDARD;
  }
}

void StepSelectedGameMode(int8_t direction) {
  int8_t candidate = (int8_t)selectedGameMode;
  for (uint8_t attempts = 0; attempts < GAME_MODE_COUNT; attempts++) {
    candidate += direction;
    if (candidate < 0) candidate = GAME_MODE_COUNT - 1;
    if (candidate >= GAME_MODE_COUNT) candidate = 0;
    if (IsGameModeAvailable((uint8_t)candidate, (uint8_t)numofplayers)) {
      selectedGameMode = (GameMode)candidate;
      return;
    }
  }
  selectedGameMode = GAME_STANDARD;
}

void SendGameModeState() {
  NormalizeSelectedGameMode();
  Serial.print(F("GAME_MODE,"));
  Serial.print((uint8_t)selectedGameMode);
  Serial.print(',');
  Serial.println(AvailableGameModeMask((uint8_t)numofplayers));
  selModeLastSendAt = millis();
}

void SendArcadeState(const __FlashStringHelper* command) {
  Serial.print(command);
  Serial.print(',');
  Serial.println((uint8_t)selectedArcadeGame);
  selModeLastSendAt = millis();
}

void StepSelectedArcadeGame(int8_t direction) {
  int8_t candidate = (int8_t)selectedArcadeGame + direction;
  if (candidate < 0) candidate = ARCADE_GAME_COUNT - 1;
  if (candidate >= ARCADE_GAME_COUNT) candidate = 0;
  selectedArcadeGame = (ArcadeGame)candidate;
}

void EnterArcadeMenu() {
  arcadeMenuActive = HIGH;
  selectedArcadeGame = ARCADE_MUNCHIES;
  selTimeoutTimer = millis();
  wTrig.trackPlayPoly(TRK_MODE_SELECT_WOOSH);
  wTrig.trackPlayPoly(TRK_PUNCH);
  wTrig.trackPlayPoly(TRK_KVAKK);
  SendArcadeState(F("ARCADE_ENTER"));
}

void ExitArcadeMenu() {
  arcadeMenuActive = LOW;
  selTimeoutTimer = millis();
  wTrig.trackPlayPoly(TRK_MODE_SELECT_WOOSH);
  Serial.println(F("ARCADE_EXIT"));
  SendGameModeState();
}

void SendGameStart() {
  NormalizeSelectedGameMode();
  runningGameMode = selectedGameMode;
  runningArcadeGame = selectedArcadeGame;
  Serial.print(F("GAME_START,"));
  Serial.print((uint8_t)runningGameMode);
  Serial.print(',');
  Serial.println(numofplayers);
}

void PlaySelectedGameModeConfirmation() {
  wTrig.trackStop(TRK_MUS_MODE_SELECT);
  wTrig.trackPlayPoly(TRK_MODE_SELECTED);

  // Munchieshoz szandekosan nincs karakterduma. A tobbi modnal minden
  // inditaskor veletlenszeruen Cheech vagy Chong sajat mondata szolal meg.
  uint16_t voiceTrack = 0;
  const boolean useChong = random(0, 2) == 1;
  switch (selectedGameMode) {
    case GAME_STANDARD:
      voiceTrack = useChong ? TRK_CHONG_MODE_STANDARD : TRK_CHEECH_MODE_STANDARD;
      break;
    case GAME_COOP:
      voiceTrack = useChong ? TRK_CHONG_MODE_COOP : TRK_CHEECH_MODE_COOP;
      break;
    case GAME_QUICK:
      voiceTrack = useChong ? TRK_CHONG_MODE_QUICK : TRK_CHEECH_MODE_QUICK;
      break;
    case GAME_MULTIBALL_MAYHEM:
      voiceTrack = useChong ? TRK_CHONG_MODE_MULTIB : TRK_CHEECH_MODE_MULTIB;
      break;
    case GAME_MUNCHIES:
    default:
      break;
  }
  if (voiceTrack != 0) wTrig.trackPlayPoly(voiceTrack);
}

void SendGameModeConfirm() {
  NormalizeSelectedGameMode();
  Serial.print(F("GAME_MODE_CONFIRM,"));
  Serial.println((uint8_t)selectedGameMode);
}

void intmMode() {
  if (intmon == 4) {
    ServiceAbortUpdate();
    ServiceMenuInputPoll();
    return;
  }
  if (intmon == 1) {
    // Ha a GUI hamarabb lep ki a menubol, mint hogy minden golyo visszaert,
    // a biztonsagos visszatoltest attract alatt is fejezzuk be. Addig uj
    // jatek nem indulhat, de a GUI mar nyugodtan mutathatja az attractot.
    if (serviceAbortActive == HIGH) {
      ServiceAbortUpdate();
      return;
    }
    if (PollAttractServiceCombo()) return;
    runLightStartLed = 0;
    ChangePalettePeriodically();

    // A szervizbol a piros Starttal lepunk ki. Varjuk meg ugyanennek a
    // nyomasnak a felengedeset, kulonben az attract kovetkezo frame-je mar
    // uj Startkent latna, es rogton player selectbe ugrana.
    if (serviceExitWaitStartRelease == HIGH) {
      if (SimDigitalRead(startButton) == HIGH) {
        serviceExitWaitStartRelease = LOW;
      }
      return;
    }
      

    if(millis()>heysoundtimer + 10000){
      heysoundcounter ++;
      heysoundtimer = millis();
      if(heysoundcounter == 36){
        heysoundcounter = 0;
        wTrig.trackPlayPoly(TRK_CHEECHFART);
        }
      }

    
    if (SimDigitalRead(startButton) == LOW) {
      // 1. start: jatekosvalaszto mod - a jatek meg NEM indul!
      // (V2-es CharmMode logika visszahozva)
      wTrig.trackPlayPoly(TRK_LETSPLAY);
      Serial.println("Start"); // GUI: kilep az attractbol a SCORE kepernyore
      delay(20);
      numofplayers = 1;
      selectedGameMode = GAME_STANDARD;
      runningGameMode = GAME_STANDARD;
      selectedArcadeGame = ARCADE_MUNCHIES;
      runningArcadeGame = ARCADE_MUNCHIES;
      arcadeMenuActive = LOW;
      selArmSw = LOW;          // az inditashoz elobb el kell engedni a startot
      selShootSw = HIGH;       // a shoot gombot is elesiteni kell
      selLeftSw = (SimDigitalRead(leftFlipperButton) == LOW) ? HIGH : LOW;
      selRightSw = (SimDigitalRead(rightflipperButton) == LOW) ? HIGH : LOW;
      selShootTimer = millis();
      selLeftTimer = millis();
      selRightTimer = millis();
      selTimeoutTimer = millis();
      intmon = 3;
      modeSelectGrooveSeenPlaying = LOW;
      wTrig.trackPlayPoly(TRK_MUS_MODE_SELECT); // egyszeri, nem loopolo groove
      SendData();
      SendGameModeState();
    }
  }

  //// Player/mode select: shoot = jatekosszam, flipperek = mode, start = inditas
  if (intmon == 3) {
    if (PollServiceCode()) {
      wTrig.trackStop(TRK_MUS_MODE_SELECT);
      arcadeMenuActive = LOW;
      intmon = 4;
      Serial.println(F("SERVICE_MENU_ENTER"));
      return;
    }
    SendData(); // folyamatos pontszam/jatekosszam kuldes a GUI-nak
    if (millis() - selModeLastSendAt >= GAME_MODE_SNAPSHOT_MS) {
      if (arcadeMenuActive == HIGH) SendArcadeState(F("ARCADE_STATE"));
      else SendGameModeState();
    }

    if (selArmSw == LOW && SimDigitalRead(startButton) == HIGH) {
      selArmSw = HIGH; // a belepo startnyomas elengedve -> a kovetkezo mar indit
    }
    if (selShootSw == HIGH && millis() - 250 > selShootTimer && SimDigitalRead(ballShooterButton) == HIGH) {
      selShootSw = LOW;
    }

    // Shoot / player select gomb: +1 jatekos (4 utan korbefordul 1-re)
    if (SimDigitalRead(ballShooterButton) == LOW && selShootSw == LOW) {
      selShootSw = HIGH;
      selShootTimer = millis();
      selTimeoutTimer = millis();
      if (arcadeMenuActive == HIGH) {
        ExitArcadeMenu();
      }
      else {
        numofplayers = numofplayers + 1;
        if (numofplayers == 5) {
          numofplayers = 1;
        }
        NormalizeSelectedGameMode();
        wTrig.trackPlayPoly(TRK_ADDPLAYER);
        SendData();
        SendGameModeState();
      }
    }

    if (selLeftSw == HIGH && millis() - selLeftTimer > 120UL &&
        SimDigitalRead(leftFlipperButton) == HIGH) {
      selLeftSw = LOW;
    }
    if (selRightSw == HIGH && millis() - selRightTimer > 120UL &&
        SimDigitalRead(rightflipperButton) == HIGH) {
      selRightSw = LOW;
    }

    if (SimDigitalRead(leftFlipperButton) == LOW && selLeftSw == LOW) {
      selLeftSw = HIGH;
      selLeftTimer = millis();
      selTimeoutTimer = millis();
      if (arcadeMenuActive == HIGH) StepSelectedArcadeGame(-1);
      else StepSelectedGameMode(-1);
      wTrig.trackPlayPoly(TRK_KEYLEFT);
      wTrig.trackPlayPoly(TRK_MODE_SELECT_WOOSH);
      if (arcadeMenuActive == HIGH) SendArcadeState(F("ARCADE_STATE"));
      else SendGameModeState();
    }
    if (SimDigitalRead(rightflipperButton) == LOW && selRightSw == LOW) {
      selRightSw = HIGH;
      selRightTimer = millis();
      selTimeoutTimer = millis();
      if (arcadeMenuActive == HIGH) StepSelectedArcadeGame(1);
      else StepSelectedGameMode(1);
      wTrig.trackPlayPoly(TRK_KEYRIGHT);
      wTrig.trackPlayPoly(TRK_MODE_SELECT_WOOSH);
      if (arcadeMenuActive == HIGH) SendArcadeState(F("ARCADE_STATE"));
      else SendGameModeState();
    }

    // 2. start: jatek inditasa a kivalasztott jatekosszammal
    if (selArmSw == HIGH && SimDigitalRead(startButton) == LOW) {
      if (selectedGameMode == GAME_MUNCHIES && arcadeMenuActive == LOW) {
        EnterArcadeMenu();
        selArmSw = LOW;
        return;
      }
      if (arcadeMenuActive == HIGH) {
        SendArcadeState(F("ARCADE_CONFIRM"));
        wTrig.trackStop(TRK_MUS_MODE_SELECT);
        wTrig.trackPlayPoly(TRK_MODE_SELECTED);
      }
      else {
        SendGameModeConfirm();
        PlaySelectedGameModeConfirmation();
      }
      // A GUI ezalatt a kivalasztott mode-artot finoman meguti, 1.6
      // masodpercig nyugalomban tartja, majd 0.65 masodperc alatt kifakitja.
      // A teljes kesleltetes utan indul csak a tenyleges jatek.
      delay(MODE_SELECT_CONFIRM_MS);
      wTrig.trackPlayPoly(TRK_WEED);
      SendGameStart();
      arcadeMenuActive = LOW;
      Serial.println("Zero");
      delay(300);
      intmon = 0;
      runLightStartLed = 68;
      // Ne induljon elozo attract/jatek stale BIS=5 cache-bol. Az elso
      // adagolas elott ujra kell epulnie egy stabil, sorfolytonos tarmintanak.
      ResetTrustedTroughForNewGame();
      vukRecovery = VUK_RECOVERY_IDLE;
      ball = 1;
      player = 1;
      summaryWaitActive = LOW;
      summaryWaitStartedAt = 0;
      nextBallIsExtra = LOW;
      firstplay = HIGH;
      startmus = HIGH;
      BIP = 1;
      Inittable = HIGH;
      inittable();
      initlight = HIGH;
      Initlights();
      score[0] = 0;
      weedm[0] = 0;
      weedmeter[0] = 180;
      score[1] = 0;
      weedm[1] = 0;
      weedmeter[1] = 180;
      score[2] = 0;
      weedm[2] = 0;
      weedmeter[2] = 180;
      score[3] = 0;
      weedm[3] = 0;
      weedmeter[3] = 180;
      score[4] = 0;
      weedm[4] = 0;
      weedmeter[4] = 180;
      for (uint8_t p = 0; p <= 4; p++) {
        beerCredits[p] = 0;
        jointStack[p] = 0;
        weedQualified[p] = LOW;
        cncCollectionLit[p] = LOW;
      }
      RestorePartyShotsForPlayer();
      SendPartyState();
      weedmetersend();
      feny[0] = 960;
      cheechCollectives[0] = 0;
      chongCollectives[0] = 0;
      cheechCollectives[1] = 0;
      chongCollectives[1] = 0;
      cheechCollectives[2] = 0;
      chongCollectives[2] = 0;
      cheechCollectives[3] = 0;
      chongCollectives[3] = 0;
      cheechCollectives[4] = 0;
      chongCollectives[4] = 0;
      bonus = 0;
      bonusx = 0;
      ballTilted = LOW;
      coopTeamExtraBallAwarded = LOW;
      if (runningGameMode == GAME_MULTIBALL_MAYHEM) {
        StartMayhemChallenge();
      }
      else if (runningGameMode == GAME_MUNCHIES) {
        if (runningArcadeGame == ARCADE_MUNCHIES) {
          StartStandaloneMunchiesChallenge();
        }
        else if (runningArcadeGame == ARCADE_PUFF_N_RIFF) {
          StartStandaloneMunchiesChallenge();
        }
      }
    }

    // A groove egyszer fut le. A WAV Trigger playback reportja utan annak
    // tenyleges vege zarja a selectort; a 180 mp csak kommunikacios fallback.
    const boolean modeSelectGroovePlaying =
        wTrig.isTrackPlaying(TRK_MUS_MODE_SELECT);
    if (modeSelectGroovePlaying) modeSelectGrooveSeenPlaying = HIGH;
    const boolean modeSelectGrooveEnded =
        modeSelectGrooveSeenPlaying == HIGH && !modeSelectGroovePlaying;
    const boolean modeSelectFallbackExpired =
        millis() - selTimeoutTimer > MODE_SELECT_FALLBACK_TIMEOUT_MS;
    if ((millis() - selTimeoutTimer > MODE_SELECT_AUDIO_GRACE_MS &&
         modeSelectGrooveEnded) || modeSelectFallbackExpired) {
      wTrig.trackStop(TRK_MUS_MODE_SELECT);
      intmon = 1;
      numofplayers = 1;
      selectedGameMode = GAME_STANDARD;
      runningGameMode = GAME_STANDARD;
      selectedArcadeGame = ARCADE_MUNCHIES;
      runningArcadeGame = ARCADE_MUNCHIES;
      arcadeMenuActive = LOW;
      heysoundtimer = millis();
      Serial.println("Attract"); // GUI: attract-loop ujraindul
      delay(20);
    }
  }
  if (intmon == 2)
  {

    //// Send buttonstates to Highscore table
    if (SimDigitalRead(leftFlipperButton) == LOW && lfHscSw == 0) {
      lfHscSw = 1;
      lfHscTimer = millis();
      wTrig.trackPlayPoly(TRK_KEYLEFT);
      Serial.println("FLIPPER_LEFT"); // Python GUI protokoll (regi Unity-nev: "Right")
      delay(20);
    }
    if (lfHscSw == 1 && millis() - lfHscTimer > HISCORE_KEY_REPEAT_MS &&
        SimDigitalRead(leftFlipperButton) == HIGH) {
      lfHscSw = 0;
    }

    if (SimDigitalRead(rightflipperButton) == LOW && rfHscSw == 0) {
      rfHscSw = 1;
      rfHscTimer = millis();
      wTrig.trackPlayPoly(TRK_KEYRIGHT);
      Serial.println("FLIPPER_RIGHT"); // Python GUI protokoll (regi Unity-nev: "Left")
      delay(20);
    }
    if (rfHscSw == 1 && millis() - rfHscTimer > HISCORE_KEY_REPEAT_MS &&
        SimDigitalRead(rightflipperButton) == HIGH) {
      rfHscSw = 0;
    }

    if (SimDigitalRead(ballShooterButton) == LOW && shHscSw == 0) {
      shHscSw = 1;
      shHscTimer = millis();
      wTrig.trackPlayPoly(TRK_NEXTLETTER);
      Serial.println("PLAYER_PRESS"); // Python GUI protokoll: betu kivalasztasa
      delay(20);
    }
    if (shHscSw == 1 && millis() - shHscTimer > HISCORE_KEY_REPEAT_MS &&
        SimDigitalRead(ballShooterButton) == HIGH) {
      shHscSw = 0;
    }

    if (SimDigitalRead(startButton) == LOW && stHscSw == 0) {
      stHscSw = 1;
      stHscTimer = millis();
      Serial.println("Start"); // GUI: nevbevitel kihagyasa (skip)
      delay(20);
    }
    if (stHscSw == 1 && millis() - stHscTimer > HISCORE_KEY_REPEAT_MS &&
        SimDigitalRead(startButton) == HIGH) {
      stHscSw = 0;
    }


  }

}
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End intm mode && player select rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////


/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Inittable
/////////////////////////////////////////////////
/////////////////////////////////////////////////

void inittable() {
  if (Inittable == HIGH) {
    ResetBallDrainQualification();
    ResetTiltWarningsForBall();
    cncswitch1 = 0;
    cncswitch2 = 0;
    cncswitch3 = 0;
    weedswitch1 = 0;
    weedswitch2 = 0;
    weedswitch3 = 0;
    weedswitch4 = 0;
    // A friss WEED-lotto/spinner jogosultsag csak az aktualis golyoe.
    // A mar megsodort jointok es a sorok kulon, tartos gyujtemenyek.
    // Standardban tovabbra is golyohoz kotott. CO-OP-ban a kozos csapat
    // kvalifikacioja jatekosvaltaskor megmarad, amig el nem fogyasztjak.
    if (runningGameMode != GAME_COOP) {
      weedQualified[ProgressOwner()] = LOW;
    }
    fishTankLightState1 = 0;
    fishTankLightState2 = 0;
    chongLightActiveSw = 0;
    cheechLightActiveSw = 0;
    chongactive = 0;
    ufosw = 0;
    extraBallLit = LOW; // az EXTRA BALL LIT csak az aktualis golyoig el
    davearr[1] = 0;
    davearr[2] = 0;
    davearr[3] = 0;
    davearr[4] = 0;
    gatearr[1] = 0;
    gatearr[2] = 2;
    gatearr[3] = 0;
    BrdgLowActive = LOW;
    BrdgHighActive = LOW;
    highLoopArmT = 0;
    bonusx1sw = 0;
    bonusx2sw = 0;
    bonusx3sw = 0;
    bonusx4sw = 0;
    spinnersw = 0;
    Inittable = LOW;
    weedmetersend();
    randGift = random(1, 10);
    switch (randGift) {
      case 1:
        cncswitch1 = 2;
        break;
      case 2:
        cncswitch2 = 2;
        break;
      case 3:
        cncswitch3 = 2;
        break;
      case 4:
        weedswitch1 = 2;
        break;
      case 5:
        weedswitch2 = 2;
        break;
      case 6:
        weedswitch3 = 2;
        break;
      case 7:
        weedswitch4 = 2;
        break;
      case 8:
        fishTankLightState1 = 2;
        break;
      case 9:
        fishTankLightState2 = 2;
        break;
    }
    giftsw = 1;
  }
}
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Inittable Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Data send
/////////////////////////////////////////////////
/////////////////////////////////////////////////
void SendData() {
  if (sendDsw == LOW) {
    sendDsw = HIGH;
    sendDtimer = millis();
  }
  if (millis() - 350 > sendDtimer && sendDsw == HIGH) {
    char scoremsg[68];
    snprintf(scoremsg, sizeof(scoremsg), "score,%lu,%d,%d,%d,%lu,%d,%u",
             score[ScoreOwner()], numofplayers, player, ball, bonus, bonusx,
             (uint8_t)runningGameMode);
    Serial.println(scoremsg);
    sendDsw = LOW;
  }


}
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Data send rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////


/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Score
/////////////////////////////////////////////////
/////////////////////////////////////////////////

unsigned long DirectScorePoints(unsigned long basePoints) {
  return hurryUp == HIGH ? basePoints * Scoring::HURRY_UP_MULTIPLIER : basePoints;
}

unsigned long JackpotScorePoints(unsigned long basePoints) {
  const unsigned long points = DirectScorePoints(basePoints);
  // A szorzo UTAN igazitunk, hogy a video, a bemondas es a jovairas ugyanazt
  // az osszeget mondja. Felfele lepunk a legkozelebbi letezo szintre.
  // A lista tetejere eses csak vedelem: a gyakorlatban a legnagyobb elerheto
  // osszeg a 200000, mert a Hurry Up es a SpaceCoke kizarja egymast. A Hurry
  // Up alatt a weed nem elesiti az UFO-t (ufosw ott nem lehet 1), igy a
  // lottot sem lehet sorsolni, a 7-es (SpaceCoke) pedig csak onnan johet;
  // forditva pedig a UFO-ag multiball == 0-hoz kotott.
  for (uint8_t i = 0; i < 8; i++) {
    if (Scoring::JACKPOT_TIERS[i] >= points) return Scoring::JACKPOT_TIERS[i];
  }
  return Scoring::JACKPOT_TIERS[7];
}

void PlayJackpotFeedback(unsigned long basePoints, uint8_t lightEffectId) {
  // Final Mayhem hit has its own exact 2x award and presentation.
  if (MayhemOwnsGameLifecycle() &&
      (!MayhemJackpotsEnabled() || MayhemFinalJackpotNext())) return;
  // A modszam nem azonositja a pontot: a ket hid jackpot-tablaja elter.
  // A GUI pontosan a ScoreJackpot() altal jovairt osszeghez valaszt videot.
  unsigned long points = JackpotScorePoints(basePoints);
  Serial.print("Jackpot_");
  Serial.println(points);
  // A hid-jackpot az ID19 nagy full effektet, a loop-jackpot az ID1 sajat
  // overlayet kapja. Igy mindket animacio valodi jatekesemenyhez tartozik.
  PlayBakedEffectOnce(lightEffectId);

  uint16_t firstTrack = 0;
  switch (points) {
    case 10000UL:  firstTrack = TRK_VO_JACKPOT_10000_A;  break;
    case 15000UL:  firstTrack = TRK_VO_JACKPOT_15000_A;  break;
    case 20000UL:  firstTrack = TRK_VO_JACKPOT_20000_A;  break;
    case 25000UL:  firstTrack = TRK_VO_JACKPOT_25000_A;  break;
    case 30000UL:  firstTrack = TRK_VO_JACKPOT_30000_A;  break;
    case 50000UL:  firstTrack = TRK_VO_JACKPOT_50000_A;  break;
    case 100000UL: firstTrack = TRK_VO_JACKPOT_100000_A; break;
  }
  if (firstTrack != 0) {
    // 50/50 Cheech vagy Chong; a haromvaltozatos alapertelmezes itt TILOS.
    PlaySpeechRange(firstTrack, 2);
  }
  else {
    // Jovobeli, meg nem felmondott osszegnel se mondjunk hibas pontot.
    wTrig.trackPlayPoly(TRK_JACKPOT);
  }
}

void AddAwardedScore(unsigned long scr, unsigned long bns) {
  // A timed-out/completed attempt must not earn more from returning balls.
  if (MayhemOwnsGameLifecycle() && !MayhemScoringEnabled()) return;
  // Mar vegleges pontosszeg: itt sem szorzot, sem jackpot-emelest nem adunk.
  const uint8_t owner = ScoreOwner();
  bonus = bonus + bns;
  score[owner] = score[owner] + scr;
#ifdef SIM_MODE
  // Tesztpadi trace: minden pontozas lathato a sorosonn (choke-point,
  // ezen fut at az osszes alrendszer). Eles buildben nincs itt semmi.
  char tb[52];
  snprintf(tb, sizeof(tb), "T,score,p%d,scr=%lu,bns=%lu,tot=%lu",
           player, scr, bns, score[owner]);
  Serial.println(tb);
#endif
}

void Score(unsigned long scr, unsigned long bns) {
  // Altalanos Hurry Up: 2x kozvetlen pont, valtozatlan golyovegi bonusz.
  AddAwardedScore(DirectScorePoints(scr), bns);
}

void ScoreJackpot(unsigned long scr, unsigned long bns) {
  if (MayhemOwnsGameLifecycle() && !MayhemJackpotsEnabled()) return;
  unsigned long points = JackpotScorePoints(scr);
  if (MayhemFinalJackpotNext()) points *= 2UL;
  AddAwardedScore(points, bns);
  MayhemJackpotCollected(points);
}

uint8_t ScoreOwner() {
  if (runningGameMode == GAME_COOP) return 0;
  return (uint8_t)player;
}

uint8_t ProgressOwner() {
  if (runningGameMode == GAME_COOP) return 0;
  return (uint8_t)player;
}

void StartBallSave(uint32_t durationMs) {
  ballsavetimer = millis(); // rollover-biztos kezdoido
  ballsaversw = HIGH;
  ballsavetime = durationMs;
}

uint32_t NormalBallSaveDurationMs() {
  if (runningGameMode == GAME_COOP) return NORMAL_BALL_SAVE_MS_COOP;
  if (runningGameMode == GAME_QUICK) return NORMAL_BALL_SAVE_MS_QUICK;
  return NORMAL_BALL_SAVE_MS_STANDARD;
}

void StartNormalBallSave() {
  StartBallSave(NormalBallSaveDurationMs());
}

void StartMultiballBallSave() {
  // A multiball vedelme szandekosan nem a normal mode-profile resze.
  StartBallSave(MULTIBALL_BALL_SAVE_MS);
}

// Legalabb minimumMs vedelmet biztosit, de egy mar futo hosszabb save-et
// (peldaul kilovesi vagy multiball save-et) sosem rovidit le.
void EnsureBallSave(uint32_t minimumMs) {
  uint32_t now = millis();
  uint32_t remaining = 0;
  if (ballsaversw == HIGH && ballsavetimer != 0 &&
      now - ballsavetimer < ballsavetime) {
    remaining = ballsavetime - (now - ballsavetimer);
  }
  if (remaining < minimumMs) {
    StartBallSave(minimumMs);
  }
}

void StartUfoCoilPulse() {
  if (ufoCoilPulseActive == HIGH) return;
  ufoCoilPulseActive = HIGH;
  ufoCoilPulseStartedAt = millis();
  ufoEjectGuard.begin(ufoCoilPulseStartedAt);
  WriteLoggedCoil(ufoCoil, HIGH);
}

void UpdateUfoCoilPulse() {
  if (ufoCoilPulseActive == LOW) return;
  if (millis() - ufoCoilPulseStartedAt < UFO_COIL_PULSE_MS) return;
  WriteLoggedCoil(ufoCoil, LOW);
  ufoCoilPulseActive = LOW;
  // A teljes 2 mp-es piheno a tekercs kikapcsolasatol szamit.
  ufoEjectGuard.begin(millis());
}

void StopUfoCoilPulse() {
  WriteLoggedCoil(ufoCoil, LOW);
  ufoCoilPulseActive = LOW;
  vukRecovery = VUK_RECOVERY_IDLE;
}

void StartUfoEjectBallSave(unsigned long minimumMs) {
  if (ufoEjectSaveStarted == LOW) {
    ufoEjectSaveStarted = HIGH;
    // A fizikai UFO-kidobas egyetlen, kozos hangja. A flag miatt a tekercs
    // teljes 50 ms-os huzasa alatt sem indul ujra frame-enkent.
    wTrig.trackPlayPoly(TRK_UFO_EJECT_BALL);
    EnsureBallSave(minimumMs);
    // Az altalanos ball-save nem kap kulon effektet: ez kifejezetten az UFO
    // altal visszaadott golyo rovid vedelmet jelzi.
    PlayBakedEffectOnce(25); // UFO Ball Back
    // Pontosan egy impulzus induljon. A regi UFOO-agak a teljes 0,5 mp-es
    // utokovetes alatt frame-enkent ujra HIGH->LOW-ra rangattak a kimenetet.
    StartUfoCoilPulse();
    vukRecovery = VUK_WAIT_CLEAR;
  }
}

boolean ExtraBallLotteryBlocked() {
  return (extraball > 0 || extraBallLit == HIGH ||
          (runningGameMode == GAME_COOP && coopTeamExtraBallAwarded == HIGH));
}

boolean TryAwardExtraBall() {
  if (runningGameMode == GAME_COOP && coopTeamExtraBallAwarded == HIGH) {
    return false;
  }
  if (extraball > 0) return false;
  extraball = 1;
  if (runningGameMode == GAME_COOP) coopTeamExtraBallAwarded = HIGH;
  return true;
}

uint8_t CurrentUfoPartyTier() {
  // 3 joint = Love Pack (SpaceCoke), 2 joint = Feature Wheel.
  // Egy joint ONMAGABAN inaktiv, igy tovabb gyujtheto. Ha melle ujra
  // kigyullad a WEED, az UFO Super Cashout lotteryt ad, de a jointot nem
  // fogyasztja el. Joint nelkul a WEED a sima Cashoutot nyitja.
  const uint8_t owner = ProgressOwner();
  // Quickben az UFO mindig ad valamit. A WEED teljesitese ezt az egyszeru
  // random jutalmat egyetlen alkalomra a mar meglevo Feature Wheelre emeli.
  if (runningGameMode == GAME_QUICK) {
    return (weedQualified[owner] == HIGH)
             ? UFO_PARTY_FEATURE_WHEEL : UFO_PARTY_QUICK_RANDOM;
  }
  if (jointStack[owner] >= 3) return UFO_PARTY_LOVE_PACK;
  if (jointStack[owner] == 2) return UFO_PARTY_FEATURE_WHEEL;
  if (jointStack[owner] == 1) {
    return (weedQualified[owner] == HIGH)
             ? UFO_PARTY_SUPER_CASHOUT : UFO_PARTY_NONE;
  }
  if (weedQualified[owner] == HIGH) return UFO_PARTY_CASHOUT;
  return UFO_PARTY_NONE;
}

boolean RollJointLit() {
  // Az N. jointhoz N sor kell: az elsohoz 1, a masodikhoz 2, a harmadikhoz 3.
  // A jointok igy nem "fogyasztjak" a sort, hanem egyre tobbet kovetelnek meg
  // belole, tehat a ket szamlalo egyutt telik meg haromig.
  const uint8_t owner = ProgressOwner();
  return (weedQualified[owner] == HIGH &&
          beerCredits[owner] >= jointStack[owner] + 1 &&
          jointStack[owner] < 3 && multiball == 0 && hurryUp == LOW);
}

void SendPartyState() {
  const uint8_t owner = ProgressOwner();
  char msg[40];
  snprintf(msg, sizeof(msg), "Party,%d,%u,%u,%u,%u",
           player, beerCredits[owner], jointStack[owner],
           CurrentUfoPartyTier(), weedQualified[owner] == HIGH ? 1 : 0);
  Serial.println(msg);
}

void SendPartyEvent(const char* eventName) {
  Serial.print("PartyEvent,");
  Serial.print(player);
  Serial.print(",");
  Serial.println(eventName);
}

// Egymas utani voice-overek kozul valaszt (alapbol 3, jackpotnal 2). uint16_t kell,
// mert az uj UFO-csomag egy resze a 255-os trackazonosito folott van.
void PlaySpeechRange(uint16_t firstTrack, uint8_t count) {
  uint16_t track = firstTrack + (uint16_t)random(0, count);
  wTrig.trackPlayPoly((int)track);
#ifdef SIM_MODE
  char tb[28];
  snprintf(tb, sizeof(tb), "T,speech,%u", track);
  Serial.println(tb);
#endif
}

void RestorePartyShotsForPlayer() {
  if (multiball != 0 || hurryUp == HIGH) {
    ufosw = 0;
    spinnersw = 2;
    return;
  }
  ufosw = (CurrentUfoPartyTier() != UFO_PARTY_NONE) ? 1 : 0;
  spinnersw = (weedQualified[ProgressOwner()] == HIGH) ? 1 : 0;
}

void ConsumeUfoPartyReward(uint8_t tier) {
  const uint8_t owner = ProgressOwner();
  if (runningGameMode == GAME_QUICK && tier == UFO_PARTY_QUICK_RANDOM) {
    // Az alap Quick-UFO korlatlanul ujra elerheto; nincs progression, amit
    // el kellene fogyasztania.
    ufosw = 1;
    return;
  }
  if (runningGameMode == GAME_QUICK && tier == UFO_PARTY_FEATURE_WHEEL) {
    // Quickben ugyanaz a WEED egyszerre gyujtja ki a Wheelt es a gyors
    // spinner-lepcso kezdetet. A Wheel elfogyasztja a sajat jogosultsagat,
    // de a spinner a golyo vegeig/multiball-inditasig aktiv marad.
    weedQualified[owner] = LOW;
    ufosw = 1;
    spinnersw = 1;
    SendPartyState();
    return;
  }
  weedQualified[owner] = LOW;
  spinnersw = 0;
  // Csak a Feature Wheel es a Love Pack fogyasztja el a jointokat. A Super
  // Cashout elhasznalja a friss WEED-et, de az egy jointot meghagyja tovabbi
  // gyujteshez. A magasabb tiereknel a jointokkal EGYUTT a hozzajuk gyujtott
  // sor is elfogy - ket joint ket sort visz.
  if (tier >= UFO_PARTY_FEATURE_WHEEL) {
    uint8_t spent = jointStack[owner];
    jointStack[owner] = 0;
    beerCredits[owner] = (beerCredits[owner] > spent)
                            ? (uint8_t)(beerCredits[owner] - spent) : 0;
  }
  ufosw = 0;
  SendPartyState();
}

void RollJoint() {
  if (!RollJointLit()) return;
  const uint8_t owner = ProgressOwner();

  // A sor NEM fogy el a jointtol: a ket szamlalo egymastol fuggetlenul
  // gyulik 3-ig, es a Love Packhoz mindketto kell. A RollJointLit() tovabbra
  // is megkovetel legalabb egy sort ahhoz, hogy egyaltalan lehessen sodorni.
  jointStack[owner]++;
  weedQualified[owner] = LOW;
  spinnersw = 0;
  // Az UFO allapota a szintbol jon: egy jointnal inaktiv marad, kettonel-
  // haromnal viszont van mit atvennie.
  ufosw = (CurrentUfoPartyTier() != UFO_PARTY_NONE) ? 1 : 0;

  uint8_t index = jointStack[owner] - 1;
  Score(Scoring::JOINT_POINTS[index], Scoring::JOINT_BONUS[index]);
  if (jointStack[owner] == 1) {
    PlaySpeechRange(TRK_VO_CHONG_JOINT_ROLLED_1_A);
  }
  else if (jointStack[owner] == 2) {
    PlaySpeechRange(TRK_VO_UFO_JOINT_ROLLED_2_A);
  }
  else {
    PlaySpeechRange(TRK_VO_UFO_LOVE_PACK_READY_A);
  }
  // Fenyeffekt: az elso ket jointra a JointRolled (ID12), a harmadikra -
  // ami mar Love Packot jelent - a Lovepack (ID13). Mindketto overlay,
  // tehat a jatek-fenyre rajzol; a PlayBakedEffectOnce ezt magatol kezeli.
  PlayBakedEffectOnce((jointStack[owner] >= 3) ? 13 : 12);

  if (jointStack[owner] == 1) {
    SendPartyEvent("JOINT1");
  }
  else if (jointStack[owner] == 2) {
    SendPartyEvent("JOINT2");
  }
  else {
    SendPartyEvent("LOVE_PACK");
  }
  // A sodras animacioja: a GUI-ban JOINT_ROLLED_1..3 nevu sequence-ek
  // vannak. A PartyEvent csak szoveges allapot, video-triggert kulon kell
  // kuldeni - enelkul nem jatszott le semmit a sodrasnal.
  Serial.print("JOINT_ROLLED_");
  Serial.println(jointStack[owner]);
  delay(20);
  SendPartyState();
}

int DrawStandardUfoLottery(uint8_t tier) {
  int result = 3;

  if (tier == UFO_PARTY_LOVE_PACK) {
    result = 7; // SpaceCoke Multiball
  }
  else if (tier == UFO_PARTY_FEATURE_WHEEL) {
    // Ket joint: Munchies / Hurry Up / azonnali Extra Ball. A mar aktiv
    // vagy betarazott feature-t kihagyjuk, nehogy a jatekos ures nyeremenyt kapjon.
    const uint8_t featureResults[3] = { 9, 2, 1 };
    do {
      result = featureResults[random(0, 3)];
    } while ((result == 1 && ExtraBallLotteryBlocked()) ||
             (result == 2 && hurryUp == HIGH));
  }
  else if (tier == UFO_PARTY_SUPER_CASHOUT) {
    // Egy joint valoban tobbet erjen a sima UFO-nal: csak a 30000 pontos
    // fo dij, multiplayerben 20000 pont lopas, illetve EXTRA BALL LIT.
    const uint8_t singleResults[2] = { 5, 10 };
    const uint8_t multiResults[3]  = { 5, 8, 10 };
    do {
      result = (numofplayers == 1 || runningGameMode == GAME_COOP)
        ? singleResults[random(0, 2)]
        : multiResults[random(0, 3)];
    } while (result == 10 && ExtraBallLotteryBlocked());
  }
  else {
    // Sima WEED cashout: negy pontjutalom, multiplayerben pontlopas,
    // valamint EXTRA BALL LIT. Hurry Up/minigame/SpaceCoke nincs ebben a tierben.
    const uint8_t singleResults[5] = { 3, 4, 5, 6, 10 };
    const uint8_t multiResults[6]  = { 3, 4, 5, 6, 8, 10 };
    do {
      result = (numofplayers == 1 || runningGameMode == GAME_COOP)
        ? singleResults[random(0, 5)]
        : multiResults[random(0, 6)];
    } while (result == 10 && ExtraBallLotteryBlocked());
  }

  return result;
}

int DrawQuickUfoLottery(uint8_t tier) {
  if (tier == UFO_PARTY_FEATURE_WHEEL) {
    return DrawStandardUfoLottery(tier);
  }

  // Partybarat alap-UFO: negy pontjutalom, Space Coke vagy Extra Ball Lit.
  // A kozvetlen Extra Ball, Hurry Up es Munchies kizarolag a WEED utan
  // elerheto, sajat felvezeto animacios Feature Wheelben marad; pontlopas
  // sincs Quickben.
  int result = random(3, 9); // 3..8
  if (result == 8) result = 10; // pontlopas helyett Extra Ball Lit
  while (result == 10 && ExtraBallLotteryBlocked()) {
    result = random(3, 8); // ilyenkor biztosan 3..7 kozul huzunk
  }
  return result;
}

int DrawUfoRewardForMode(uint8_t tier) {
  // Csak a huzasi policy ter el; a prezentacio es a jutalom vegrehajtasa a
  // bizonyitott kozos UFO state machine-ben marad.
  int result = (runningGameMode == GAME_QUICK)
                 ? DrawQuickUfoLottery(tier)
                 : DrawStandardUfoLottery(tier);
#ifdef SIM_MODE
  if (simForceLottery > 0) {
    int forced = simForceLottery;
    simForceLottery = 0;
    if (!ExtraBallLotteryBlocked() || (forced != 1 && forced != 10)) {
      result = forced;
    }
    else {
      Serial.println("SIM,extra-ball-lottery-blokkolva");
    }
  }
#endif
  return result;
}

const char* UfoWheelResultName() {
  if (lottery == 1) return "EXTRABALL";
  if (lottery == 2) return "HURRYUP";
  return "MUNCHIES";
}

void PlayUfoWheelResultVoice() {
  if (ufoWheelResultVoicePlayed == HIGH) return;
  ufoWheelResultVoicePlayed = HIGH;

  if (lottery == 1) {
    PlaySpeechRange(TRK_VO_UFO_WHEEL_EXTRA_BALL_A);
  }
  else if (lottery == 2) {
    PlaySpeechRange(TRK_VO_UFO_WHEEL_HURRY_UP_A);
  }
  else {
    PlaySpeechRange(TRK_VO_UFO_WHEEL_MUNCHIES_A);
  }
}

void SendUfoWheelStart() {
  Serial.print("WheelStart,");
  Serial.print(ufoWheelSession);
  Serial.print(",");
  Serial.println(UfoWheelResultName());
  ufoWheelLastSendAt = millis();
}

void ApplyUfoLotteryEntryAward(boolean playLegacyVideo) {
  if (lottery == 1) {
    TryAwardExtraBall(); // nem stackelunk egynel tobbet
    // Az azonnali Extra Ball CSAK a ketjointos Feature Wheelbol johet, annak
    // pedig sajat eredmenyklipje van (UfoWheel_ExtraBall), amit a GUI a kerek
    // utan lancol. A regi "Ufo5" legacy trigger ezert kikerult.
    SendPartyEvent("WHEEL_EXTRA_BALL");
  }

  if (lottery == 10) {
    extraBallLit = HIGH;
    Serial.println("Ufo8");
    delay(20);
  }

  // lottery 2..7: pontszam + video-trigger (a video-nevek szandekosan
  // kevertek - a regi Unity-korszakbol, lasd VIDEO_MAP.md). Index = lottery-2.
  if (lottery >= 2 && lottery <= 7) {
    static const unsigned long lotScr[6] = { 5000, 15000, 20000, 30000, 25000, 40000 };
    static const unsigned long lotBns[6] = {  100,   100,   150,   250,   250,  2000 };
    // A 0. hely (lottery 2 = Hurry Up) NULL: az csak a Feature Wheelbol jon,
    // aminek sajat eredmenyklipje van, es a kerekes ut sosem kuld legacy
    // videot. A tobbi index a sima cashout, illetve a Love Pack (Ufo9).
    static const char* const   lotVid[6] = { NULL, "Ufo1", "Ufo2", "Ufo4", "Ufo3", "Ufo9" };
    Score(lotScr[lottery - 2], lotBns[lottery - 2]);
    if (lottery == 2) {
      SendPartyEvent("WHEEL_HURRY_UP");
    }
    else if (playLegacyVideo) {
      Serial.println(lotVid[lottery - 2]);
      delay(20);
    }
  }

  if (lottery == 8) {
    // PONTLOPAS: sima cashoutnal -10000, egyjointos Super Cashoutnal
    // -20000 pont egy veletlen MASIK jatekosnak.
    ufoMinus = ((player - 1 + random(1, numofplayers)) % numofplayers) + 1;
    unsigned long stealAmount = (ufoAwardTier == UFO_PARTY_SUPER_CASHOUT)
                                  ? 20000UL : 10000UL;
    if (score[ufoMinus] >= stealAmount) score[ufoMinus] -= stealAmount;
    else score[ufoMinus] = 0;
    Serial.print("Steal,");
    Serial.print(ufoMinus);
    Serial.print(",");
    Serial.println(stealAmount);
    Serial.print("Ufo");
    Serial.println(9 + ufoMinus);
    delay(20);
  }
}

void StartUfoLotteryVisuals() {
  wTrig.trackPause(TRK_THEME);
  // UFO Lottery (weed kigyujtve): baked ID2 a 0-67-en, felul palettas feny.
  effect = HIGH;
  effectID = 2;
  runLightStartLed = 68;
  SetupPurpleAndGreenPalette();
}

void BeginUfoLotteryPresentation(boolean playLegacyVideo) {
  StartUfoLotteryVisuals();
  // A sima WEED es az egyjointos Super Cashout lottery alatt ez adja a
  // hatterzenet. A Feature Wheel sajat (TRK_UFO_WHEEL_BG), a Love Pack pedig
  // SpaceCoke hangot kap, ezert azokra nem inditjuk el.
  if (ufoAwardTier == UFO_PARTY_CASHOUT ||
      ufoAwardTier == UFO_PARTY_SUPER_CASHOUT ||
      ufoAwardTier == UFO_PARTY_QUICK_RANDOM) {
    wTrig.trackPlayPoly(TRK_HAPPYUFO);
  }
  ApplyUfoLotteryEntryAward(playLegacyVideo);
  if (lottery == 8) {
    // Ufo10..13 animacio mar az ApplyUfoLotteryEntryAward()-ban elindult;
    // a kirabolt jatekos sajat reakcioja ezzel egy idoben induljon.
    PlayUfoMinusVoice(ufoMinus);
  }
  if (lottery == 7) {
    // Ufo9 indulas: minden korabbi jatekhang elhallgat, es csak a 45-os
    // alaphang szol. A tenyleges Space Coke robbanashangok a PNG 117.
    // framejere (~3.5 mp) vannak idozitve az UpdateSpaceCokeAudioCue()-ban.
    wTrig.stopAllTracks();
    wTrig.trackPlayPoly(TRK_HAPPYUFO);
    spaceCokeAudioPending = HIGH;
    spaceCokeAudioCueAt = millis();
  }
  ufoshoot = 4;
  ufoshoottimer = millis();
  ufoshoottimer2 = ufoshoottimer;
}

void StartUfoWheelPresentation() {
  // A fizikai UFO-visszajelzes a teljes GUI-lanccal egyutt indul, nem csak
  // annak vege utan villan fel egy pillanatra.
  StartUfoLotteryVisuals();
  wTrig.trackPlayPoly(TRK_UFO_WHEEL_BG);
  PlaySpeechRange(TRK_VO_UFO_FEATURE_WHEEL_A);
  // A Wheel (ID15) a kerek teljes porgese alatt fut: az intro utan a
  // loop-szakaszon marad, amig a GUI vissza nem szol (lasd
  // CompleteUfoWheelPresentation -> ReleaseHoldingBakedEffect).
  StartHoldingBakedEffect(15);
  ufoWheelChaseStartedAt = millis();
  ufoWheelSession++;
  if (ufoWheelSession == 0) ufoWheelSession = 1;
  ufoWheelWaiting = HIGH;
  ufoWheelResultVoicePlayed = LOW;
  ufoWheelStartedAt = millis();
  ufoshoot = 6; // a golyo a GUI visszajelzeseig a VUK-ban parkol
  SendUfoWheelStart();
}

void CompleteUfoWheelPresentation() {
  if (!ufoWheelWaiting) return;
  // Ha a GUI a varnal korabban vagy kapcsolat-hiba miatt kesobb kuldi a
  // DONE-t, az eredmenyhang akkor sem maradhat el es nem szolhat ketszer.
  PlayUfoWheelResultVoice();
  ufoWheelWaiting = LOW;
  ufoWheelChaseStartedAt = 0;
  // Megallt a kerek: a loop-bol atlepunk a cooldown (outro) szakaszba,
  // ami meg lefut egyszer. Nem vagjuk el, mint egy Stop tenne.
  ReleaseHoldingBakedEffect();

  if (lottery == 9 && hurryUp == LOW) {
    ufoshoot = 0;
    SendPartyEvent("WHEEL_MUNCHIES");
    StartMunchiesMode(MUNCHIES_FROM_VUK);
    return;
  }

  // A GUI lejatszotta a 6 mp-es kereket, elinditotta az 5 mp-es eredmenyt,
  // es ezzel egyutt kuldte a DONE-t. A regi 5,5 mp-es video-holdot nem
  // varjuk ki ujra: a jutalom es a VUK-kidobas az animacio alatt indul.
  ApplyUfoLotteryEntryAward(LOW);
  ufoshoot = 4;
  ufoshoottimer = millis() - UFO_LOTTERY_HOLD_MS;
  ufoshoottimer2 = ufoshoottimer;
}

void HandleUfoWheelDone(const char* command) {
  if (!ufoWheelWaiting || strncmp(command, "WHEEL_DONE,", 11) != 0) return;
  char* endp;
  unsigned long session = strtoul(command + 11, &endp, 10);
  if (*endp != '\0' || session != ufoWheelSession) return;
  CompleteUfoWheelPresentation();
}

void UpdateUfoWheelPresentation() {
  if (!ufoWheelWaiting) return;
  unsigned long now = millis();
  // A firmware mar a sorsolaskor ismeri az eredmenyt, ezert a hatmasodperces
  // GUI-wheel 5. masodperceben el tudja inditani a megfelelo UFO-mondatot.
  if (ufoWheelResultVoicePlayed == LOW &&
      now - ufoWheelStartedAt >= UFO_WHEEL_RESULT_VOICE_MS) {
    PlayUfoWheelResultVoice();
  }
  if (now - ufoWheelStartedAt >= UFO_WHEEL_TIMEOUT_MS) {
    Serial.println("WheelStatus,Timeout");
    CompleteUfoWheelPresentation();
    return;
  }
  if (now - ufoWheelLastSendAt >= UFO_WHEEL_RETRY_MS) SendUfoWheelStart();
}

boolean CollectExtraBallLitAtHighRamp() {
  // Hurry Up alatt a nagyhid kizarolag a 25000-es cashout. Az Extra Ball
  // Lit nem vesz el: a mod vege utan ugyanazon a golyon ujra gyujtheto.
  if (hurryUp == HIGH || extraBallLit == LOW || extraball > 0 ||
      SimDigitalRead(bridgeHighSwitch) != LOW || BrdgHighSw != 0) {
    return false;
  }
  extraBallLit = LOW;
  if (!TryAwardExtraBall()) return false;
  PlaySpeechRange(TRK_VO_CHONG_EXTRA_BALL_A);
  PlayBakedEffectOnce(37); // High Ramp Extra Ball Collect
  Serial.println("ExtraB");
  delay(20);
  return true;
}

// Veletlen beszedhang lejatszasa egy listabol. RNG-ekvivalens a regi
// random(1,count+1)+switch valtozattal: EGY random() huzas, es a tracks[]
// index pontosan a switch case-eket tukrozi -> azonos hang, azonos RNG-allapot.
void PlaySpeech(const uint8_t* tracks, uint8_t count) {
  uint8_t t = tracks[random(0, count)];
  wTrig.trackPlayPoly(t);
#ifdef SIM_MODE
  char tb[24];
  snprintf(tb, sizeof(tb), "T,speech,%u", t);
  Serial.println(tb);
#endif
}
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Score Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////


/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Initlights
/////////////////////////////////////////////////
/////////////////////////////////////////////////
void RestoreStaticPlayfieldLeds() {
  // Ezeket semmilyen normal jatekrutin nem animalja. Az overlay effektek
  // viszont atmenetileg irhatnak rajuk, ezert az alapallapotukat minden
  // jatek-frame elejen visszaallitjuk; maga az aktualis overlay kesobb,
  // kozvetlenul a FastLED.show() elott tovabbra is szabadon felulirhatja.
  leds[0] = CRGB::White;
  leds[1] = CRGB::White;
  leds[4] = CRGB::White;
  leds[5] = CRGB::White;
  leds[11] = CRGB::White;
  leds[12] = CRGB::White;
  leds[13] = CRGB::White;
  leds[14] = CRGB::White;

  leds[LED_RRAMP_ARROW_22] = CRGB::Black;
  leds[LED_RRAMP_ARROW_21] = CRGB::Black;
  leds[LED_RIGHT_LOOP_2] = CRGB::Black;
  leds[LED_RIGHT_LOOP_1] = CRGB::Black;
}

void Initlights() {
  if (initlight == 1) {
    leds[0] = CRGB::White;
    leds[1] = CRGB::White;
    //leds[LED_DAVE_V] = CRGB::Black; // V
    //leds[LED_DAVE_E] = CRGB::Black; // E
    leds[4] = CRGB::White;
    leds[5] = CRGB::White;
    //leds[LED_BONUS_X8] = CRGB::Black; // x8
    //leds[LED_BONUS_X6] = CRGB::Black; // x6
    //leds[LED_BALLSAVE] = CRGB::Black; // Ballsave
    //leds[LED_BONUS_X4] = CRGB::Black; // x4
    //leds[LED_BONUS_X2] = CRGB::Black; // x2
    leds[11] = CRGB::White;
    leds[12] = CRGB::White;
    leds[13] = CRGB::White;
    leds[14] = CRGB::White;
    //leds[LED_DAVE_A] = CRGB::Black; // A
    //leds[LED_DAVE_D] = CRGB::Black; // D
    leds[LED_CNC_AMBIENT] = CRGB::White; // CnC ambient
    //leds[LED_CNC_C1] = CRGB::Black; // C
    //leds[LED_CNC_AMP] = CRGB::Black; // &
    //leds[LED_CNC_C2] = CRGB::Black; // C
    leds[LED_LEFT_LOOP_1] = CRGB::Black; // Left loop
    leds[LED_LEFT_LOOP_2] = CRGB::Black; // Left loop
    leds[LED_LEFT_RAMP_AMBIENT] = CRGB::White; // Left ramp ambient
    leds[LED_LEFT_RAMP_1] = CRGB::Black; // Left ramp
    leds[LED_LEFT_RAMP_2] = CRGB::Black; // Left ramp
    leds[LED_CHONG_IND] = CRGB::Black; // Chong indicator
    leds[LED_GET_HIGH_1] = CRGB::Black; // Get High
    leds[LED_GET_HIGH_2] = CRGB::Black; // Get high
    //leds[LED_WEED_W] = CRGB::Black; // W
    //leds[LED_WEED_E1] = CRGB::Black; // E
    //leds[LED_WEED_E2] = CRGB::Black; // E
    //leds[LED_WEED_D] = CRGB::Black; // D
    leds[LED_CHEECH_IND] = CRGB::Black; // Cheech indicator
    leds[LED_RRAMP_ARROW_22] = CRGB::Black; // Right ramp arrow 2/2
    leds[LED_RRAMP_ARROW_21] = CRGB::Black; // Right ramp arrow 2/1
    leds[LED_RRAMP_ARROW_12] = CRGB::Black; // Right ramp arrow 1/1
    leds[LED_RRAMP_ARROW_11] = CRGB::Black; // Right ramp arrow 1/1
    //leds[LED_CHEECH_WHEEL] = CRGB::Orange; // Cheech wheel
    //leds[LED_CHONG_PIPE] = CRGB::Orange; // Chong Pipe
    //leds[LED_CHONG_ROACH] = CRGB::Orange; // Chong Cockroach
    //leds[LED_CHEECH_CIGAR] = CRGB::Orange; // Cheech cigar
    leds[LED_UFO_ARROW_1] = CRGB::Black; // UFO arrow 1
    leds[LED_UFO_ARROW_2] = CRGB::Black; // UFO arrow 2
    leds[LED_RIGHT_LOOP_2] = CRGB::Black; // Right loop 2
    leds[LED_RIGHT_LOOP_1] = CRGB::Black; // Right loop 1
    //leds[LED_MUF_DVR] = CRGB::Orange; // MUF dvr
    //leds[LED_CHONG_KEY] = CRGB::Orange; // Chong plunger key
    leds[LED_FISH] = CRGB::Black; // Fish
    leds[LED_TANK] = CRGB::Black; // Tank
    leds[LED_FISHTANK_AMBIENT] = CRGB::White; // Fishtank ambient
    leds[LED_RIGHT_RAMP_AMBIENT] = CRGB::White; // Right ramp ambient
    leds[LED_GATE3_AMBIENT] = CRGB::Green; // Gate 3 ambient
    leds[LED_GATE3] = CRGB::Black; // Gate 3
    leds[LED_GATE32_AMBIENT] = CRGB::Green; // Gate 32 ambient
    leds[LED_GATE2] = CRGB::White; // Gate 2
    leds[LED_GATE21_AMBIENT] = CRGB::Green; // Gate 21 ambient
    leds[LED_GATE1] = CRGB::Black; // Gate 1
    leds[LED_GATE1_AMBIENT] = CRGB::Green; // Gate 1 ambient
    leds[LED_MICHOAKAN] = CRGB::Gray; // Michoakan
    leds[LED_ACAPULCO] = CRGB::Gray; // Acapulco Gold
    leds[LED_HIGHTABLE_FLASHER] = CRGB::Gray; // Hightable flasher
    leds[LED_THAI] = CRGB::Gray; // Thai stick
    leds[LED_LABRADOR] = CRGB::Gray; // Labrador
    leds[LED_POP1] = CRGB::Blue; // Pop1
    leds[LED_POP2] = CRGB::Blue; // Pop2
    leds[LED_POP3] = CRGB::Blue; // Pop3
    leds[LED_CAR_AMBIENT] = CRGB::Yellow; // Car ambient
    runLightStartLed = 68;
    currentPalette = RainbowColors_p;
    initlight = 0;
  }
}
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Initlight rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////


/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Flippers
/////////////////////////////////////////////////
/////////////////////////////////////////////////

boolean FlipperGameplayAllowed() {
  // intmon==0 also covers the ball-end summary, so UI mode alone is not
  // sufficient. firstplay stays HIGH until the next ball is actually fed.
  if (intmon != 0 || summaryWaitActive == HIGH || firstplay == HIGH ||
      ballTilted == HIGH || MunchiesOwnsGameLoop() ||
      StandaloneMunchiesOwnsGameLoop()) return false;
  // Mayhem keeps live flippers through its successful stage transitions,
  // but not while waiting for balls, counting down, settling or completed.
  if (MayhemOwnsGameLifecycle() && !MayhemScoringEnabled()) return false;
  return true;
}

void DisableFlippers() {
  digitalWrite(leftFlipperBat, LOW);
  digitalWrite(rightFlipperBat, LOW);
  flipl = LOW;
  flipr = LOW;
  flipltimer = 0;
  fliprtimer = 0;
}

void EnforceFlipperState() {
  if (!FlipperGameplayAllowed()) DisableFlippers();
}

void Left_Flipper() {
  if (!FlipperGameplayAllowed()) {
    DisableFlippers();
    return;
  }
  if (SimDigitalRead(leftFlipperButton) == LOW && flipl == 0) {
    flipl = 1;
    flipltimer = millis();
  }
  if (flipl == 1) {
    digitalWrite(leftFlipperBat, HIGH);
  }
  if (SimDigitalRead(leftFlipperButton) == HIGH && millis() - 100 > flipltimer) {
    digitalWrite(leftFlipperBat, LOW);
    flipl = 0;
  }
}


void Right_Flipper() {
  if (!FlipperGameplayAllowed()) {
    DisableFlippers();
    return;
  }
  if (SimDigitalRead(rightflipperButton) == LOW && flipr == 0) {
    flipr = 1;
    fliprtimer = millis();
  }
  if (flipr == 1) {
    digitalWrite(rightFlipperBat, HIGH);
  }
  if (SimDigitalRead(rightflipperButton) == HIGH && millis() - 100 > fliprtimer) {
    digitalWrite(rightFlipperBat, LOW);
    flipr = 0;
  }
}

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Flippers Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Slingshots
/////////////////////////////////////////////////
/////////////////////////////////////////////////


void Right_Slingshot() {
  if (SimDigitalRead(rightSlingshotSwitch) == LOW && slingr == 0) {
    slingr = 1;
    slingrtimer = millis();
    wTrig.trackPlayPoly(TRK_BIGYONG);
    ufoInactivesw = 1;
    ufoInactiveTimer = millis();
    ballHandlerSkip = 1;
    ballHandlerSkipTimer = millis();

    Score(Scoring::SLING_POINTS, Scoring::SLING_BONUS);
    TriggerHurryHit(HURRY_ZONE_SLING_RIGHT);

  }
  if (slingr == 1 && millis() - 12 < slingrtimer) {
    WritePlayfieldCoil(rightSlingshotCoil, HIGH);
  }
  else {
    WritePlayfieldCoil(rightSlingshotCoil, LOW);
  }

  if (SimDigitalRead(rightSlingshotSwitch) == HIGH && millis() - 500 > slingrtimer) {
    slingr = 0;
  }
}







void Left_Slingshot() {
  if (SimDigitalRead(leftSlingshotSwitch) == LOW && slingl == 0) {
    slingl = 1;
    slingltimer = millis();
    wTrig.trackPlayPoly(TRK_BIGYONG);
    ufoInactivesw = 1;
    ufoInactiveTimer = millis();
    ballHandlerSkip = 1;
    ballHandlerSkipTimer = millis();

    Score(Scoring::SLING_POINTS, Scoring::SLING_BONUS);
    TriggerHurryHit(HURRY_ZONE_SLING_LEFT);

  }
  if (slingl == 1 && millis() - 12 < slingltimer) {
    WritePlayfieldCoil(leftSlingshotCoil, HIGH);
  }
  else {
    WritePlayfieldCoil(leftSlingshotCoil, LOW);
  }
  if (SimDigitalRead(leftSlingshotSwitch) == HIGH && millis() - 500 > slingltimer) {
    slingl = 0;
  }
}

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Slingshots Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// CnC
/////////////////////////////////////////////////
/////////////////////////////////////////////////

void CnC() {
  const uint8_t owner = ProgressOwner();
  // A mar megszerzett collection nem vesz el multiball alatt: soteten var,
  // majd a mod vege utan ugyanennek a tulajdonosnak (CO-OP-ban a csapatnak)
  // ujra felgyullad.
  const boolean collectionAvailable =
      (player >= 1 && player <= 4 && cncCollectionLit[owner] == HIGH &&
       multiball == 0);
  chongLightActiveSw = collectionAvailable;
  cheechLightActiveSw = collectionAvailable;

  if (SimDigitalRead(cncLetterC3rd) == HIGH) {
    Blinktimer();
    if (effect == LOW) {
      leds[LED_CNC_C1] = CRGB::Yellow;
    }
    if (ledState == LOW) {
      leds[LED_CNC_C1] = CRGB::Black;
    }
  }



  static const uint8_t cncPin[3]   = { 25, 15, 14 }; // C3rd, N, C1st
  static const uint8_t cncSound[3] = { 12, 13, 14 };
  static const uint8_t cncLed[3]   = { 18, 19, 20 };
  int* csw[3]                = { &cncswitch3, &cncswitch2, &cncswitch1 };
  boolean* chsw[3]           = { &cnchurryswitch3, &cnchurryswitch2, &cnchurryswitch1 };
  unsigned long* chtimer[3]  = { &cnchurryTimer3, &cnchurryTimer2, &cnchurryTimer1 };

  if (hurryUp == LOW) {
    // Normal mod
    for (uint8_t i = 0; i < 3; i++) {
      if (SimDigitalRead(cncPin[i]) == LOW && *csw[i] == 0) {
        *csw[i] = 1;
        wTrig.trackPlayPoly(cncSound[i]);
        Score(Scoring::CNC_LETTER_POINTS, Scoring::CNC_LETTER_BONUS);
        if (giftsw == 1) { giftsw = 0; Gift(); }
      }
    }
  }

  if (hurryUp == HIGH) {
    // HurryUp mod
    for (uint8_t i = 0; i < 3; i++) {
      if (SimDigitalRead(cncPin[i]) == LOW && *chsw[i] == 0) {
        *chsw[i] = 1;
        *chtimer[i] = millis();
        wTrig.trackPlayPoly(cncSound[i]);
        Score(Scoring::CNC_LETTER_POINTS, Scoring::CNC_LETTER_BONUS);
        TriggerHurryHit(HURRY_ZONE_CNC);
      }
    }
    for (uint8_t i = 0; i < 3; i++) {
      if (millis() - 350 > *chtimer[i]) {
        *chsw[i] = 0;
      }
    }
  }

  // Random gift: ha a sorsolt betu (== 2) talalodik el
  if (giftsw == 1) {
    for (uint8_t i = 0; i < 3; i++) {
      if (SimDigitalRead(cncPin[i]) == LOW && *csw[i] == 2) {
        *csw[i] = 1;
        wTrig.trackPlayPoly(cncSound[i]);
        wTrig.trackPlayPoly(TRK_CHEECHBEAUTY);
        wTrig.trackPlayPoly(TRK_SHOOTOUTUFO);
        Score(Scoring::GIFT_CNC_POINTS, Scoring::GIFT_CNC_BONUS);
        PlayGiftCollectEffect();
        delay(10);
        Serial.println("Point2");
        giftsw = 3;
      }
    }
  }

  // Betu-LED-ek
  if (effect == LOW) {
    for (uint8_t i = 0; i < 3; i++) {
      if (*csw[i] == 1) {
        leds[cncLed[i]] = CRGB::White;
      }
      if (*csw[i] == 0) {
        leds[cncLed[i]] = CRGB::Black;
      }
    }
    if (giftsw == 1) {
      for (uint8_t i = 0; i < 3; i++) {
        if (*csw[i] == 2) {
          leds[cncLed[i]] = (ledState == HIGH) ? CRGB::Green : CRGB::Yellow;
        }
      }
    }
  }


  if (cncswitch1 == 1 && cncswitch2 == 1 && cncswitch3 == 1 && cncoff == 0) {
    cnctimer = millis();
    cncoff = 1;
    Score(Scoring::CNC_COMPLETE_POINTS, Scoring::CNC_COMPLETE_BONUS);
    PlayBakedEffectOnce(21); // C&C Complete: megnyilik Cheech es Chong lovese
    cncCollectionLit[owner] = HIGH;
  }

  if (cncoff == 1) {
    if (millis() - 1000 < cnctimer) {
      Blinktimer();
      if (ledState == HIGH) {
        leds[LED_CNC_C1] = CRGB::Green; // C
        leds[LED_CNC_AMP] = CRGB::Green; // C
        leds[LED_CNC_C2] = CRGB::Green; // C
      }
      if (ledState == LOW) {
        leds[LED_CNC_C1] = CRGB::Yellow; // C
        leds[LED_CNC_AMP] = CRGB::Yellow; // C
        leds[LED_CNC_C2] = CRGB::Yellow; // C
      }


    }

    if (millis() - 1100 > cnctimer) {
      cncswitch1 = 0;
      cncswitch2 = 0;
      cncswitch3 = 0;
      cncoff = 0;
    }
  }
}

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End CnC Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////


/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Loop
/////////////////////////////////////////////////
/////////////////////////////////////////////////

// A nagyhid utan nyitva van-e meg a loop-ablak? Multiballhoz kotott, mert a
// kifizetes-tabla is multiball-szintre indexel.
boolean HighLoopComboArmed() {
  return (multiball != 0 && highLoopArmT != 0 &&
          millis() - highLoopArmT < HIGH_LOOP_COMBO_WINDOW_MS);
}

void Loopshoot() {
  if (SimDigitalRead(loopSwitchTop) == LOW && loopsw == LOW) {
    looptimer = millis();
    loopswt = millis();
    loopsw = HIGH;
    wTrig.trackPlayPoly(TRK_BANANA);
  }
  if (SimDigitalRead(loopSwitchSide) == LOW && loopSideLatched == LOW &&
      looptimer != 0 && millis() - looptimer < 1000UL) {
    loopSideLatched = HIGH;
    if (multiball != 0) {
      wTrig.trackPlayPoly(TRK_LOOP);
    }
    if (multiball == 5) {
      // Space Coke sajat fo jackpotja: minden ervenyes teljes loop kozvetlenul
      // a 200000-es Psychedelic Jackpotot adja, nem kell elotte nagyhid.
      const unsigned long spaceCokeJackpot =
          Scoring::HIGH_LOOP_COMBO_SCR[5];
      PlayJackpotFeedback(spaceCokeJackpot, 1);
      wTrig.trackPlayPoly(TRK_BLOB);
      ScoreJackpot(spaceCokeJackpot, Scoring::LOOP_JACKPOT_BONUS);
      multiloopsw = 0;
      highLoopArmT = 0;
    }
    else if (HighLoopComboArmed()) {
      // A nagyhid utani loop a sajat, multiball-szinthez kotott osszeget
      // fizeti. Ez KIVALTJA a sima loop-jackpotot ugyanazon a lovesen, hogy
      // ne fizessunk ketszer; a multiloopsw armozva marad egy kesobbi loopra.
      const unsigned long combo = Scoring::HIGH_LOOP_COMBO_SCR[multiball];
      PlayJackpotFeedback(combo, 1); // Loop - Jackpot
      wTrig.trackPlayPoly(TRK_BLOB);
      ScoreJackpot(combo, Scoring::LOOP_JACKPOT_BONUS);
      highLoopArmT = 0;
    }
    else {
      if (multiloopsw == 1) {
        PlayJackpotFeedback(Scoring::LOOP_JACKPOT_POINTS, 1); // Loop - Jackpot
      }
      wTrig.trackPlayPoly(TRK_BLOB);
      if (multiloopsw == 1) {
        ScoreJackpot(Scoring::LOOP_JACKPOT_POINTS, Scoring::LOOP_JACKPOT_BONUS);
      }
      else if (hurryUp == HIGH) {
        // Hurry Up alatt a loop fix 30000-et fizet (15000 duplazva), a hozza
        // tartozo sima pontozo videoval - jackpot-klip ide nem jar.
        Score(Scoring::HURRY_LOOP_POINTS, Scoring::LOOP_BONUS);
        wTrig.trackPlayPoly(TRK_MULTIBALL_EXPLOSION);
        PlayHurryCashoutVoice(30000UL);
        Serial.println("Point8");
        delay(20);
      }
      else {
        Score(Scoring::LOOP_POINTS, Scoring::LOOP_BONUS);
        PlayBakedEffectOnce(33); // Normal Loop Score
      }
      multiloopsw = 0;
    }
    loopswt = millis();
    loopsw = HIGH;
  }
  if (loopsw == HIGH && millis() - 100 > loopswt) {
    loopsw = LOW;
  }
  if (SimDigitalRead(loopSwitchSide) == HIGH) loopSideLatched = LOW;
  // A nagyhid utani 5 mp-es ablak sajat, feher-magenta villogast kap, hogy
  // meg lehessen kulonboztetni a sima loop-jackpot piros-sargajatol.
  if (HighLoopComboArmed()) {
    if (ledState == HIGH) {
      leds[LED_LEFT_LOOP_1] = CRGB::White;
      leds[LED_LEFT_LOOP_2] = CRGB::Magenta;
    }
    else {
      leds[LED_LEFT_LOOP_1] = CRGB::Magenta;
      leds[LED_LEFT_LOOP_2] = CRGB::White;
    }
  }
  else if (multiloopsw == 1) {
    if (ledState == HIGH) {
      leds[LED_LEFT_LOOP_1] = CRGB::Red; // Left loop
      leds[LED_LEFT_LOOP_2] = CRGB::Yellow; // Left loop
    }
    if (ledState == LOW) {
      leds[LED_LEFT_LOOP_1] = CRGB::Yellow; // Left loop
      leds[LED_LEFT_LOOP_2] = CRGB::Red; // Left loop
    }
  }
  else {
    leds[LED_LEFT_LOOP_1] = CRGB::Black; // Left loop
    leds[LED_LEFT_LOOP_2] = CRGB::Black; // Left loop
  }
}

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Loop Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////


/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Weed
/////////////////////////////////////////////////
/////////////////////////////////////////////////

void OnWeedCompleted() {
  // Mode-policy belepesi pont: ugyanaz a negy fizikai target, Quickben viszont
  // a bonyolult joint-lepcso helyett azonnal Feature Wheelt keszit elo.
  weedtimer = millis();
  weedoff = 1;
  weedQualified[ProgressOwner()] = HIGH;
  // A prezentacio CSAK multiballon kivul megy. Multiball alatt a negy
  // celpont par masodpercenkent ujra osszejon, es az effekt/bemondas/video
  // ismetlese idegesito - a bemondas ott ertelmetlen is, mert jointot
  // multiball alatt ugysem lehet sodorni (lasd RollJointLit).
  if (multiball == 0) {
    PlayBakedEffectOnce(5); // Weedblast: overlaykent kell lejatszani
    wTrig.trackPlayPoly(TRK_MULTIBALL_EXPLOSION); // 0129: egyszeri blast
    wTrig.trackPlayPoly(TRK_WEEDFULL); // 0072: Weed Full kiegeszito hang
    const uint8_t owner = ProgressOwner();
    boolean quickWheelReady = (runningGameMode == GAME_QUICK);
    boolean canChoosePartyShot = quickWheelReady ||
      (beerCredits[owner] > 0 && jointStack[owner] < 3);
    PlaySpeechRange(quickWheelReady
                      ? TRK_VO_UFO_FEATURE_WHEEL_A
                      : (canChoosePartyShot
                           ? TRK_VO_UFO_WEED_CHOOSE_A
                           : TRK_VO_UFO_WEED_NEED_BEER_A));
    Serial.println("Weed");
    if (hurryUp == LOW) {
      ufosw = 1;
      spinnersw = 1;
    }
    SendPartyEvent(quickWheelReady ? "QUICK_WHEEL_READY"
                                   : (canChoosePartyShot ? "CHOOSE" : "NEED_BEER"));
  }
  SendPartyState();
  delay(10);
}

void Weed() {
  static const uint8_t weedPin[4]   = { 11, 10, 9, 8 }; // d11, d10, d9, d8
  static const uint8_t weedSound[4] = { 5, 39, 40, 41 };
  static const uint8_t weedLed[4]   = { 29, 30, 31, 32 };
  int* wsw[4]                = { &weedswitch1, &weedswitch2, &weedswitch3, &weedswitch4 };
  boolean* whsw[4]           = { &weedhurryswitch1, &weedhurryswitch2, &weedhurryswitch3, &weedhurryswitch4 };
  unsigned long* whtimer[4]  = { &weedhurrytimer1, &weedhurrytimer2, &weedhurrytimer3, &weedhurrytimer4 };

  if (hurryUp == LOW) {
    // Normal mod
    for (uint8_t i = 0; i < 4; i++) {
      if (SimDigitalRead(weedPin[i]) == LOW && *wsw[i] == 0) {
        *wsw[i] = 1;
        Score(Scoring::WEED_LETTER_POINTS, Scoring::WEED_LETTER_BONUS);
        wTrig.trackPlayPoly(weedSound[i]);
        if (giftsw == 1) { giftsw = 0; Gift(); }
      }
    }
  }

  if (hurryUp == HIGH) {
    // HurryUp mod
    for (uint8_t i = 0; i < 4; i++) {
      if (SimDigitalRead(weedPin[i]) == LOW && *whsw[i] == 0) {
        *whsw[i] = 1;
        *whtimer[i] = millis();
        Score(Scoring::WEED_LETTER_POINTS, Scoring::WEED_LETTER_BONUS);
        wTrig.trackPlayPoly(weedSound[i]);
        TriggerHurryHit(HURRY_ZONE_WEED);
        if (giftsw == 1) { giftsw = 0; Gift(); }
      }
    }
    for (uint8_t i = 0; i < 4; i++) {
      if (millis() - 350 > *whtimer[i]) {
        *whsw[i] = 0;
      }
    }
  }

  // Random gift: ha a sorsolt weed-celpont (== 2) talalodik el
  if (giftsw == 1) {
    for (uint8_t i = 0; i < 4; i++) {
      if (SimDigitalRead(weedPin[i]) == LOW && *wsw[i] == 2) {
        *wsw[i] = 1;
        Score(Scoring::GIFT_OTHER_POINTS, Scoring::GIFT_OTHER_BONUS);
        PlayGiftCollectEffect();
        wTrig.trackPlayPoly(weedSound[i]);
        wTrig.trackPlayPoly(TRK_CHEECHBEAUTY);
        wTrig.trackPlayPoly(TRK_SHOOTOUTUFO);
        Serial.println("Point2");
        giftsw = 3;
      }
    }
  }

  // Celpont-LED-ek
  if (effect == LOW) {
    for (uint8_t i = 0; i < 4; i++) {
      if (*wsw[i] == 1) {
        leds[weedLed[i]] = CRGB::White;
      }
      if (*wsw[i] == 0) {
        leds[weedLed[i]] = CRGB::Black;
      }
    }
    if (giftsw == 1) {
      for (uint8_t i = 0; i < 4; i++) {
        if (*wsw[i] == 2) {
          leds[weedLed[i]] = (ledState == HIGH) ? CRGB::Green : CRGB::Yellow;
        }
      }
    }
  }

  // WEED kigyujtve -> UFO + multiball-mero elesites es hang. Szandekosan
  // NEM ad ball save-et; azt csak az UFO/VUK kidobas es a multiball indokolja.
  if (*wsw[0] == 1 && *wsw[1] == 1 && *wsw[2] == 1 && *wsw[3] == 1 && weedoff == 0) {
    OnWeedCompleted();
  }

  if (weedoff == 1) {
    if (multiball == 0 && hurryUp == LOW) {
      SetupBlackAndGreenStripedPalette();
      currentBlending = NOBLEND;
    }

    if (millis() - 1000 < weedtimer) {
      Blinktimer();
      for (uint8_t i = 0; i < 4; i++) {
        leds[weedLed[i]] = (ledState == HIGH) ? CRGB::Green : CRGB::Yellow;
      }
    }

    if (millis() - 1100 > weedtimer) {
      weedswitch1 = 0;
      weedswitch2 = 0;
      weedswitch3 = 0;
      weedswitch4 = 0;
      weedoff = 0;
      Score(Scoring::WEED_COMPLETE_POINTS[multiball], Scoring::WEED_COMPLETE_BONUS);
    }
  }
}
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Weed Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////


/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Fishtank
/////////////////////////////////////////////////
/////////////////////////////////////////////////

void Fishtank() {
  const uint8_t owner = ProgressOwner();
  static const uint8_t fishPin[2]   = { 16, 17 }; // fishTankSwitch1, 2
  static const uint8_t fishSound[2] = { TRK_PING, TRK_BEER };
  static const uint8_t fishLed[2]   = { LED_FISH, LED_TANK };
  int* fstate[2] = { &fishTankLightState1, &fishTankLightState2 };

  // Talalat (normal / hurryUp)
  for (uint8_t i = 0; i < 2; i++) {
    if (SimDigitalRead(fishPin[i]) == LOW && *fstate[i] == 0) {
      *fstate[i] = 1;
      Score(Scoring::FISHTANK_TARGET_POINTS, Scoring::FISHTANK_TARGET_BONUS);
      wTrig.trackPlayPoly(fishSound[i]);
      TriggerHurryHit(HURRY_ZONE_FISHTANK);
      if (giftsw == 1) { giftsw = 0; Gift(); }
    }
  }

  // Random gift
  if (giftsw == 1) {
    for (uint8_t i = 0; i < 2; i++) {
      if (SimDigitalRead(fishPin[i]) == LOW && *fstate[i] == 2) {
        *fstate[i] = 1;
        Score(Scoring::GIFT_OTHER_POINTS, Scoring::GIFT_OTHER_BONUS);
        PlayGiftCollectEffect();
        wTrig.trackPlayPoly(fishSound[i]);
        wTrig.trackPlayPoly(TRK_CHEECHBEAUTY);
        wTrig.trackPlayPoly(TRK_SHOOTOUTUFO);
        Serial.println("Point2");
        giftsw = 3;
      }
    }
  }

  // LED-ek
  if (effect == LOW) {
    for (uint8_t i = 0; i < 2; i++) {
      if (*fstate[i] == 1) {
        leds[fishLed[i]] = CRGB::White;
      }
      if (*fstate[i] == 0) {
        leds[fishLed[i]] = CRGB::Black;
      }
    }
    if (giftsw == 1) {
      for (uint8_t i = 0; i < 2; i++) {
        if (*fstate[i] == 2) {
          leds[fishLed[i]] = (ledState == HIGH) ? CRGB::Green : CRGB::Yellow;
        }
      }
    }
  }

  // Mind a ket celpont -> egy betarazhato sor. Maximum harom tarolhato,
  // golyok es jatekosvaltasok kozott is megmarad.
  if (fishTankLightState1 == 1 && fishTankLightState2 == 1 && fishoff == 0) {
    fishtimer = millis();
    fishoff = 1;
    Score(Scoring::FISHTANK_PAIR_POINTS, Scoring::FISHTANK_PAIR_BONUS);
    // HurryUp alatt a Fish Tank csak pontot ad: a sor-gyujtes ilyenkor
    // inaktiv, ugyanugy, ahogy a CnC ag is kulon HurryUp-modot fut.
    if (hurryUp == LOW) {
      if (beerCredits[owner] < 3) {
        beerCredits[owner]++;
        PlaySpeechRange(TRK_VO_CHONG_BEER_COLLECTED_A);
        // A harmadik sor a keszlet teteje - az kap sajat csucspontot (ID27),
        // az elso ketto marad a rovid Fishtank overlayen.
        PlayBakedEffectOnce(beerCredits[owner] >= 3 ? 27 : 18);
        Serial.print("Beer");
        Serial.println(beerCredits[owner]);
        SendPartyEvent("BEER");
        SendPartyState();
      }
      else {
        PlaySpeechRange(TRK_VO_UFO_BEER_FULL_A);
        SendPartyEvent("BEER_FULL");
      }
    }
  }

  if (fishoff == 1) {
    if (millis() - 1000 < fishtimer) {
      Blinktimer();
      for (uint8_t i = 0; i < 2; i++) {
        leds[fishLed[i]] = (ledState == HIGH) ? CRGB::Green : CRGB::Yellow;
      }
    }
    if (millis() - 1100 > fishtimer) {
      fishTankLightState1 = 0;
      fishTankLightState2 = 0;
      fishoff = 0;
    }
  }

  if (effect == LOW) {
    if (beerCredits[owner] == 0) leds[LED_FISHTANK_AMBIENT] = CRGB::Black;
    if (beerCredits[owner] == 1) leds[LED_FISHTANK_AMBIENT] = CRGB(0, 0, 96);
    if (beerCredits[owner] == 2) leds[LED_FISHTANK_AMBIENT] = CRGB::Blue;
    if (beerCredits[owner] >= 3) leds[LED_FISHTANK_AMBIENT] = CRGB::Cyan;
  }
}
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Fishtank Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////

/////////////////////////////////////////////////
//// Gift-fazis futofeny
/////////////////////////////////////////////////
// Amig a gift aktiv (giftsw == 1) es nincs eppen nagy effekt, ket sarga,
// halvanyulo fenycsova fut ki a weed kozepetol - balra a CnC fele, jobbra
// a Fishtank fele. 1 mp sopres, majd 2 mp sotetseg (3 mp-es ciklus).
// CSAK inaktiv (fekete) postra rajzol, igy a zolden villogo gift-postot
// (es a mar meglott feher postokat) sosem irja felul.
// FONTOS: a subsystem-kijelzok (Weed/CnC/Fishtank) UTAN kell hivni a loopban!
void GiftRunlight() {
  if (giftsw != 1 || effect != LOW) {
    return;
  }
  unsigned long t = millis() % 3000;
  if (t >= 1000) {
    return; // 2 mp sotetseg (a postok feketen maradnak)
  }

  static const uint8_t trail1[] = { LED_WEED_E1, LED_WEED_W, LED_CNC_C1, LED_CNC_AMP, LED_CNC_C2 };
  static const uint8_t trail2[] = { LED_WEED_E2, LED_WEED_D, LED_FISH, LED_TANK };
  const uint8_t TAIL = 4; // csova-hossz LED-ben

  for (uint8_t pass = 0; pass < 2; pass++) {
    const uint8_t* trail = (pass == 0) ? trail1 : trail2;
    uint8_t n = (pass == 0) ? sizeof(trail1) : sizeof(trail2);
    // fejpozicio *16 fixpontban, 1000 ms alatt 0 -> (n+TAIL)
    long head16 = (long)t * (n + TAIL) * 16 / 1000;
    for (uint8_t i = 0; i < n; i++) {
      long d16 = head16 - (long)i * 16; // tavolsag a fejtol, *16
      if (d16 >= 0 && d16 < (long)TAIL * 16) {
        uint8_t bri = 255 - (uint8_t)(d16 * 255 / (TAIL * 16)); // fejnel fenyes
        if (leds[trail[i]] == CRGB::Black) { // csak inaktiv post
          leds[trail[i]] = CHSV(HUE_YELLOW, 255, bri);
        }
      }
    }
  }
}



/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// DAVE
/////////////////////////////////////////////////
/////////////////////////////////////////////////

void ObserveDaveOutlane(boolean closed, boolean* wasClosed, unsigned long* lastClosedAt, unsigned long now) {
  if (closed) {
    if (!*wasClosed) QueueDaveSave(now);
    *wasClosed = HIGH;
    *lastClosedAt = now;
  } else if (now - *lastClosedAt >= SHOOTER_SWITCH_DEBOUNCE_MS) {
    *wasClosed = LOW;
  }
}

void Dave_switch() {
  const unsigned long now = millis();
  const boolean dClosed = SimDigitalRead(daveLaneSwitchD) == LOW;
  const boolean eClosed = SimDigitalRead(daveLaneSwitchE) == LOW;
  ObserveDaveOutlane(dClosed, &daveOutlaneDClosed, &daveOutlaneDLastClosedAt, now);
  ObserveDaveOutlane(eClosed, &daveOutlaneEClosed, &daveOutlaneELastClosedAt, now);

  if (dClosed && sltimesw == LOW) {
    wTrig.trackPlayPoly(TRK_DAVE);
    davearr[1] = 1;
    sltimesw = HIGH;
    sltimer = millis();
  }
  if (SimDigitalRead(daveLaneSwitchA) == LOW && sltimesw == LOW) {
    wTrig.trackPlayPoly(TRK_DAVE);
    davearr[2] = 1;
    sltimesw = HIGH;
    sltimer = millis();
  }
  if (SimDigitalRead(daveLaneSwitchV) == LOW && sltimesw == LOW) {
    wTrig.trackPlayPoly(TRK_DAVE);
    davearr[3] = 1;
    sltimesw = HIGH;
    sltimer = millis();
  }
  if (eClosed && sltimesw == LOW) {
    wTrig.trackPlayPoly(TRK_DAVE);
    davearr[4] = 1;
    sltimesw = HIGH;
    sltimer = millis();
  }

  if (millis() - 1000 > sltimer) {
    sltimesw = LOW;
  }


  if (effect == LOW) {
    if (davearr[1] == 1) {
      leds[LED_DAVE_D] = CRGB::White; // D
    }
    if (davearr[2] == 1) {
      leds[LED_DAVE_A] = CRGB::White; // A
    }
    if (davearr[3] == 1) {
      leds[LED_DAVE_V] = CRGB::White; // D
    }
    if (davearr[4] == 1) {
      leds[LED_DAVE_E] = CRGB::White; // D
    }
    if (davearr[1] == 0) {
      leds[LED_DAVE_D] = CRGB::Black; // D
    }
    if (davearr[2] == 0) {
      leds[LED_DAVE_A] = CRGB::Black; // A
    }
    if (davearr[3] == 0) {
      leds[LED_DAVE_V] = CRGB::Black; // D
    }
    if (davearr[4] == 0) {
      leds[LED_DAVE_E] = CRGB::Black; // D
    }
  }

  // Shift left
  if (slltimesw == LOW && SimDigitalRead(leftFlipperButton) == LOW) {
    slltimesw = HIGH;
    slltimer = millis();
    davearr[0] = davearr[1];
    davearr[1] = davearr[2];
    davearr[2] = davearr[3];
    davearr[3] = davearr[4];
    davearr[4] = davearr[0];
  }


  if (millis() - 200 > slltimer && SimDigitalRead(leftFlipperButton) == HIGH) {
    slltimesw = LOW;
  }



  // Shift Right
  if (slrtimesw == LOW && SimDigitalRead(rightflipperButton) == LOW) {
    slrtimesw = HIGH;
    slrtimer = millis();
    davearr[5] = davearr[4];
    davearr[4] = davearr[3];
    davearr[3] = davearr[2];
    davearr[2] = davearr[1];
    davearr[1] = davearr[5];

  }

  if (millis() - 200 > slrtimer && SimDigitalRead(rightflipperButton) == HIGH) {
    slrtimesw = LOW;
  }




  if (daveoff == 0 && davearr[1] == 1 && davearr[2] == 1 && davearr[3] == 1 && davearr[4] == 1) {
    daveoff = 1;
    davetimer = millis();
    EnsureBallSave(DAVE_BALL_SAVE_MS);
    PlayBakedEffectOnce(22); // DAVE Ball Save Lit: 10 mp vedelem, ezt mutassuk is
  }

  if (daveoff == 1) {
    if (millis() - 1000 < davetimer) {
      Blinktimer();
      if (ledState == HIGH) {
        leds[LED_DAVE_D] = CRGB::White; // D
        leds[LED_DAVE_A] = CRGB::White; // A
        leds[LED_DAVE_V] = CRGB::White; // D
        leds[LED_DAVE_E] = CRGB::White; // D
      }
      if (ledState == LOW) {
        leds[LED_DAVE_D] = CRGB::Black; // D
        leds[LED_DAVE_A] = CRGB::Black; // A
        leds[LED_DAVE_V] = CRGB::Black; // D
        leds[LED_DAVE_E] = CRGB::Black; // D
      }

    }

    if (millis() - 1000 > davetimer) {
      davearr[1] = 0;
      davearr[2] = 0;
      davearr[3] = 0;
      davearr[4] = 0;
      daveoff = 0;
      wTrig.trackPlayPoly(TRK_DAVENOTHERE);
    }
  }

}
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End DAVE Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////


/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Gate
/////////////////////////////////////////////////
/////////////////////////////////////////////////
void Gate() {
  static const uint8_t gatePin[3] = { 45, 44, 40 }; // gateSwitch1, 2, 3
  boolean* gateamb[3] = { &gateamb1, &gateamb2, &gateamb3 };

  for (uint8_t i = 0; i < 3; i++) {
    if (SimDigitalRead(gatePin[i]) == LOW && gatetimesw == 0) {
      uint8_t g = i + 1; // gatearr-index (1..3)
      wTrig.trackPlayPoly(TRK_KVAKK);
      Score(Scoring::GATE_POINTS, Scoring::GATE_BONUS);
      if (gatearr[g] == 2) { // megjelolt kapu -> drift-pont
        Score(Scoring::DRIFT_POINTS, Scoring::DRIFT_BONUS);
        wTrig.trackPlayPoly(TRK_CHEECHYEAH);
        wTrig.trackPlayPoly(TRK_WEEDFULL);
        Serial.println("Drift");
        PlayBakedEffectOnce(23); // Drift
        delay(20);
      }
      // ha barmelyik MASIK kapu meg van jelolve (==2), toroljuk mind a kettot
      uint8_t o1 = (g == 1) ? 2 : 1;
      uint8_t o2 = (g == 3) ? 2 : 3;
      if (gatearr[o1] == 2 || gatearr[o2] == 2) {
        gatearr[o1] = 0;
        gatearr[o2] = 0;
      }
      gatearr[g] = 1;
      gatetimesw = 1;
      gatetimer = millis();
      *gateamb[i] = HIGH;
      gateambtimer = millis();
    }
  }

  if (millis() - 1000 > gatetimer) {
    gatetimesw = 0;
    gateamb1 = LOW;
    gateamb2 = LOW;
    gateamb3 = LOW;

  }

  // Gateamb
  if (effect == LOW) {
    if (gateamb1 == HIGH ) {
      leds[LED_GATE21_AMBIENT] = CRGB::Orange; // D
      leds[LED_GATE1_AMBIENT] = CRGB::Orange; // D
    }
    else if (millis() - 1000 > gateambtimer) {
      leds[LED_GATE21_AMBIENT] = CRGB::Green; // D
      leds[LED_GATE1_AMBIENT] = CRGB::Green; // D
    }
    if (gateamb2 == HIGH ) {
      leds[LED_GATE21_AMBIENT] = CRGB::Orange; // D
      leds[LED_GATE32_AMBIENT] = CRGB::Orange; // D
    }
    else if (millis() - 1000 > gateambtimer) {
      leds[LED_GATE21_AMBIENT] = CRGB::Green; // D
      leds[LED_GATE32_AMBIENT] = CRGB::Green; // D
    }
    if (gateamb3 == HIGH ) {
      leds[LED_GATE32_AMBIENT] = CRGB::Orange; // D
      leds[LED_GATE3_AMBIENT] = CRGB::Orange; // D
    }
    else if (millis() - 1000 > gateambtimer) {
      leds[LED_GATE32_AMBIENT] = CRGB::Green; // D
      leds[LED_GATE3_AMBIENT] = CRGB::Green; // D
    }
  }

  if (effect == LOW) {
    static const uint8_t gateLed[3] = { LED_GATE1, LED_GATE2, LED_GATE3 };
    for (uint8_t i = 0; i < 3; i++) {
      uint8_t g = i + 1;
      if (gatearr[g] == 1) { leds[gateLed[i]] = CRGB::White; }
      if (gatearr[g] == 2) { leds[gateLed[i]] = CRGB::Orange; }
      if (gatearr[g] == 0) { leds[gateLed[i]] = CRGB::Black; }
    }
  }

  if (gateoffsw == 0 && gatearr[1] == 1 && gatearr[2] == 1 && gatearr[3] == 1) {
    gateofftimer = millis();
    gateoffsw = 1;
    bonusx ++;
    PlayBakedEffectOnce(26); // Bonus X Level Up
  }

  if (gateoffsw == 1 && millis() - 1000 < gateofftimer) {
    Blinktimer();
    if (ledState == LOW) {
      leds[LED_GATE1] = CRGB::Black; // D
      leds[LED_GATE2] = CRGB::Black; // A
      leds[LED_GATE3] = CRGB::Black; // D
    }
    if (ledState == HIGH) {
      leds[LED_GATE1] = CRGB::Red; // D
      leds[LED_GATE2] = CRGB::Red; // A
      leds[LED_GATE3] = CRGB::Red; // D
    }

  }




  if (gateoffsw == 1 && millis() - 1000 > gateofftimer) {

    leds[LED_GATE1] = CRGB::Black; // D
    leds[LED_GATE2] = CRGB::Black; // A
    leds[LED_GATE3] = CRGB::Black; // D
    gatearr[1] = 0;
    gatearr[2] = 0;
    gatearr[3] = 0;
    wTrig.trackPlayPoly(TRK_CHINGA);
    gateoffsw = 0;

  }

  // SHIFT LEFT
  if (gsltimesw == 0 && SimDigitalRead(leftFlipperButton) == LOW) {
    gsltimesw = 1;
    gsltimer = millis();
    gatearr[0] = gatearr[1];
    gatearr[1] = gatearr[2];
    gatearr[2] = gatearr[3];
    gatearr[3] = gatearr[0];
  }
  if (millis() - 200 > gsltimer && SimDigitalRead(leftFlipperButton) == HIGH) {
    gsltimesw = 0;
  }



  // SHIFT RIGHT
  if (gsrtimesw == 0 && SimDigitalRead(rightflipperButton) == LOW) {
    gsrtimesw = 1;
    gsrtimer = millis();
    gatearr[4] = gatearr[3];
    gatearr[3] = gatearr[2];
    gatearr[2] = gatearr[1];
    gatearr[1] = gatearr[4];
  }
  if (millis() - 200 > gsrtimer && SimDigitalRead(rightflipperButton) == HIGH) {
    gsrtimesw = 0;
  }

}
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Gate Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// POPs
/////////////////////////////////////////////////
/////////////////////////////////////////////////

void Pops() {
  // A harom pop bumper azonos logikaja egy ciklusban. A globalis
  // valtozokat NEM valtjuk ki - lokalis mutato-tombokkel hivatkozunk
  // rajuk, igy a refaktor a fuggvenyen belul marad.
  const uint8_t popSwitch[3] = { (uint8_t)pop1Switch, (uint8_t)pop2Switch, (uint8_t)pop3Switch };
  const uint8_t popCoil[3]   = { (uint8_t)pop1Coil,   (uint8_t)pop2Coil,   (uint8_t)pop3Coil };
  const uint8_t popLed[3]    = { 64, 65, 66 };
  boolean* popLogic[3]       = { &pop1LogicBool, &pop2LogicBool, &pop3LogicBool };
  boolean* popSw[3]          = { &popsw1, &popsw2, &popsw3 };
  unsigned long* popTimer[3] = { &poptimer1, &poptimer2, &poptimer3 };

  for (uint8_t i = 0; i < 3; i++) {
    if (SimDigitalRead(popSwitch[i]) == LOW && *popLogic[i] == LOW) {
      Score(Scoring::POP_POINTS, Scoring::POP_BONUS);
      const unsigned long now = millis();
      // Kozos cooldown a harom bumperre: egy megvadult kapcsolo sem tudja
      // telepumpalni a WAV Trigger osszes polifon csatornajat.
      if (popSoundTimer == 0 || now - popSoundTimer >= POP_SOUND_COOLDOWN_MS) {
        wTrig.trackPlayPoly(TRK_PUNCH);
        popSoundTimer = now;
      }
      *popSw[i] = HIGH;
      *popLogic[i] = HIGH;
      *popTimer[i] = millis();
      ufoInactivesw = 1;
      ufoInactiveTimer = millis();
      ballHandlerSkip = 1;
      ballHandlerSkipTimer = millis();
    }

    if (*popLogic[i] == HIGH && millis() - 50 < *popTimer[i]) {
      WritePlayfieldCoil(popCoil[i], HIGH);
    }
    else {
      WritePlayfieldCoil(popCoil[i], LOW);
    }

    if (SimDigitalRead(popSwitch[i]) == HIGH && millis() - 100 > *popTimer[i]) {
      *popLogic[i] = LOW;
    }
  }

  // Lights (villogas talalat utan ~1 mp-ig, aztan alap kek)
  if (effect == LOW) {
    for (uint8_t i = 0; i < 3; i++) {
      if (*popSw[i] == HIGH && millis() - 1000 < *popTimer[i]) {
        leds[popLed[i]] = (ledState == HIGH) ? CRGB::Red : CRGB::Blue;
      }
      else {
        *popSw[i] = LOW;
        leds[popLed[i]] = CRGB::Blue;
      }
    }
  }
}

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End POPs Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// BonusX
/////////////////////////////////////////////////
/////////////////////////////////////////////////

void BonusXLed() {
  if (bonusx == 0) {
    leds[LED_BONUS_X8] = CRGB::Black; // x8
    leds[LED_BONUS_X6] = CRGB::Black; // x6
    leds[LED_BONUS_X4] = CRGB::Black; // x4
    leds[LED_BONUS_X2] = CRGB::Black; // x2
  }
  // Uj bonusx-szint elerese -> egyszeri hang + "BonusN" trigger.
  // (A lentebbi kijelzo-blokkok szandekosan valtozatlanok: tobb szint-sw
  //  egyszerre aktiv lehet, egymast feluliro LED-mintakkal.)
  boolean* bxsw[4]           = { &bonusx1sw, &bonusx2sw, &bonusx3sw, &bonusx4sw };
  unsigned long* bxtimer[4]  = { &bonusxtimer1, &bonusxtimer2, &bonusxtimer3, &bonusxtimer4 };
  if (bonusx >= 1 && bonusx <= 4 && *bxsw[bonusx - 1] == 0) {
    *bxsw[bonusx - 1] = 1;
    *bxtimer[bonusx - 1] = millis();
    wTrig.trackPlayPoly(TRK_GATESUCCESS);
    Serial.print("Bonus");
    Serial.println(bonusx); // Bonus1..Bonus4
    delay(20);
  }
  if (bonusx > 4) {
    bonusx = 4;
  }




  if (bonusx1sw == 1 && millis() - 1000 < bonusxtimer1) {
    Blinktimer();
    if (ledState == HIGH) {
      leds[LED_BONUS_X8] = CRGB::Black; // x8
      leds[LED_BONUS_X6] = CRGB::Black; // x6
      leds[LED_BONUS_X4] = CRGB::Black; // x4
      leds[LED_BONUS_X2] = CRGB::White; // x2
    }
    if (ledState == LOW) {
      leds[LED_BONUS_X8] = CRGB::Black; // x8
      leds[LED_BONUS_X6] = CRGB::Black; // x6
      leds[LED_BONUS_X4] = CRGB::Black; // x4
      leds[LED_BONUS_X2] = CRGB::Black; // x2
    }

  }
  if (effect == LOW) {
    if (bonusx1sw == 1 && millis() - 1000 > bonusxtimer1) {
      leds[LED_BONUS_X8] = CRGB::Black; // x8
      leds[LED_BONUS_X6] = CRGB::Black; // x6
      leds[LED_BONUS_X4] = CRGB::Black; // x4
      leds[LED_BONUS_X2] = CRGB::White; // x2
    }
  }


  if (bonusx2sw == 1 && millis() - 1000 < bonusxtimer2) {
    Blinktimer();
    if (ledState == HIGH) {
      leds[LED_BONUS_X8] = CRGB::Black; // x8
      leds[LED_BONUS_X6] = CRGB::Black; // x6
      leds[LED_BONUS_X4] = CRGB::White; // x4
      leds[LED_BONUS_X2] = CRGB::White; // x2
    }
    if (ledState == LOW) {
      leds[LED_BONUS_X8] = CRGB::Black; // x8
      leds[LED_BONUS_X6] = CRGB::Black; // x6
      leds[LED_BONUS_X4] = CRGB::Black; // x4
      leds[LED_BONUS_X2] = CRGB::Black; // x2
    }

  }
  if (effect == LOW) {
    if (bonusx2sw == 1 && millis() - 1000 > bonusxtimer2) {
      leds[LED_BONUS_X8] = CRGB::Black; // x8
      leds[LED_BONUS_X6] = CRGB::Black; // x6
      leds[LED_BONUS_X4] = CRGB::White; // x4
      leds[LED_BONUS_X2] = CRGB::White; // x2
    }
  }

  if (bonusx3sw == 1 && millis() - 1000 < bonusxtimer3) {
    Blinktimer();
    if (ledState == HIGH) {
      leds[LED_BONUS_X8] = CRGB::Black; // x8
      leds[LED_BONUS_X6] = CRGB::White; // x6
      leds[LED_BONUS_X4] = CRGB::White; // x4
      leds[LED_BONUS_X2] = CRGB::White; // x2
    }
    if (ledState == LOW) {
      leds[LED_BONUS_X8] = CRGB::Black; // x8
      leds[LED_BONUS_X6] = CRGB::Black; // x6
      leds[LED_BONUS_X4] = CRGB::Black; // x4
      leds[LED_BONUS_X2] = CRGB::Black; // x2
    }

  }

  if (effect == LOW) {
    if (bonusx3sw == 1 && millis() - 1000 > bonusxtimer3) {
      leds[LED_BONUS_X8] = CRGB::Black; // x8
      leds[LED_BONUS_X6] = CRGB::White; // x6
      leds[LED_BONUS_X4] = CRGB::White; // x4
      leds[LED_BONUS_X2] = CRGB::White; // x2
    }
  }

  if (bonusx4sw == 1 && millis() - 1000 < bonusxtimer4) {
    Blinktimer();
    if (ledState == HIGH) {
      leds[LED_BONUS_X8] = CRGB::White; // x8
      leds[LED_BONUS_X6] = CRGB::White; // x6
      leds[LED_BONUS_X4] = CRGB::White; // x4
      leds[LED_BONUS_X2] = CRGB::White; // x2
    }
    if (ledState == LOW) {
      leds[LED_BONUS_X8] = CRGB::Black; // x8
      leds[LED_BONUS_X6] = CRGB::Black; // x6
      leds[LED_BONUS_X4] = CRGB::Black; // x4
      leds[LED_BONUS_X2] = CRGB::Black; // x2
    }

  }

  if (effect == LOW) {
    if (bonusx4sw == 1 && millis() - 1000 > bonusxtimer4) {
      leds[LED_BONUS_X8] = CRGB::White; // x8
      leds[LED_BONUS_X6] = CRGB::White; // x6
      leds[LED_BONUS_X4] = CRGB::White; // x4
      leds[LED_BONUS_X2] = CRGB::White; // x2
    }
  }

}
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End BonusX Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////


/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Weedspinner
/////////////////////////////////////////////////
/////////////////////////////////////////////////

boolean StartWeedMultiball(uint8_t level, uint8_t context) {
  if (level > 3 || context > WEED_MB_FROM_CHALLENGE) return false;
  const uint8_t lvl = level;
  static const unsigned long  mbScr[4]   = { 10000, 20000, 30000, 40000 };
  static const unsigned long  mbBns[4]   = {   500,  1000,  1500,  2000 };
  static const uint8_t        mbLoop[4]  = {
    TRK_MUS_STRAWBERRY2, TRK_MUS_ROCKFIGHT,
    TRK_MUS_THAI_STICK, TRK_MUS_LABRADOR
  };
  static const uint16_t       mbVoice[4] = {
    TRK_VO_MULTIBALL_ACAPULCO_A,
    TRK_VO_MULTIBALL_MICHOACAN_A,
    TRK_VO_MULTIBALL_THAISTICK_A,
    TRK_VO_MULTIBALL_LABRADOR_A
  };
  static const uint8_t mbLightEffect[4] = { 40, 20, 20, 41 };

  if (context == WEED_MB_FROM_QUALIFICATION) {
    const uint8_t owner = ProgressOwner();
    weedmeter[owner] = 180;
    weedm[owner] = lvl + 1;
    Score(mbScr[lvl], mbBns[lvl]);
  }

  if (context != WEED_MB_FROM_CHALLENGE) {
    BIP = lvl + 2;
    Serial.print("Multiball");
    Serial.println(lvl + 1); // Multiball1..Multiball4
  }
  delay(20);
  multiball = lvl + 1;
  StartMultiballBallSave();
  ufosw = 0;
  PlayBakedEffectOnce(mbLightEffect[lvl]);
  wTrig.trackPause(TRK_THEME);
  wTrig.trackLoop(mbLoop[lvl], 1);
  wTrig.trackPlayPoly(mbLoop[lvl]);
  wTrig.trackPlayPoly(TRK_MULTIBALL_EXPLOSION);
  PlaySpeechRange(mbVoice[lvl]);
  spinnersw = 2;
  multiloopsw = 1;
  BrdgLowActive = HIGH;
  BrdgHighActive = HIGH;
  return true;
}

uint8_t SpinnerMeterDecrement(uint8_t level) {
  if (level > 3) return 0;
  // Balancing-parameterek. 180-as teljes meron Quickben rendre 4/5/6/8,
  // Standard/Co-opban 8/12/18/23 fordulat kell a 2/3/4/5-ball modokhoz.
  static const uint8_t standardDecrement[4] PROGMEM = { 25, 15, 10, 8 };
  static const uint8_t quickDecrement[4] PROGMEM = { 45, 36, 30, 25 };
  const uint8_t* table = (runningGameMode == GAME_QUICK)
                           ? quickDecrement : standardDecrement;
  return pgm_read_byte(table + level);
}

void Weedspinner() {
  const uint8_t progressOwner = ProgressOwner();
  if (weedspsw == 0 && SimDigitalRead(spinnerSwitch) == LOW) {
    weedspsw = 1;
    if (multiball != 0) {
      Score(Scoring::MULTIBALL_SPINNER_POINTS,
            Scoring::MULTIBALL_SPINNER_BONUS);
    }
    else {
      Score(Scoring::SPINNER_POINTS, Scoring::SPINNER_BONUS);
    }
    wTrig.trackPlayPoly(TRK_PLUMB);
    if (spinnersw == 1) {
      // Az elso spinnerfordulat valasztja ki a GET HIGH agat. Az aktualis
      // WEED qualification elfogy, a spinner viszont a golyo/multiball
      // vegeig aktiv marad. Egy korabbi joint UFO-cashoutja nem veszik el.
      if (weedQualified[progressOwner] == HIGH) {
        if (runningGameMode != GAME_QUICK) {
          weedQualified[progressOwner] = LOW;
        }
        // A spinner elhasznalta a WEED-et. Egy magaban maradt joint nem
        // aktivalhatja az UFO-t; a teljes tier-logika dontse el az allapotot.
        ufosw = (CurrentUfoPartyTier() != UFO_PARTY_NONE) ? 1 : 0;
        PlaySpeechRange(TRK_VO_UFO_SPINNER_SHOOT_A);
        SendPartyEvent("SPINNER");
        SendPartyState();
      }
      weedtableindicator = HIGH;
      weedtableindicatortimer = millis();

      // A 4 multiball-szint (weedm 0->1->2->3->4) kozos logikaja. Szintenkent
      // csak a mero-levonas, a pontszam es a hangok kulonboznek -> tablak.
      int lvl = weedm[progressOwner];
      if (lvl >= 0 && lvl <= 3) {
        weedmeter[progressOwner] = weedmeter[progressOwner] -
                                   SpinnerMeterDecrement((uint8_t)lvl);
        if (weedmeter[progressOwner] <= 0) {
          StartWeedMultiball((uint8_t)lvl, WEED_MB_FROM_QUALIFICATION);
        }
      }

      weedmetersend();
      if (cigar < 250) {
        cigar = cigar + 10;
        cigartime = millis();
      }

    }
  }
  if (weedspsw == 1 && SimDigitalRead(spinnerSwitch) == HIGH) {
    weedspsw = 0;
  }
  if (spinnersw == 1) {
    Blinktimer();
    if (ledState ==  HIGH) {
      leds[LED_GET_HIGH_1] = CRGB::Green; // Get High
      leds[LED_GET_HIGH_2] = CRGB::Orange; // Get high
    }
    if (ledState ==  LOW) {
      leds[LED_GET_HIGH_1] = CRGB::Orange; // Get High
      leds[LED_GET_HIGH_2] = CRGB::Green; // Get high
    }
  }

  if (spinnersw == 2) {
    Blinktimer();
    if (ledState ==  HIGH) {
      leds[LED_GET_HIGH_1] = CRGB::Red; // Get High
      leds[LED_GET_HIGH_2] = CRGB::Black; // Get high
    }
    if (ledState ==  LOW) {
      leds[LED_GET_HIGH_1] = CRGB::Black; // Get High
      leds[LED_GET_HIGH_2] = CRGB::Pink; // Get high
    }
  }

  if (spinnersw == 0) {
    leds[LED_GET_HIGH_1] = CRGB::Black; // Get High
    leds[LED_GET_HIGH_2] = CRGB::Black; // Get high
  }

  if (cigar > 0 && cigarState == HIGH && cigartime + 1000 < millis()) {
    cigar = cigar - 5;
  }
  analogWrite(a8, cigar);

  if (weedtableindicator == HIGH && millis() - 1000 < weedtableindicatortimer) {
    if (ledState == HIGH) {
      leds[LED_HIGHTABLE_FLASHER] = CRGB::Red; // Hightable flasher

    }
    else {
      leds[LED_HIGHTABLE_FLASHER] = CRGB::Green; // Hightable flasher

    }
  }
  else {
    leds[LED_HIGHTABLE_FLASHER] = CRGB::Gray; // Hightable flasher

  }

  // Weed-mero kijelzo: progressziv zold kitoltes a szinttel. A vilagitas
  // sorrendje: Acapulco(59), Michoakan(60), Thai(63), Labrador(62) - az elso
  // weedm[progressOwner] darab zold, a tobbi szurke.
  static const uint8_t weedMeterLeds[4] = {
    LED_ACAPULCO, LED_MICHOAKAN, LED_THAI, LED_LABRADOR
  };
  for (uint8_t i = 0; i < 4; i++) {
    leds[weedMeterLeds[i]] = (i < weedm[progressOwner]) ? CRGB::Green : CRGB::Gray;
  }


}
boolean weedMeterPending = LOW;
uint8_t weedMeterValue = 180;
uint8_t weedMeterAttempts = 0;
unsigned long weedMeterLastAttempt = 0;

void weedmetersend() {
  if (player < 1 || player > 4) return;
  weedMeterValue = (uint8_t)constrain(weedmeter[ProgressOwner()], 0, 180);
  weedMeterPending = HIGH;
  weedMeterAttempts = 0;
  weedMeterLastAttempt = millis() - 250UL; // az elso probalkozas rogton mehet
}

// Hurry Up cashout: az osszeghez tartozo Cheech/Chong bemondas kozul
// valasztunk, hogy ugyanaz a bridge vagy loop ne mindig ugyanugy szoljon.
void PlayHurryCashoutVoice(unsigned long payout) {
  uint16_t cheechTrack = 0;
  uint16_t chongTrack = 0;
  if (payout == 15000UL) {
    cheechTrack = TRK_VO_CHEECH_HURRY_15000;
    chongTrack = TRK_VO_CHONG_HURRY_15000;
  }
  else if (payout == 25000UL) {
    cheechTrack = TRK_VO_CHEECH_HURRY_25000;
    chongTrack = TRK_VO_CHONG_HURRY_25000;
  }
  else if (payout == 30000UL) {
    cheechTrack = TRK_VO_CHEECH_HURRY_30000;
    chongTrack = TRK_VO_CHONG_HURRY_30000;
  }
  if (cheechTrack != 0) {
    wTrig.trackPlayPoly(random(0, 2) == 0 ? cheechTrack : chongTrack);
  }
}

// A pontlevonas celjatekosahoz kotott, kulon UFO-reakcio. Ne a regebbi
// TRK_COLLECT + index matekra bizzuk: igy a negy, SD-n levo ufoMinuspl
// fajlhoz egyertelmu es a jatekos-sorrendtol fuggetlen bekotes tartozik.
void PlayUfoMinusVoice(uint8_t victim) {
  static const uint16_t tracks[4] = {
    TRK_UFO_MINUS_PLAYER1, TRK_UFO_MINUS_PLAYER2,
    TRK_UFO_MINUS_PLAYER3, TRK_UFO_MINUS_PLAYER4
  };
  if (victim >= 1 && victim <= 4) {
    wTrig.trackPlayPoly(tracks[victim - 1]);
  }
}

void UpdateSpaceCokeAudioCue() {
  if (spaceCokeAudioPending == LOW ||
      millis() - spaceCokeAudioCueAt < SPACECOKE_EXPLOSION_CUE_MS) {
    return;
  }
  spaceCokeAudioPending = LOW;
  PlaySpeechRange(TRK_VO_UFO_SPACE_COKE_START_A);
  wTrig.trackPlayPoly(TRK_FIREWORK);
  wTrig.trackLoop(TRK_MUS_SPACECOKE, 1);
  wTrig.trackPlayPoly(TRK_MUS_SPACECOKE);
  wTrig.trackPlayPoly(TRK_CHEECH_SPACECOKE); // filmes Cheech-orditas
}

void ServiceWeedMeter() {
  if (weedMeterPending != HIGH || millis() - weedMeterLastAttempt < 250UL) return;
  weedMeterLastAttempt = millis();
  Wire.beginTransmission(8);
  Wire.write('a');
  Wire.write(weedMeterValue);
  uint8_t error = Wire.endTransmission();
  if (Wire.getWireTimeoutFlag()) {
    Wire.clearWireTimeoutFlag();
    error = 5;
  }
  if (error == 0) {
    weedMeterPending = LOW;
  } else if (++weedMeterAttempts >= 3) {
    weedMeterPending = LOW;
    Serial.print(F("FAULT,SERVO_I2C,"));
    Serial.println(error);
  }
}

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Weedspinner Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////


/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// UFO
/////////////////////////////////////////////////
/////////////////////////////////////////////////


// Az UFO-lotto sorsolt jutalmanak PREZENTACIOJA: hang, bemondas, video es
// fenyeffekt. Az UFOO()-bol emelve ki, ahol harom egymasba agyazott idozito
// alatt ult egy 332 soros fuggvenyben - a tartalma valtozatlan.
void AwardUfoLottery() {
  if (lottery  == 1) {    /// ExtraBall
    wTrig.trackPlayPoly(TRK_FIREWORK);
    PlayBakedEffectOnce(16); // intro + loop + cooldown, egyszer
  }
  if (lottery  == 2) {    /// HurryUp
    wTrig.trackPlayPoly(TRK_FIREWORK);
    hurryUp = HIGH;
    hurryUpTimer = millis();
    // A GUI ebbol rakja ki a lukteto "2X"-et es a visszaszamlalot.
    Serial.print("HurryUp,");
    Serial.println(HURRY_UP_DURATION_MS / 1000UL);
    StopFullBakedEffect(); // az UFO lottery full effektje leall
    StartHurryUpBakedOverlay(); // ID6 atlatszo legfelso retegkent marad
    runLightStartLed = 68;
    initlight = HIGH;
    Initlights();
    ResetHurryUpLights();
    spinnersw = 2;
    ufosw = 0;
  }
  if (lottery  == 3) {    /// 15000
    wTrig.trackPlayPoly(TRK_FIREWORK);
    PlaySpeechRange(TRK_VO_UFO_CASHOUT_15000_A);
  }
  if (lottery  == 4) {    /// 20000
    wTrig.trackPlayPoly(TRK_FIREWORK);
    PlaySpeechRange(TRK_VO_UFO_CASHOUT_20000_A);
  }
  if (lottery  == 6) {    /// 25000
    wTrig.trackPlayPoly(TRK_FIREWORK);
    PlaySpeechRange(TRK_VO_UFO_CASHOUT_25000_A);
  }
  if (lottery  == 5) {    /// 30000
    wTrig.trackPlayPoly(TRK_FIREWORK);
    PlaySpeechRange(TRK_VO_UFO_CASHOUT_30000_A);
  }
  // A negy sima pont-kifizetes kozos, de sajat cashout-pukkot kap.
  if (lottery >= 3 && lottery <= 6) {
    PlayBakedEffectOnce(34);
  }
  if (lottery  == 7) {    /// SpaceCoke Multi
    BIP = 5;
    multiball = 5;
    // Az Ufo9 video mar a belepeskor lement; a fenyeffekt ITT indul,
    // a multiball tenyleges kezdetekor.
    PlayBakedEffectOnce(14);
    // Ide korabban ID4 (UFO FUCK) jott, de az mostmar kizarolag a
    // UFO-no-weed esemenye. Egyelore nincs baked effekt -> tegyunk ide
    // masikat, ha kell (multiball-start).
    ufosw = 0;
    spinnersw = 2;
    BrdgLowActive = HIGH;
    BrdgHighActive = HIGH;
  }
  if (lottery  == 8) {    /// Pontlopas (Ufo10..13)
    wTrig.trackPlayPoly(TRK_FIREWORK); // Firework
    PlayBakedEffectOnce(17);
    ufoMinus = 0;
  }
  if (lottery == 10) {    /// Extra Ball Lit (Ufo8)
    wTrig.trackPlayPoly(TRK_FIREWORK);
    PlaySpeechRange(TRK_VO_UFO_EXTRA_BALL_LIT_A);
    PlayBakedEffectOnce(36); // High Ramp Extra Ball Lit
  }
}

// A lotto utani zene: a Hurry Up sajat savot kap, minden mas jutalom utan a
// fotema folytatodik. A 7-es (SpaceCoke) egyik listaban sincs - ott a
// multiball sajat zeneje szol tovabb.
void ResumeUfoLotteryAudio() {
  if (lottery == 2) {
    wTrig.trackPlayPoly(TRK_MUS_HURRY);
    wTrig.trackPlayPoly(TRK_SHOOTOUTUFO);
  }
  if (lottery == 1 || lottery == 3 || lottery == 4 || lottery == 5 ||
      lottery == 6 || lottery == 8 || lottery == 10)
  {
    wTrig.trackResume(TRK_THEME);
    wTrig.trackPlayPoly(TRK_SHOOTOUTUFO);
  }
}

void UFOO() {
  UpdateUfoCoilPulse();
  unsigned long now = millis();
  // Observe clearance during the post-eject animation too. The trough scan
  // already samples A5, so this check does not need another ADC burst.
  const bool fresh = TroughSampleFresh(now);
  if (!fresh) ufoEjectGuard.missSample();
  const boolean ejectBlocked = ufoEjectGuard.waiting &&
      (!fresh || ufoEjectGuard.blocks(sensorLogRaw[5], analogThreshold[5], now));
  if (vukRecovery != VUK_RECOVERY_IDLE && ufoEjectGuard.cleared) {
    if (vukRecovery == VUK_WAIT_RETRY_CLEAR) ReportVukRecovery(F("CLEARED"), false);
    vukRecovery = VUK_RECOVERY_IDLE;
  }
  if (vukRecovery != VUK_RECOVERY_IDLE && fresh &&
      FlipperGameplayAllowed() && BIP > 0 &&
      !ufoCoilPulseActive && ufoshoot == 0 && !ufoWheelWaiting &&
      !MunchiesOwnsGameLoop() && !MunchiesWaitingForUfoClear() &&
      ufoEjectGuard.stillOccupied(now, UFO_CLEAR_STABLE_MS)) {
    if (vukRecovery == VUK_WAIT_CLEAR) {
      if (CoilGuardPulseAllowed(ufoCoil)) {
        StartUfoCoilPulse();
        vukRecovery = VUK_WAIT_RETRY_CLEAR;
        ReportVukRecovery(F("RETRY"), false);
      }
    } else {
      vukRecovery = VUK_RECOVERY_IDLE;
      ReportVukRecovery(F("NOT_CLEARED"), true);
    }
  }
  UpdateSpaceCokeAudioCue();
  if (ufoWheelWaiting) {
    UpdateUfoWheelPresentation();
    return;
  }
  if (ufoInactivesw == 1 && now - ufoInactiveTimer >= 100UL) {
    ufoInactivesw = 0;
  }

  // Csak addig merunk, amig egy uj golyot keresunk. Stabil talalat utan az
  // ufoshoot/minigame allapot reteszeli az esemenyt. Az uj talalat a 2 mp-es
  // piheno utan fogadhato el, ha kozben mar lattunk stabilan ures szenzort.
  boolean stableBallPresent = false;
  if (ufoInactivesw == 0 && ufoshoot == 0) {
    ufoanalog = AnalogSensorReadStable(PIN_A5);
    if (ufoCoilPulseActive == HIGH || ejectBlocked || MunchiesWaitingForUfoClear()) {
      // A kidobas utan csak a felengedesre varunk. Uj golyot addig nem
      // fogadunk el, es a 40 ADC-egyseges hiszterezis kiszuri a hataron
      // billego mintakat.
      ufoDetectStartedAt = 0;
    }
    else if (ufoanalog < analogThreshold[5]) {
      if (ufoDetectStartedAt == 0) ufoDetectStartedAt = now;
      stableBallPresent = (now - ufoDetectStartedAt >= UFO_DETECT_STABLE_MS);
    }
    else {
      ufoDetectStartedAt = 0;
    }
  }
  else {
    ufoDetectStartedAt = 0;
  }

  if (stableBallPresent && ufoshoot == 0) {
    ufoDetectStartedAt = 0;
    ufoEjectSaveStarted = LOW;
    ufoRejectSirenStarted = LOW;
    if (ufosw == 1 && multiball == 0) {
      // Az UFO jutalmat mar a golyo beerkezesekor reteszeljuk. A tier
      // kovetkezetesen elfogy: sima WEED cashout, 1 joint Super Cashout,
      // 2 joint Feature Wheel, 3 joint/Love Pack SpaceCoke.
      ufoAwardTier = CurrentUfoPartyTier();
      lottery = DrawUfoRewardForMode(ufoAwardTier);
      ConsumeUfoPartyReward(ufoAwardTier);
      if (ufoAwardTier == UFO_PARTY_CASHOUT) SendPartyEvent("CASHOUT");
      if (ufoAwardTier == UFO_PARTY_SUPER_CASHOUT) SendPartyEvent("SUPER_CASHOUT");
      if (ufoAwardTier == UFO_PARTY_FEATURE_WHEEL) SendPartyEvent("FEATURE_WHEEL");
      if (ufoAwardTier == UFO_PARTY_LOVE_PACK) SendPartyEvent("SPACE_COKE");
      if (ufoAwardTier == UFO_PARTY_QUICK_RANDOM) SendPartyEvent("QUICK_UFO");
      if (ufoAwardTier == UFO_PARTY_FEATURE_WHEEL) {
        StartUfoWheelPresentation();
        return;
      }
      if (lottery == 9 && hurryUp == LOW) {
        StartMunchiesMode(MUNCHIES_FROM_VUK);
        return;
      }
      BeginUfoLotteryPresentation(HIGH);
      // FONTOS a return: a ConsumeUfoPartyReward() mar nullazta az ufosw-t,
      // igy nelkule a lenti "nincs weed" ag azonnal ratolt volna egy
      // ufoshoot = random(1,4)-et a most beallitott ufoshoot = 4-re. Ettol
      // a jutalom-blokk (ufoshoot == 4) sosem futott le - elmaradt a
      // SpaceCoke multiball es a lottery hangja -, helyette a golyot
      // kilokte a "get the fuck out" ag.
      return;
    }

    if (ufosw == 0 && multiball == 0 && hurryUp == 0) {
      ufoshoot = random(1, 4);
      if (ufoshoot == 1) {
        // Csak ez a hosszabb, 4.3 mp-es VUK-ban tartott "UFO FUCK" ag kapja
        // a GUI-videot es a hosszu ID4 fenyanimaciot. A masik ket varians
        // szandekosan gyorsan visszaadja a golyot, hogy porogjon a jatek.
        // Az ID4 (UFO FUCK) intrója egyszer megy le, utana a rajzban
        // megjelolt loop-szakaszon marad, amig a VUK vissza nem dobja a
        // golyot. (A teljes effekt ujraindítasa az introt is ismetelte.)
        StartHoldingBakedEffect(4);
        wTrig.trackPause(TRK_THEME);
        wTrig.trackPlayPoly(TRK_UFO);
        PlaySpeechRange(TRK_VO_UFO_NO_WEED_LONG_A);
        Serial.println("Ufo6");
        delay(20);
      }
      if (ufoshoot == 2) {
        wTrig.trackPause(TRK_THEME);
        wTrig.trackPlayPoly(TRK_UFO_GET_OUT);
        PlaySpeechRange(TRK_VO_UFO_NO_WEED_EJECT_A);
      }
      if (ufoshoot == 3) {
        wTrig.trackPause(TRK_THEME);
        wTrig.trackPlayPoly(TRK_UFOALARM);
        PlaySpeechRange(TRK_VO_UFO_NO_WEED_ALARM_A);
      }
    }

    if (ufosw == 0 && multiball != 0) {
      ufoshoot = 5;
    }
    if (ufosw == 0 && hurryUp == HIGH) {
      ufoshoot = 5;
    }

    ufoshoottimer = millis();
    ufoshoottimer2 = ufoshoottimer;
    // A fenti ADC/hang/feny munka kozben millis() lephetett. A belepeskor
    // elmentett now nem vonhato ki az ujabb timerbol: unsigned alulcsordulas
    // azonnali kidobast es azonnali ujraelesitest okozott. Uj ciklusbol
    // folytatjuk, igy minden idoziteshez mar friss now tartozik.
    return;
  }

  // A ket rovid "nincs weed" valasz elobb kap egy 1,5 masodperces
  // piros elutasito szirenat (ID30), majd csak utana indul a meglvo
  // cyan UFO Ball Back (ID25). A 2 mp-es valtozatnal fel masodperccel
  // kesobb kezdjuk, hogy kozvetlenul a kidobasig tartson.
  if ((ufoshoot == 2 || ufoshoot == 3) && ufoRejectSirenStarted == LOW &&
      millis() - ufoshoottimer >= (ufoshoot == 2 ? 500UL : 0UL)) {
    PlayBakedEffectOnce(30);
    ufoRejectSirenStarted = HIGH;
  }

  if (ufoshoot == 1 && now - ufoshoottimer2 >= 4300UL) {
    StartUfoEjectBallSave(UFO_EJECT_BALL_SAVE_MS);
    if (now - ufoshoottimer >= 4800UL) {
      ufoshoot = 0;
      StopFullBakedEffect(); // a loopolo UFO FUCK effekt vege
      initlight = HIGH;
      Initlights();
      if (multiball == 0) {
        wTrig.trackResume(TRK_THEME);
      }
      wTrig.trackPlayPoly(TRK_SHOOTOUTUFO);
      Score(Scoring::UFO_EJECT_POINTS, Scoring::UFO_EJECT_BONUS);
    }
  }

  if (ufoshoot == 2 && now - ufoshoottimer2 >= 2000UL) {
    StartUfoEjectBallSave(UFO_EJECT_BALL_SAVE_MS);
    if (now - ufoshoottimer >= 2500UL) {
      ufoshoot = 0;
      if (multiball == 0) {
        wTrig.trackResume(TRK_THEME);
      }
      wTrig.trackPlayPoly(TRK_SHOOTOUTUFO);
      Score(Scoring::UFO_EJECT_POINTS, Scoring::UFO_EJECT_BONUS);
    }
  }

  if (ufoshoot == 3 && now - ufoshoottimer2 >= 1500UL) {
    StartUfoEjectBallSave(UFO_EJECT_BALL_SAVE_MS);
    if (now - ufoshoottimer >= 2000UL) {
      ufoshoot = 0;
      if (multiball == 0) {
        wTrig.trackResume(TRK_THEME);
      }
      wTrig.trackPlayPoly(TRK_SHOOTOUTUFO);
      Score(Scoring::UFO_EJECT_POINTS, Scoring::UFO_EJECT_BONUS);
    }
  }

  //// Itt ad is az ufo valamit

  if (ufoshoot == 4 && now - ufoshoottimer2 >= UFO_LOTTERY_HOLD_MS) {
    StartUfoEjectBallSave((lottery == 7) ?
                          SPACECOKE_BALL_SAVE_MS : UFO_EJECT_BALL_SAVE_MS);
    if (now - ufoshoottimer >= UFO_LOTTERY_HOLD_MS + UFO_COIL_PULSE_MS) {
      AwardUfoLottery();

      runLightStartLed = 68;
      initlight = 1;
      Initlights();
      ufoshoot = 0;

      ResumeUfoLotteryAudio();
      RestorePartyShotsForPlayer();
    }
  }

  if (ufoshoot == 5 && now - ufoshoottimer2 >= 1500UL) {
    StartUfoEjectBallSave(UFO_EJECT_BALL_SAVE_MS);
    if (now - ufoshoottimer >= 2000UL) {
      ufoshoot = 0;
      Score(Scoring::UFO_EJECT_POINTS, Scoring::UFO_EJECT_BONUS);
    }
  }

  uint8_t tier = CurrentUfoPartyTier();
  if (ufosw == 1 && tier != UFO_PARTY_NONE) {
    Blinktimer();
    if (ledState == HIGH) {
      if (tier == UFO_PARTY_CASHOUT) {
        leds[LED_UFO_ARROW_1] = CRGB::Purple;
        leds[LED_UFO_ARROW_2] = CRGB::Black;
      }
      else if (tier == UFO_PARTY_SUPER_CASHOUT) {
        leds[LED_UFO_ARROW_1] = CRGB::Orange;
        leds[LED_UFO_ARROW_2] = CRGB::Gold;
      }
      else if (tier == UFO_PARTY_FEATURE_WHEEL) {
        leds[LED_UFO_ARROW_1] = CRGB::Magenta;
        leds[LED_UFO_ARROW_2] = CRGB::White;
      }
      else if (tier == UFO_PARTY_LOVE_PACK) {
        leds[LED_UFO_ARROW_1] = CRGB::Cyan;
        leds[LED_UFO_ARROW_2] = CRGB::White;
      }
      else if (tier == UFO_PARTY_QUICK_RANDOM) {
        leds[LED_UFO_ARROW_1] = CRGB::Yellow;
        leds[LED_UFO_ARROW_2] = CRGB::Orange;
      }
    }
    if (ledState == LOW) {
      if (tier == UFO_PARTY_CASHOUT) {
        leds[LED_UFO_ARROW_1] = CRGB::Black;
        leds[LED_UFO_ARROW_2] = CRGB::Purple;
      }
      else if (tier == UFO_PARTY_SUPER_CASHOUT) {
        leds[LED_UFO_ARROW_1] = CRGB::Gold;
        leds[LED_UFO_ARROW_2] = CRGB::Orange;
      }
      else if (tier == UFO_PARTY_FEATURE_WHEEL) {
        leds[LED_UFO_ARROW_1] = CRGB::White;
        leds[LED_UFO_ARROW_2] = CRGB::Magenta;
      }
      else if (tier == UFO_PARTY_LOVE_PACK) {
        leds[LED_UFO_ARROW_1] = CRGB::White;
        leds[LED_UFO_ARROW_2] = CRGB::Cyan;
      }
      else if (tier == UFO_PARTY_QUICK_RANDOM) {
        leds[LED_UFO_ARROW_1] = CRGB::Orange;
        leds[LED_UFO_ARROW_2] = CRGB::Yellow;
      }
    }
  }
  else {
    // Az overlay effektek csak a sajat szines pixeleiket irjak felul, a
    // transparent frame-ek nem torlik a leds[] korabbi tartalmat. Ezert az
    // inaktiv UFO-nyilak alapallapotat minden korben explicit visszaallitjuk,
    // kulonben Weedblast/Joint/Combo utan halvany szin maradhat rajtuk.
    leds[LED_UFO_ARROW_1] = CRGB::Black;
    leds[LED_UFO_ARROW_2] = CRGB::Black;
  }
}

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End UFO Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Cheech & Chong
/////////////////////////////////////////////////
/////////////////////////////////////////////////



/// 
///  Inactive state
///
void Chong_switch() {
  const uint8_t owner = ProgressOwner();
  if (SimDigitalRead(chongSwitch) == LOW && chongoffsw == LOW) {
    chongoffsw = HIGH;
    chongoffswtimer = millis();
    TriggerHurryHit(HURRY_ZONE_CHONG);
    // Chong beszedhangok, a 0092-es uj dumaval.
    static const uint8_t chongTracks[11] = { 8, 9, 52, 53, 9, 79, 80, 82, 83, 85, 92 };
    
    /// 
    /// Active state
    ///
    if (chongLightActiveSw == HIGH && multiball == 0) {
      // Aktiv collectionnel ne keveredjen a sima Chong-talalat dumaja.
      CollectTimer = millis();
      CollectSw = LOW;
      chongLightActiveSw = LOW;
      cheechLightActiveSw = LOW;
      cncCollectionLit[owner] = LOW;
      chongCollectives[owner] += 1;
      PlayBakedEffectOnce(7); // ChongCollect: egyszer
      if (chongCollectives[owner] == 1) {
          Serial.println("ChongC1");
          delay(20);
          Score(Scoring::COLLECTIBLE_POINTS[0], Scoring::COLLECTIBLE_BONUS[0]);
          wTrig.trackPlayPoly(TRK_COLLECT);
          wTrig.trackPlayPoly(TRK_WEEDPIPE);
      }
      if (chongCollectives[owner] == 2) {
          Serial.println("ChongC2");
          delay(20);
          Score(Scoring::COLLECTIBLE_POINTS[1], Scoring::COLLECTIBLE_BONUS[1]);
          wTrig.trackPlayPoly(TRK_COLLECT);
          wTrig.trackPlayPoly(TRK_COCKROACH);
      }
      if (chongCollectives[owner] == 3) {
          Serial.println("ChongC3");
          delay(20);
          Score(Scoring::COLLECTIBLE_POINTS[2], Scoring::COLLECTIBLE_BONUS[2]);
          wTrig.trackPlayPoly(TRK_COLLECT);
          wTrig.trackPlayPoly(TRK_PIPEWRENCH);
          PlayBakedEffectOnce(38); // Chong triple collectible celebration
          chongCollectives[owner] = 0;
      }
    }
    else {
      PlaySpeech(chongTracks, 11);
      if (multiball != 0) {
        Score(Scoring::MULTIBALL_CHARACTER_POINTS,
              Scoring::MULTIBALL_CHARACTER_BONUS);
      }
      else {
        Score(Scoring::INACTIVE_CHARACTER_POINTS,
              Scoring::INACTIVE_CHARACTER_BONUS);
      }
    }
  }

  if (millis() - 1000 > chongoffswtimer) {
    chongoffsw = LOW;
  }

  if (chongLightActiveSw == HIGH) {
      Blinktimer();
      if (ledState == HIGH) {
      leds[LED_CHONG_IND] = CRGB::Red; // C
    }
    if (ledState == LOW) {
      leds[LED_CHONG_IND] = CRGB::Yellow; // C
    }
  }
  if (chongLightActiveSw == LOW) {
          leds[LED_CHONG_IND] = CRGB::Black; // C
          leds[LED_CHEECH_IND] = CRGB::Black; // C
  }

}




void Cheech_switch() {
    const uint8_t owner = ProgressOwner();
    /// 
    ///  Inactive state
    ///

    if (SimDigitalRead(cheechSwitch) == LOW && cheechoffsw == LOW) {
    cheechoffsw = HIGH;
    cheechoffswtimer = millis();
    TriggerHurryHit(HURRY_ZONE_CHEECH);
    // Cheech beszedhangok (a regi 15 case-es switch helyett)
    static const uint8_t cheechTracks[15] = { 7, 35, 36, 37, 48, 49, 50, 54, 55, 56, 57, 58, 59, 81, 87 };

    /// 
    ///  Active state
    ///

    if (cheechLightActiveSw == HIGH && multiball == 0) {
      // Aktiv collectionnel ne keveredjen a sima Cheech-talalat dumaja.
      chongLightActiveSw = LOW;
      cheechLightActiveSw = LOW;
      cncCollectionLit[owner] = LOW;
      CollectTimer = millis();
      CollectSw = 1;
      cheechCollectives[owner] += 1;
      PlayBakedEffectOnce(8); // CheechCollect: egyszer
      if (cheechCollectives[owner] == 1) {
          Serial.println("CheechC1");
          delay(20);
          Score(Scoring::COLLECTIBLE_POINTS[0], Scoring::COLLECTIBLE_BONUS[0]);
          wTrig.trackPlayPoly(TRK_COLLECT);
          wTrig.trackPlayPoly(TRK_CHAINWHEEL);

      }
      if (cheechCollectives[owner] == 2) {
          Serial.println("CheechC2");
          delay(20);
          Score(Scoring::COLLECTIBLE_POINTS[1], Scoring::COLLECTIBLE_BONUS[1]);
          wTrig.trackPlayPoly(TRK_COLLECT);
          wTrig.trackPlayPoly(TRK_BIGJOINT);
      }
      if (cheechCollectives[owner] == 3) {
          Serial.println("CheechC3");
          delay(20);
          Score(Scoring::COLLECTIBLE_POINTS[2], Scoring::COLLECTIBLE_BONUS[2]);
          wTrig.trackPlayPoly(TRK_COLLECT);
          wTrig.trackPlayPoly(TRK_LICENSEPLATE);
          PlayBakedEffectOnce(39); // Cheech triple collectible celebration
          cheechCollectives[owner] = 0;

      }
    }
    else {
      PlaySpeech(cheechTracks, 15);
      if (multiball != 0) {
        Score(Scoring::MULTIBALL_CHARACTER_POINTS,
              Scoring::MULTIBALL_CHARACTER_BONUS);
      }
      else {
        Score(Scoring::INACTIVE_CHARACTER_POINTS,
              Scoring::INACTIVE_CHARACTER_BONUS);
      }
    }
  }

  if (millis() - 1000 > cheechoffswtimer) {
    cheechoffsw = LOW;
  }

  if (cheechLightActiveSw == HIGH) {
    Blinktimer();
    if (ledState == HIGH) {
      leds[LED_CHEECH_IND] = CRGB::Yellow; // C
    }
    if (ledState == LOW) {
      leds[LED_CHEECH_IND] = CRGB::Red; // C
    }
  }
  if (cheechLightActiveSw == LOW) {
      leds[LED_CHONG_IND] = CRGB::Black; // C
      leds[LED_CHEECH_IND] = CRGB::Black; // C
  }
}
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Cheech && Chong Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Cheech && Chong Collectives
/////////////////////////////////////////////////
/////////////////////////////////////////////////
void Collectives() {
  const uint8_t owner = ProgressOwner();
  if (cheechCollectives[owner] == 0) {
    leds[LED_CHEECH_WHEEL] = CRGB::Orange; // Cheech wheel
    leds[LED_CHEECH_CIGAR] = CRGB::Orange; // Cheech cigar
    leds[LED_MUF_DVR] = CRGB::Orange; // MUF dvr
  }
  if (chongCollectives[owner] == 0) {
    leds[LED_CHONG_PIPE] = CRGB::Orange; // Chong Pipe
    leds[LED_CHONG_ROACH] = CRGB::Orange; // Chong Cockroach
    leds[LED_CHONG_KEY] = CRGB::Orange; // Chong plunger key
  }
  if (cheechCollectives[owner] == 1) {
    leds[LED_CHEECH_WHEEL] = CRGB::White; // Cheech wheel
    leds[LED_CHEECH_CIGAR] = CRGB::Orange; // Cheech cigar
    leds[LED_MUF_DVR] = CRGB::Orange; // MUF dvr
  }
  if (chongCollectives[owner] == 1) {
    leds[LED_CHONG_PIPE] = CRGB::White; // Chong Pipe
    leds[LED_CHONG_ROACH] = CRGB::Orange; // Chong Cockroach
    leds[LED_CHONG_KEY] = CRGB::Orange; // Chong plunger key
  }
  if (cheechCollectives[owner] == 2) {
    leds[LED_CHEECH_WHEEL] = CRGB::White; // Cheech wheel
    leds[LED_CHEECH_CIGAR] = CRGB::White; // Cheech cigar
    leds[LED_MUF_DVR] = CRGB::Orange; // MUF dvr
  }
  if (chongCollectives[owner] == 2) {
    leds[LED_CHONG_PIPE] = CRGB::White; // Chong Pipe
    leds[LED_CHONG_ROACH] = CRGB::White; // Chong Cockroach
    leds[LED_CHONG_KEY] = CRGB::Orange; // Chong plunger key
  }
  if (cheechCollectives[owner] == 3) {
    leds[LED_CHEECH_WHEEL] = CRGB::White; // Cheech wheel
    leds[LED_CHEECH_CIGAR] = CRGB::White; // Cheech cigar
    leds[LED_MUF_DVR] = CRGB::White; // MUF dvr
  }
  if (chongCollectives[owner] == 3) {
    leds[LED_CHONG_PIPE] = CRGB::White; // Chong Pipe
    leds[LED_CHONG_ROACH] = CRGB::White; // Chong Cockroach
    leds[LED_CHONG_KEY] = CRGB::White; // Chong plunger key
  }

  if (CollectSw == 1 && millis() - 1000 < CollectTimer) {
    if (ledState == HIGH) {
      leds[LED_CHEECH_WHEEL] = CRGB::White; // Cheech wheel
      leds[LED_CHEECH_CIGAR] = CRGB::White; // Cheech cigar
      leds[LED_MUF_DVR] = CRGB::White; // MUF dvr
      leds[LED_CHONG_PIPE] = CRGB::White; // Chong Pipe
      leds[LED_CHONG_ROACH] = CRGB::White; // Chong Cockroach
      leds[LED_CHONG_KEY] = CRGB::White; // Chong plunger key
    }
    if (ledState == LOW) {
      leds[LED_CHEECH_WHEEL] = CRGB::Yellow; // Cheech wheel
      leds[LED_CHEECH_CIGAR] = CRGB::Yellow; // Cheech cigar
      leds[LED_MUF_DVR] = CRGB::Yellow; // MUF dvr
      leds[LED_CHONG_PIPE] = CRGB::Yellow; // Chong Pipe
      leds[LED_CHONG_ROACH] = CRGB::Yellow; // Chong Cockroach
      leds[LED_CHONG_KEY] = CRGB::Yellow; // Chong plunger key
    }
  }
  else {
    CollectSw = 0;
  }
}

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Cheech && Chong Collectives rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// GIFT
/////////////////////////////////////////////////
/////////////////////////////////////////////////
// A gift-begyujtes unneplese. Ket show keszult ra (Cheech es Chong), a
// gift viszont kilenc celpont kozul sorsol karakter-megkulonboztetes
// nelkul - a ketto tehat valtozat, nem hely. 50/50-ben valasztunk, ahogy
// a jackpot-bemondas is teszi.
void PlayGiftCollectEffect() {
  PlayBakedEffectOnce(random(0, 2) ? 24 : 29);
}

void Gift() {
  if (giftsw == 0) {
    switch (randGift) {
      case 1:
        cncswitch1 = 0;
        break;
      case 2:
        cncswitch2 = 0;
        break;
      case 3:
        cncswitch3 = 0;
        break;
      case 4:
        weedswitch1 = 0;
        break;
      case 5:
        weedswitch2 = 0;
        break;
      case 6:
        weedswitch3 = 0;
        break;
      case 7:
        weedswitch4 = 0;
        break;
      case 8:
        fishTankLightState1 = 0;
        break;
      case 9:
        fishTankLightState2 = 0;
        break;
    }
  }
  giftsw = 3;
}
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End GIFT Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Bridge LOW
/////////////////////////////////////////////////
/////////////////////////////////////////////////
// Kozos hidkezelo: a ket ~180 soros, majdnem azonos BridgeLow/High rutin
// egy parameterezett fuggvenybe vonva. FONTOS aszimmetriak, amiket megoriz:
//  - a ket hid KOMBOZIK egymassal: comboReadT/comboWriteT kereszthivatkozas
//  - a multiball-jackpot tabla KULONBOZO (lasd a ket wrappert)
//  - az elso talalat (nem-kombo) hangja kulonbozo (firstHitSound)
//  - a kombovideo karaktere a BEFEJEZO hidhoz tartozik
void BridgeCommon(uint8_t swPin, boolean* swFlag, unsigned long* swT,
                  boolean* active, uint8_t ledActA, uint8_t ledActB,
                  uint8_t ledAmbA, uint8_t ledAmbB,
                  unsigned long* comboReadT, unsigned long* comboWriteT,
                  uint8_t firstHitSound, uint16_t comboVoiceTrack,
                  const char* comboVideoPrefix,
                  uint8_t comboEffectId, uint8_t normalHitEffectId,
                  boolean suppressFeedback,
                  const unsigned long* jpScr, const unsigned long* jpBns,
                  boolean armsLoopCombo,
                  unsigned long hurryScr, const char* hurryVideo) {
  // A hid-kombo SZANDEKOSAN csak multiballon kivul el: azert van, hogy
  // multiball nelkul is lehessen skill-lovesekbol pontot gyujteni. Ma a
  // hidlampa amugy is pontosan multiball alatt eg, de a multiball == 0
  // kiirasa a szandekot rogziti, nem erre az egybeesesre tamaszkodik.
  if (*active == LOW && multiball == 0) {
    // A *comboReadT a TARSHID utolso talalatanak ideje, ezert amig az 5,5
    // mp-es ablak nyitva van, EZ a hid a kombo folytatasa - mutassuk is meg,
    // hogy a jatekos lassa, hova kell lonie. A szin szandekosan mas, mint a
    // jackpot-hid zold-sargaja es a loop-kombo feher-magentaja.
    Blinktimer();
    // Hurry Up alatt a hid fix osszeget fizet es a kombo-agat at sem lepjuk,
    // ezert ott a nyil hivogatna egy nem letezo kombora.
    const boolean comboNext =
        (hurryUp == LOW && *comboReadT != 0 &&
         millis() - *comboReadT < BRIDGE_COMBO_WINDOW_MS);
    if (comboNext) {
      // A masik hid a kovetkezo combo-cel: ne csak ket LED villanjon,
      // hanem a teljes bridge-zona, kulon cyan/ibolya iranyszinnel.
      const boolean beat = ((millis() / 145UL) & 1U) == 0;
      leds[ledActA] = beat ? CRGB::Aqua : CRGB(60, 0, 160);
      leds[ledActB] = beat ? CRGB(60, 0, 160) : CRGB::Aqua;
      leds[ledAmbA] = beat ? CRGB(12, 95, 110) : CRGB::Black;
      leds[ledAmbB] = beat ? CRGB::Black : CRGB(12, 95, 110);
    }
    else {
      leds[ledActA] = CRGB::Black;
      leds[ledActB] = CRGB::Black;
    }

    if (SimDigitalRead(swPin) == LOW && *swFlag == 0) {
      *swFlag = 1;
      *swT = millis();

      if (hurryUp == HIGH) {
        // A Score() a Hurry Up alatt megduplazza a kozvetlen pontot, ezert
        // a hidankent atadott alap FELE a kiirt osszegnek - ugyanaz a "2X",
        // amit a GUI is mutat.
        Score(hurryScr, Scoring::BRIDGE_BONUS);
        wTrig.trackPlayPoly(TRK_MULTIBALL_EXPLOSION);
        PlayHurryCashoutVoice(hurryScr * Scoring::HURRY_UP_MULTIPLIER);
        Serial.println(hurryVideo);
        delay(20);
      }
      else {
        const unsigned long comboNow = millis();
        const unsigned long comboAge = comboNow - *comboReadT;
        if (*comboReadT == 0 || comboAge >= BRIDGE_COMBO_WINDOW_MS) {
          comboCounter = 0;
          Score(Scoring::BRIDGE_POINTS, Scoring::BRIDGE_BONUS);
          if (!suppressFeedback) wTrig.trackPlayPoly(firstHitSound);
        }
        else { // a masik hid ota meg nem telt el az 5,5 mp-es komboablak
          comboCounter++;
          if (comboCounter > 6) {
            comboCounter = 6;
          }
          uint8_t comboIndex = comboCounter - 1;
          Score(Scoring::COMBO_POINTS[comboIndex],
                Scoring::COMBO_BONUS[comboIndex]);
          if (!suppressFeedback) {
            Serial.print(comboVideoPrefix);
            Serial.println(comboCounter);
            // A befejezo hid karakterenek harom combo-bemondasa kozul egy szol.
            PlaySpeechRange(comboVoiceTrack);
            PlayBakedEffectOnce(comboEffectId);
          }
        }
        *comboWriteT = millis();
      }
    }

    if (*swFlag == 1 && millis() - 1000 < *swT) {
      if (ledState == LOW) {
        leds[ledAmbA] = CRGB::Red;
        leds[ledAmbB] = CRGB::Yellow;
      }
      if (ledState == HIGH) {
        leds[ledAmbA] = CRGB::Yellow;
        leds[ledAmbB] = CRGB::Red;
      }
    }
    else {
      *swFlag = 0;
      leds[ledAmbA] = CRGB::White;
      leds[ledAmbB] = CRGB::White;
    }
  }

  if (*active == HIGH || multiball != 0) {
    if (effect == LOW) {
      if (ledState == LOW) {
        leds[ledActA] = CRGB::Yellow;
        leds[ledActB] = CRGB::Green;
      }
      if (ledState == HIGH) {
        leds[ledActA] = CRGB::Green;
        leds[ledActB] = CRGB::Yellow;
      }
    }

    // multiball 0..5 -> jackpot-tabla indexe (a 0 = sima "Point2" hidtalalat)
    if (SimDigitalRead(swPin) == LOW && *swFlag == 0) {
      *swFlag = 1;
      *swT = millis();
      if (multiball == 0) {
        Score(jpScr[multiball], jpBns[multiball]);
      }
      else {
        // Csak a nagyhid nyitja meg a loop-ablakot, es csak multiballban.
        if (armsLoopCombo) highLoopArmT = millis();
      }
      if (suppressFeedback) {
        // Az EXTRA BALL collect video/callout elsoseget kap ugyanazon a lovesen.
      }
      else if (multiball == 0) {
        wTrig.trackPlayPoly(TRK_SCORE_5000);
        Serial.println("Point2");
        PlayBakedEffectOnce(normalHitEffectId);
      }
      else {
        PlayJackpotFeedback(jpScr[multiball], 19); // Bridge Jackpot
      }
      // Feedback observes the PRE-award Mayhem count, as on the loop.
      if (multiball != 0) ScoreJackpot(jpScr[multiball], jpBns[multiball]);
      delay(20);
    }

    if (*swFlag == 1 && millis() > *swT + 1000) {
      *swFlag = 0;
      if (multiball == 0) {
        *active = LOW;
      }
      leds[ledActA] = CRGB::Black;
      leds[ledActB] = CRGB::Black;
    }
  }
}

void BridgeLow() {
  // A ROLL A JOINT csak aktiv WEED + legalabb egy betarazott sor mellett
  // veszi at a kishidat. Ilyenkor nem ad ugyanarra a kapcsolozarasra normal
  // bridge/combo pontot. Multiballban a jackpot mindig elsobbseget elvez.
  if (RollJointLit()) {
    if (effect == LOW) {
      Blinktimer();
      if (ledState == HIGH) {
        leds[LED_LEFT_RAMP_1] = CRGB::Orange;
        leds[LED_LEFT_RAMP_2] = CRGB::Gold;
        leds[LED_LEFT_RAMP_AMBIENT] = CRGB(96, 24, 0);
      }
      else {
        leds[LED_LEFT_RAMP_1] = CRGB::Gold;
        leds[LED_LEFT_RAMP_2] = CRGB::Orange;
        leds[LED_LEFT_RAMP_AMBIENT] = CRGB(32, 8, 0);
      }
    }
    if (SimDigitalRead(bridgeLowSwitch) == LOW && BrdgLowSw == 0) {
      BrdgLowSw = 1;
      BrdgLowT = millis();
      RollJoint();
    }
    return;
  }

  //                                    mb: 0     1      2      3      4      5
  static const unsigned long jpScr[6] = { 5000, 10000, 15000, 20000, 25000, 30000 };
  static const unsigned long jpBns[6] = {  200,   200,   200,   200,   200,   200 };
  BridgeCommon(bridgeLowSwitch, &BrdgLowSw, &BrdgLowT, &BrdgLowActive,
               24, 25, 23, 17, &comboTimerH, &comboTimerL, 9,
               TRK_VO_CHONG_COMBO_A,
               "ComboChong", 9, 31, false, jpScr, jpBns, false,
               Scoring::HURRY_BRIDGE_LOW_POINTS, "Point5");   // 15000
}
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Bridge LOW Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Bridge HIGH
/////////////////////////////////////////////////
/////////////////////////////////////////////////
void BridgeHigh() {
  // A nagyhid mindig egy fokkal feljebb fizet a kishidnal. A 0. elem a
  // multiball NELKULI, sima "Point2" hidtalalat - az a hozza tartozo 5000-es
  // hanggal es videoval egyutt jar, ezert marad 5000.
  //                                    mb: 0     1      2      3      4      5
  static const unsigned long jpScr[6] = { 5000, 15000, 20000, 25000, 30000, 50000 };
  static const unsigned long jpBns[6] = {  200,   500,   500,   500,   500,   500 };
  boolean collectedExtraBall = CollectExtraBallLitAtHighRamp();
  BridgeCommon(bridgeHighSwitch, &BrdgHighSw, &BrdgHighT, &BrdgHighActive,
               36, 37, 50, 51, &comboTimerL, &comboTimerH, 36,
               TRK_VO_CHEECH_COMBO_A,
               "ComboCheech", 10, 32, collectedExtraBall, jpScr, jpBns, true,
               Scoring::HURRY_BRIDGE_HIGH_POINTS, "Point7");  // 25000
  // A lottery altal kigyujtott Extra Ball sajat, tartos high-ramp jelzest
  // kap a collectig; a 36-os baked effekt csak a kigyujtas pillanata.
  if (extraBallLit == HIGH && hurryUp == LOW && effect == LOW) {
    const boolean beat = ((millis() / 240UL) & 1U) == 0;
    leds[36] = beat ? CRGB(255, 35, 150) : CRGB(255, 180, 35);
    leds[37] = beat ? CRGB(255, 180, 35) : CRGB(255, 35, 150);
  }
}
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Bridge HIGH Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Add player
/////////////////////////////////////////////////
/////////////////////////////////////////////////
// Az AddPlayer() (start gombbal jatek kozben) megszunt: a jatekosok
// hozzaadasa a player select modban tortenik (intmMode, intmon == 3).
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Add Player Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////

/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// HurryUp
/////////////////////////////////////////////////
/////////////////////////////////////////////////

void ResetHurryUpLights() {
  hurryChaseStartedAt = millis();
  for (uint8_t i = 0; i < HURRY_ZONE_COUNT; i++) hurryHitAt[i] = 0;
}

void StopHurryUpLights() {
  hurryChaseStartedAt = 0;
  for (uint8_t i = 0; i < HURRY_ZONE_COUNT; i++) hurryHitAt[i] = 0;
}

void TriggerHurryHit(uint8_t zone) {
  if (hurryUp == HIGH && zone < HURRY_ZONE_COUNT) {
    hurryHitAt[zone] = millis();
  }
}

void RunUfoWheelChaseLights() {
  if (ufoWheelWaiting != HIGH || effect != HIGH || effectID != 15) return;
  if (ufoWheelChaseStartedAt == 0) ufoWheelChaseStartedAt = millis();

  const unsigned long now = millis();
  const uint_farptr_t ledBase = pgm_get_far_address(hurryPathLed);
  static const uint8_t trailBrightness[6] = { 255, 150, 88, 48, 24, 10 };
  uint8_t head = ((now - ufoWheelChaseStartedAt) / HURRY_CHASE_STEP_MS) %
                 HURRY_PATH_COUNT;

  // Ugy viselkedik, mint egy also reteg: csak a Wheel kocka fekete helyein
  // latszik at. A szines Wheel-pixeleket nem irja vagy fakitja felul.
  for (uint8_t trail = 0; trail < 6; trail++) {
    uint8_t pathIndex = (head + HURRY_PATH_COUNT - trail) % HURRY_PATH_COUNT;
    uint8_t led = pgm_read_byte_far(ledBase + pathIndex);
    if (leds[led] == CRGB::Black) {
      CRGB comet = CRGB(255, 72, 0);
      comet.nscale8_video(trailBrightness[trail]);
      leds[led] = comet;
    }
  }
}

void RunHurryUpLights() {
  if (hurryUp != HIGH) return;
  if (hurryChaseStartedAt == 0) ResetHurryUpLights();

  const unsigned long now = millis();
  const uint_farptr_t ledBase = pgm_get_far_address(hurryPathLed);
  const uint_farptr_t zoneBase = pgm_get_far_address(hurryPathZone);

  // A mod sajat utvonala sotet alaprol indul, igy a futofeny a korabbi
  // collection/progress lampak mellett is tisztan olvashato.
  for (uint8_t i = 0; i < HURRY_PATH_COUNT; i++) {
    leds[pgm_read_byte_far(ledBase + i)] = CRGB::Black;
  }

  // Borostyan comet: egy eros fej es ot fokozatosan halvanyulo farok.
  static const uint8_t trailBrightness[6] = { 255, 150, 88, 48, 24, 10 };
  uint8_t head = ((now - hurryChaseStartedAt) / HURRY_CHASE_STEP_MS) %
                 HURRY_PATH_COUNT;
  for (uint8_t trail = 0; trail < 6; trail++) {
    uint8_t pathIndex = (head + HURRY_PATH_COUNT - trail) % HURRY_PATH_COUNT;
    uint8_t led = pgm_read_byte_far(ledBase + pathIndex);
    CRGB comet = CRGB(255, 72, 0);
    comet.nscale8_video(trailBrightness[trail]);
    leds[led] += comet;
  }

  // Talalat: az egesz erintett palyaelem feheren felvillan, majd ciankekbe
  // hajolva 1,4 masodperc alatt simul vissza a chase-be.
  for (uint8_t zone = 0; zone < HURRY_ZONE_COUNT; zone++) {
    if (hurryHitAt[zone] == 0) continue;
    unsigned long age = now - hurryHitAt[zone];
    if (age >= HURRY_HIT_FADE_MS) {
      hurryHitAt[zone] = 0;
      continue;
    }
    uint8_t strength = 255 - (uint32_t)age * 255UL / HURRY_HIT_FADE_MS;
    CRGB flash = (age < 90UL) ? CRGB::White : CRGB(0, 190, 255);
    for (uint8_t i = 0; i < HURRY_PATH_COUNT; i++) {
      if (pgm_read_byte_far(zoneBase + i) == zone) {
        uint8_t led = pgm_read_byte_far(ledBase + i);
        leds[led] = blend(leds[led], flash, strength);
      }
    }
  }
}


void HurryUp()
{
  if (hurryUp == HIGH && millis() - HURRY_UP_DURATION_MS < hurryUpTimer)
  {
    if (hurryChaseStartedAt == 0) ResetHurryUpLights();
  }
  if (hurryUp == HIGH && millis() - HURRY_UP_DURATION_MS > hurryUpTimer)
  {
    hurryUp = LOW;
    Serial.println("HurryUp,0"); // a GUI leveszi a 2X-et
    effect = LOW;
    effectID = 0;
    StopHurryUpLights();
    StopHurryUpBakedOverlay();
    initlight = HIGH;
    Initlights();
    runLightStartLed = 68;
    wTrig.trackPause(TRK_MUS_HURRY);
    wTrig.trackResume(TRK_THEME);
    RestorePartyShotsForPlayer();
    SendPartyState();
  }



}


/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End HurrryUp Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////


/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// Tilt
/////////////////////////////////////////////////
/////////////////////////////////////////////////
void Tilt() {
    // No physical round to collect during summary or before an opening
    // serve. Keep the existing warning reset at the round boundary.
    if (!MayhemOwnsGameLifecycle() &&
        (summaryWaitActive || (firstplay && troughDelivery == TROUGH_IDLE))) return;
    const unsigned long now = millis();
    const boolean contactClosed = (SimDigitalRead(PIN_A12) == LOW);

    // Egy hosszan kilengo harang csak EGY warningot adhat. Uj warninghoz a
    // kontaktusnak elobb fel kell engednie, majd 750 ms-ig folyamatosan
    // nyitva kell maradnia. Ez a commercial "tilt debounce/settle" viselkedes.
    if (tiltContactLatched == HIGH) {
      if (contactClosed) {
        tiltOpenSince = 0;
      }
      else {
        if (tiltOpenSince == 0) {
          tiltOpenSince = now;
        }
        else if (now - tiltOpenSince >= TILT_SETTLE_MS) {
          tiltContactLatched = LOW;
          tiltOpenSince = 0;
        }
      }
    }

    if (contactClosed && tiltContactLatched == LOW) {
      tiltContactLatched = HIGH;
      tiltOpenSince = 0;
      tiltWarnings++;

      if (tiltWarnings <= TILT_WARNINGS_ALLOWED) {
        wTrig.trackPlayPoly(TRK_DANGER);
        wTrig.trackPlayPoly(TRK_MELLOWOUT);
        wTrig.trackPlayPoly(TRK_TILT1);
        StartFullBakedEffect(11, 3, LOW); // Danger: harom teljes Tilt-fenykor
        Serial.println(tiltWarnings == 1 ? "Danger" : "Danger2");
      }
    }

    if (tiltWarnings > TILT_WARNINGS_ALLOWED && ballTilted == LOW) {
        ballTilted = HIGH;
        DisableFlippers();
        wTrig.stopAllTracks();
        Serial.println("Tilt");
        wTrig.trackPlayPoly(TRK_TILT1);
        wTrig.trackPlayPoly(TRK_TILT2);
        wTrig.trackPlayPoly(TRK_TILT3);
        StartFullBakedEffect(11, 1, HIGH); // drainig vegtelen Tilt-feny
        ballsaversw = LOW;
        ballsavetimer = 0;
        ResetPendingBallSaves();
        maxBallSw = LOW;
        AutoKick = HIGH;
        AbortMunchiesForService();
        if (MayhemOwnsGameLifecycle()) FinishMayhemStage(LOW);
        WriteLoggedCoil(leftSlingshotCoil, LOW);
        WriteLoggedCoil(rightSlingshotCoil, LOW);
        StopUfoCoilPulse();
        WriteLoggedCoil(pop1Coil, LOW);
        WriteLoggedCoil(pop2Coil, LOW);
        WriteLoggedCoil(pop3Coil, LOW);
        WriteLoggedCoil(shooterlaneCoil, LOW);
        // The regular loop collects without blocking serial, switches or service.
        // A warning/allapot reset a kovetkezo golyo inittable() rutinjaban
        // tortenik. Addig maradjon reteszelve, nehogy ujra lefusson.
        tiltWarnings = TILT_WARNINGS_ALLOWED;
    }
}

void UpdateTiltCollection() {
  DisableFlippers();
  RunLightEffect();
  UpdateUfoCoilPulse();
  const unsigned long now = millis();
  const int sensor = sensorLogRaw[5];
  if (sensor < analogThreshold[5]) {
    if (ufoCoilPulseActive == LOW &&
        now - ufoCoilPulseStartedAt >= UFO_EJECT_REARM_MS) StartUfoCoilPulse();
  }
  else if (sensor >= analogThreshold[5] + UFO_RELEASE_HYSTERESIS &&
           ufoCoilPulseActive == LOW) {
    ufoshoot = 0;
    ufoDetectStartedAt = 0;
    ufoWheelWaiting = LOW;
  }
  // The common handler can launch an already issued ball, but tilt gates all
  // new stock feeds and saves. Its ordinary full-rack path settles the bonus.
  Ballhandler();
  if (MayhemOwnsGameLifecycle()) {
    const boolean collected = MayhemTroughStable();
    MayhemUpdate();
    if (collected) {
      StopFullBakedEffect();
      ballTilted = LOW; // Next Mayhem player must leave collection ownership.
    }
  }
}

void ResetTiltWarningsForBall() {
    tiltWarnings = 0;
    tiltOpenSince = 0;
    // Ha golyovaltaskor a harang meg eppen a gyurun van, ne kapjon az uj
    // jatekos azonnal fantom warningot: elobb varjuk meg a stabil felengedest.
    tiltContactLatched = (SimDigitalRead(PIN_A12) == LOW) ? HIGH : LOW;
}
/////////////////////////////////////////////////
/////////////////////////////////////////////////
//// End Tilt Rutin
/////////////////////////////////////////////////
/////////////////////////////////////////////////
