////////////////////////////////////////////////////////////////////////////
//// ANALOG BEMENET-TESZT + EEPROM-BAN TAROLT KUSZOBERTEKEK
////////////////////////////////////////////////////////////////////////////
//
// Miert: a golyoerzekelo infra-szenzorok kuszobe korabban be volt egetve a
// kodba (< 100). Minden hangolashoz ujra kellett flashelni a firmware-t.
// Mostantol szenzoronkent kulon kuszob van, az EEPROM-ban tarolva: a Pi
// szerviz menuje irja, a firmware bootkor olvassa. Uj kuszob = nincs flash.
//
// A Pi szerviz menuje ezt a protokollt hasznalja (mind \n-nel zarva):
//   AT,START            -> AT_INFO,<db>,<nev1>,...,<nevN>  majd folyamatos
//                          AT_VAL,<e1>,...,<eN> (kb. 5 Hz), amig STOP nem jon
//   AT,STOP             -> AT_STOPPED
//   AT,GET              -> AT_THR,<k1>,...,<kN>
//   AT,SAVE,<k1>,...,<kN> -> AT_SAVED          (egyetlen EEPROM-mentes;
//                            START utan vagy egy nyugtazott STOP utan is jo)
//                            AT_ERR,RANGE       (rossz darabszam/ertek)
//   Ha nem attract/szerviz modban vagyunk: AT_ERR,BUSY (lasd lentebb).
//
// BIZTONSAG: a teszt attractbol vagy a GUI szervizmenujebol indithato.
// Jatek kozbeni szervizbelepesnel elobb megvarja a drain veget. Aktiv
// jatekban visszautasitjuk; a stream magatol is leall modvaltaskor vagy ha
// a Pi elnemul (AT_STREAM_TIMEOUT_MS).

#include <EEPROM.h>

// --- Szenzortabla -------------------------------------------------------
// UJ SZENZOR FELVETELE: egyetlen sor ide, semmi mas. A darabszam, az
// EEPROM-blokk merete es a Pi-nek kuldott nevlista mind ebbol szarmazik.
struct AnalogSensor {
  uint8_t pin;
  const char* name;
};

static const AnalogSensor ANALOG_SENSORS[] = {
  { PIN_A0, "Ballstack 1" },
  { PIN_A1, "Ballstack 2" },
  { PIN_A2, "Ballstack 3" },
  { PIN_A3, "Ballstack 4" },
  { PIN_A4, "Ballstack 5" },
  { PIN_A5, "VUK1" },
};

#define ANALOG_SENSOR_COUNT (sizeof(ANALOG_SENSORS) / sizeof(ANALOG_SENSORS[0]))

// Az elso ot szenzor a golyotarolo (ball1..ball5), a hatodik az UFO/VUK.
// A VUK indexere a tobbi modul is igy hivatkozik: analogThreshold[5].
#define ANALOG_VUK_INDEX 5

// Alapertekek, ha az EEPROM-ban nincs ervenyes rekord. A golyotarolo
// infra-szenzorainak alapja 30; a VUK megtartja a korabbi, bedrotozott
// 100-at, mert annak a hangolasat nem kertek valtozni.
#define ANALOG_DEFAULT_BALLSTACK  30
#define ANALOG_DEFAULT_VUK       100

// Fuggveny es nem const tomb: az AVR-en egy const tomb RAM-ot foglalna,
// abbol pedig eppen nincs sok (lasd l_ram_watch.ino).
static uint16_t AnalogDefaultThreshold(uint8_t index) {
  return (index == ANALOG_VUK_INDEX) ? ANALOG_DEFAULT_VUK
                                     : ANALOG_DEFAULT_BALLSTACK;
}

uint16_t analogThreshold[ANALOG_SENSOR_COUNT];

// --- EEPROM ------------------------------------------------------------
// Elrendezes a 0. cimtol:
//   0: 'C'  1: 'T'      magic
//   2: verzio (2; az 1-es rekordot egyszer atalakitjuk)
//   3: szenzorszam
//   4..: uint16 kuszob (little endian) szenzoronkent
//   utolso: checksum (az elozo byte-ok osszege, 8 biten)
#define AT_EE_ADDR      0
#define AT_EE_MAGIC0    'C'
#define AT_EE_MAGIC1    'T'
#define AT_EE_VERSION   2
#define AT_EE_VERSION_LEGACY 1   // a 90-es kuszoboket tartalmazo rekord
#define AT_EE_HEADER    4
#define AT_EE_SIZE      (AT_EE_HEADER + 2 * ANALOG_SENSOR_COUNT + 1)

static uint8_t AnalogEepromChecksum() {
  uint8_t sum = 0;
  for (uint16_t i = 0; i < AT_EE_SIZE - 1; i++) sum += EEPROM.read(AT_EE_ADDR + i);
  return sum;
}

void AnalogThresholdsSave() {
  EEPROM.update(AT_EE_ADDR + 0, AT_EE_MAGIC0);
  EEPROM.update(AT_EE_ADDR + 1, AT_EE_MAGIC1);
  EEPROM.update(AT_EE_ADDR + 2, AT_EE_VERSION);
  EEPROM.update(AT_EE_ADDR + 3, (uint8_t)ANALOG_SENSOR_COUNT);
  for (uint8_t i = 0; i < ANALOG_SENSOR_COUNT; i++) {
    EEPROM.update(AT_EE_ADDR + AT_EE_HEADER + 2 * i, (uint8_t)(analogThreshold[i] & 0xFF));
    EEPROM.update(AT_EE_ADDR + AT_EE_HEADER + 2 * i + 1, (uint8_t)(analogThreshold[i] >> 8));
  }
  EEPROM.update(AT_EE_ADDR + AT_EE_SIZE - 1, AnalogEepromChecksum());
}

// Egy EEPROM-rekord beolvasasa a megadott verzioszamra. HIGH, ha a rekord
// ervenyes volt: a magic, a verzio, a szenzorszam ES a checksum is egyezik.
// Csak ervenyes rekordbol veszunk at erteket, kulonben az out erintetlen.
static boolean AnalogThresholdsReadRecord(uint8_t version, uint16_t* out) {
  if (EEPROM.read(AT_EE_ADDR + 0) != AT_EE_MAGIC0) return LOW;
  if (EEPROM.read(AT_EE_ADDR + 1) != AT_EE_MAGIC1) return LOW;
  if (EEPROM.read(AT_EE_ADDR + 2) != version) return LOW;
  if (EEPROM.read(AT_EE_ADDR + 3) != (uint8_t)ANALOG_SENSOR_COUNT) return LOW;
  if (EEPROM.read(AT_EE_ADDR + AT_EE_SIZE - 1) != AnalogEepromChecksum()) return LOW;

  for (uint8_t i = 0; i < ANALOG_SENSOR_COUNT; i++) {
    uint16_t lo = EEPROM.read(AT_EE_ADDR + AT_EE_HEADER + 2 * i);
    uint16_t hi = EEPROM.read(AT_EE_ADDR + AT_EE_HEADER + 2 * i + 1);
    uint16_t v = lo | (hi << 8);
    if (v <= 1023) out[i] = v;   // 10 bites ADC
  }
  return HIGH;
}

// Bootkor hivjuk. Ha az EEPROM ures vagy serult (elso inditas uj panelen,
// szenzorszam-valtozas), a bedrotozott alapertekek lepnek eletbe.
//
// EGYSZERI ATALAKITAS (v1 -> v2, 2026-12-04): a gepen a golyotarolo kuszobei
// 90-en alltak, az uj alapertek 30. Ezt puszta konstans-cserevel NEM lehet
// elerni: a kuszobok az EEPROM-ban laknak, es az felulirja a kodban megadott
// alapertekeket - flashelesre egyaltalan nem valtozna semmi. Ezert a regi
// rekordot egyszer atalakitjuk. A golyotarolo az uj alapertekre all, a VUK
// viszont MEGORZI a gepen behangolt erteket, mert azt nem kertek valtozni.
// Az atalakitas utan a szerviz menu tovabbra is szabadon hangol, es a
// hangolt erteket semmi nem lapitja vissza: a mar v2-es rekordot
// erintetlenul olvassuk.
void AnalogThresholdsLoad() {
  for (uint8_t i = 0; i < ANALOG_SENSOR_COUNT; i++) {
    analogThreshold[i] = AnalogDefaultThreshold(i);
  }

  if (AnalogThresholdsReadRecord(AT_EE_VERSION, analogThreshold)) return;

  uint16_t elozo[ANALOG_SENSOR_COUNT];
  for (uint8_t i = 0; i < ANALOG_SENSOR_COUNT; i++) {
    elozo[i] = AnalogDefaultThreshold(i);
  }
  if (AnalogThresholdsReadRecord(AT_EE_VERSION_LEGACY, elozo)) {
    analogThreshold[ANALOG_VUK_INDEX] = elozo[ANALOG_VUK_INDEX];
    AnalogThresholdsSave();  // v2 rekord: az atalakitas nem fut ujra
  }
}

// Az AVR ADC multiplexere csatornavaltas utan zajos elso mintat adhat. Az
// elso olvasast eldobjuk, majd het mintabol mediant veszunk. Ez a rovid,
// nagy amplitudoju tuskeket sokkal jobban elnyomja, mint egy egyszeru atlag,
// de nem blokkolja a fo loopot ugy, mint egy tobb szaz mintas meres.
// A SIM_MODE-ban minden minta ugyanaz, igy a probapadi mukodes valtozatlan.
int AnalogSensorReadStable(uint8_t pin) {
  SimAnalogRead(pin);
  int samples[7];
  for (uint8_t i = 0; i < 7; i++) {
    samples[i] = SimAnalogRead(pin);
  }
  for (uint8_t i = 1; i < 7; i++) {
    int value = samples[i];
    int8_t j = (int8_t)i - 1;
    while (j >= 0 && samples[j] > value) {
      samples[j + 1] = samples[j];
      j--;
    }
    samples[j + 1] = value;
  }
  return samples[3];
}

// --- Teszt-mod ---------------------------------------------------------
#define AT_STREAM_INTERVAL_MS  200UL     // ~5 Hz
#define AT_STREAM_TIMEOUT_MS   600000UL  // 10 perc utan magatol leall

bool analogTestActive = false;
static unsigned long analogTestLastSend = 0;
static unsigned long analogTestStarted = 0;

static void AnalogTestSendInfo() {
  Serial.print("AT_INFO,");
  Serial.print((int)ANALOG_SENSOR_COUNT);
  for (uint8_t i = 0; i < ANALOG_SENSOR_COUNT; i++) {
    Serial.print(',');
    Serial.print(ANALOG_SENSORS[i].name);
  }
  Serial.println();
}

static void AnalogTestSendThresholds() {
  Serial.print("AT_THR");
  for (uint8_t i = 0; i < ANALOG_SENSOR_COUNT; i++) {
    Serial.print(',');
    Serial.print(analogThreshold[i]);
  }
  Serial.println();
}

static void AnalogTestSendValues() {
  Serial.print("AT_VAL");
  for (uint8_t i = 0; i < ANALOG_SENSOR_COUNT; i++) {
    Serial.print(',');
    Serial.print(AnalogSensorReadStable(ANALOG_SENSORS[i].pin));
  }
  Serial.println();
}

void StopAnalogTest() {
  if (!analogTestActive) return;
  analogTestActive = false;
  Serial.println("AT_STOPPED");
}

boolean AnalogTestModeAllowed() {
  // A GUI szervizmenuje intmon=4. Jatek kozbeni szervizbelepesnel elobb
  // varjuk meg a golyok visszatereset; attractbol nyitott menuben azonnal jo.
  return intmon == 1 || (intmon == 4 && serviceAbortActive == LOW);
}

// A loop()-bol hivjuk minden korben.
void AnalogTestPoll() {
  if (!analogTestActive) return;

  // A gep kilepett az attractbol (jatek indult) vagy lejart a biztonsagi
  // ido: a stream nem maradhat vegtelenul bekapcsolva.
  if (!AnalogTestModeAllowed() ||
      millis() - analogTestStarted > AT_STREAM_TIMEOUT_MS) {
    StopAnalogTest();
    return;
  }

  if (millis() - analogTestLastSend >= AT_STREAM_INTERVAL_MS) {
    analogTestLastSend = millis();
    AnalogTestSendValues();
  }
}

// "AT,..." parancsok. A kozos, nem-blokkolo sorolvasobol hivja
// a HandleControlCmd (lasd d_light_effects.ino).
void HandleAnalogTestCmd(const char* s) {
  const char* arg = s + 3;   // "AT," utan

  if (!strncmp(arg, "START", 5)) {
    if (!AnalogTestModeAllowed()) { Serial.println("AT_ERR,BUSY"); return; }
    analogTestActive = true;
    analogTestStarted = millis();
    analogTestLastSend = 0;
    AnalogTestSendInfo();
    AnalogTestSendThresholds();
    return;
  }

  if (!strncmp(arg, "STOP", 4)) {
    analogTestActive = false;      // csendben: a Pi ugyis kilep
    Serial.println("AT_STOPPED");
    return;
  }

  if (!strncmp(arg, "GET", 3)) {
    AnalogTestSendThresholds();
    return;
  }

  if (!strncmp(arg, "SAVE,", 5)) {
    // A GUI a biztos EEPROM-iras erdekeben elobb STOP-ot kuld, majd csak az
    // AT_STOPPED nyugtazas utan SAVE-et. Ezert a mentesnek leallitott stream
    // mellett is ervenyesnek kell lennie; attractban vagy szervizben engedjuk.
    if (!AnalogTestModeAllowed()) {
      Serial.println("AT_ERR,BUSY");
      return;
    }

    char work[64];
    strncpy(work, arg + 5, sizeof(work) - 1);
    work[sizeof(work) - 1] = '\0';
    uint16_t staged[ANALOG_SENSOR_COUNT];
    char* token = strtok(work, ",");
    for (uint8_t i = 0; i < ANALOG_SENSOR_COUNT; i++) {
      if (token == NULL) { Serial.println("AT_ERR,RANGE"); return; }
      char* endp;
      long value = strtol(token, &endp, 10);
      if (*endp != '\0' || value < 0 || value > 1023) {
        Serial.println("AT_ERR,RANGE");
        return;
      }
      staged[i] = (uint16_t)value;
      token = strtok(NULL, ",");
    }
    if (token != NULL) { Serial.println("AT_ERR,RANGE"); return; }

    // Csak teljesen ervenyes csomag utan irunk RAM-ba es EEPROM-ba.
    for (uint8_t i = 0; i < ANALOG_SENSOR_COUNT; i++) {
      analogThreshold[i] = staged[i];
    }
    ResetTroughSensorFilters();
    AnalogThresholdsSave();
    Serial.println("AT_SAVED");
    return;
  }

  Serial.println("AT_ERR,CMD");
}
