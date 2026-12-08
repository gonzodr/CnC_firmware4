// Kapcsolo-naplozas: el-vezerelt digitalis bemenet-figyeles.
//
// MIERT ALLAPOTVALTOZAST NAPLOZUNK
//   A SENSOR_LOG 10 Hz-cel ir. Egy atgurulo golyo erintkezese viszont
//   rovidebb lehet 100 ms-nal, igy ket kor koze eshetne es nyomtalanul
//   eltunne - pont az a fajta esemeny, amiert a naplo keszul. A fociklus
//   altal eszlelt zarasokat es nyitasokat kuldjuk; nyugalomban nulla soros
//   forgalmat termel. Ez polling, nem hardveres megszakitas: ket fociklus
//   koze eso rovid impulzus tovabbra is kimaradhat.
//
// MIERT A LABSZAM AZ AZONOSITO, ES NEM EGY INDEX
//   A labszam a hardver igazsaga. Ha valaki atkot egy kapcsolot, a naplo
//   attol meg pontosan azt rogziti, ami tortent, es a GUI oldali
//   nevtablazat elcsuszasa is kiderul. Egy puszta index csendben hazudna.
//
// KOLTSEG
//   Jatekban ugyanez a scan figyeli a palyaaktivitas jeleit a labdakereseshez.
//   Legfeljebb 5 ms-onkent 34 digitalRead, a fociklus tenyleges utemeben.
//   A minimum idokoz nem debounce es nem garantalt mintaveteli periodus;
//   az eszlelt perges is megjelenhet, es egy lassu fociklus rovid allapotot
//   kihagyhat. A log igy a firmware altal eszlelt bemeneteket mutatja.
//
// A SimDigitalRead()-et hasznaljuk, nem a digitalRead()-et, hogy a
// szimulacios mod (f_sim_mode.ino) alatt is mukodjon a naplozas.

const uint8_t SWITCH_LOG_PINS[] PROGMEM = {
   4,  // rightSlingshotSwitch
   7,  // chongSwitch
   8,  // d8
   9,  // d9
  10,  // d10 (FIGYELEM: az a10 ugyanez a lab, ket kulonbozo pinMode-dal)
  11,  // d11
  12,  // cheechSwitch
  13,  // shooterLaneSwitch
  14,  // cncLetterC1st
  15,  // cncLetterN
  16,  // fishTankSwitch1
  17,  // fishTankSwitch2
  22,  // daveLaneSwitchV
  23,  // daveLaneSwitchE
  25,  // cncLetterC3rd
  26,  // rightflipperButton
  27,  // leftFlipperButton
  30,  // loopSwitchTop
  31,  // leftSlingshotSwitch
  34,  // pop1Switch
  35,  // pop2Switch
  38,  // spinnerSwitch
  39,  // pop3Switch
  40,  // gateSwitch3
  43,  // loopSwitchSide
  44,  // gateSwitch2
  45,  // gateSwitch1
  47,  // startButton
  49,  // daveLaneSwitchD
  50,  // daveLaneSwitchA
  51,  // ballShooterButton
  52,  // bridgeHighSwitch
  53,  // bridgeLowSwitch
  PIN_A12  // Tilt SW
};
const uint8_t SWITCH_LOG_COUNT = sizeof(SWITCH_LOG_PINS);
const unsigned long SWITCH_LOG_SCAN_MS = 5UL;

boolean switchLogEnabled = LOW;
boolean switchScanReady = LOW;
unsigned long switchLogLastScanAt = 0;
uint8_t switchLogState[(sizeof(SWITCH_LOG_PINS) + 7) / 8];

static uint8_t SwitchLogPin(uint8_t i) {
  return pgm_read_byte(&SWITCH_LOG_PINS[i]);
}

static boolean SwitchLogStoredBit(uint8_t i) {
  return (switchLogState[i >> 3] >> (i & 7)) & 1;
}

static void SwitchLogSetBit(uint8_t i, boolean value) {
  if (value) switchLogState[i >> 3] |= (uint8_t)(1 << (i & 7));
  else       switchLogState[i >> 3] &= (uint8_t)~(1 << (i & 7));
}

void StartSwitchLog() {
  // A kiindulo allapotot nem eleg eltarolni, ki is kell kuldeni. Enelkul a
  // naplo elejen nem lehetne tudni, mi volt MAR zarva a kezdes pillanataban,
  // es egy kesobbi nyitas-esemenyhez hianyozna a parja - a rekonstrukcio
  // ott azonnal elcsuszna.
  Serial.print(F("SWITCH_LOG,STARTED"));
  for (uint8_t i = 0; i < SWITCH_LOG_COUNT; i++) {
    uint8_t pin = SwitchLogPin(i);
    boolean value = (SimDigitalRead(pin) == HIGH);
    SwitchLogSetBit(i, value);
    Serial.print(',');
    Serial.print(pin);
    Serial.print(':');
    Serial.print(value ? 1 : 0);
  }
  Serial.println();
  switchLogEnabled = HIGH;
  switchScanReady = HIGH;
  switchLogLastScanAt = 0;
}

void StopSwitchLog() {
  switchLogEnabled = LOW;
  Serial.println(F("SWITCH_LOG,STOPPED"));
}

void ServiceSwitchLog() {
  const bool observePlayfield = intmon == 0;
  if (!switchLogEnabled && !observePlayfield) {
    switchScanReady = LOW;
    return;
  }
  unsigned long now = millis();
  if (switchLogLastScanAt != 0 && now - switchLogLastScanAt < SWITCH_LOG_SCAN_MS) {
    return;
  }
  switchLogLastScanAt = now;
  for (uint8_t i = 0; i < SWITCH_LOG_COUNT; i++) {
    uint8_t pin = SwitchLogPin(i);
    boolean value = (SimDigitalRead(pin) == HIGH);
    if (switchScanReady && value == SwitchLogStoredBit(i)) continue;
    SwitchLogSetBit(i, value);
    if (!switchScanReady) continue;
    if (observePlayfield && !value) ObserveBallSearchSwitch(pin, now);
    if (!switchLogEnabled) continue;
    // SW,<lab>,<allapot>,<firmware ms>
    Serial.print(F("SW,"));
    Serial.print(pin);
    Serial.print(',');
    Serial.print(value ? 1 : 0);
    Serial.print(',');
    Serial.println(now);
  }
  switchScanReady = HIGH;
}
