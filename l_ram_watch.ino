// RAM-figyelo: mennyi SRAM maradt valojaban, a gepen mert szammal.
//
// MIERT KELL
//   A fordito ket szamot mond: a globalisok meretet (most 5134 byte) es a
//   maradekot (3058 byte). A maradekbol viszont a STACK es a lokalis
//   valtozok elnek, es azt a forditi NEM tudja megmondani, mert futasidoben
//   derul ki, melyik hivasi lanc a legmelyebb. Ha a stack benyul a
//   globalisok tetejere, nincs hibauzenet: csendben felulir egy jatekallapot
//   valtozot, es a tunet random fagyas vagy hibas tekercs lesz, nem egy
//   szep "out of memory". Ez az egyetlen hibaosztaly ebben a firmwareben,
//   amit se a fordito, se a tesztek nem latnak.
//
// HOGYAN MERUNK (stack painting)
//   A setup() legelejen a szabad terulet minden byte-jat felirjuk egy
//   kanari-mintaval. Amit a stack kesobb megerint, azt felulirja. A
//   globalisok tetejetol folyamatosan ep kanarik SZAMA = ennyi byte-ot nem
//   hasznalt soha senki, vagyis ez a valaha mert legkisebb szabad hely.
//
//   Ez becsles ket iranyban is ovatos-pontatlan: ha egy valodi stack-byte
//   veletlenul eppen 0xC5, a futas tovabb szamol, es a jelentett szabad
//   hely nagyobb lesz a valosnal. A nagysagrend viszont igy is hasznalhato,
//   es a trend (romlik-e verziok kozott) pontosan latszik.
//
//   Szandekosan NEM a .init1 szekcioban festunk, pedig az pontosabb lenne.
//   Ott meg nincs beallitva a stack pointer, ezert csak inline assemblyvel
//   lehet biztonsagosan megoldani - egy elirassal pedig a firmware be sem
//   bootolna. A setup() elejerol festve a lefedetlen resz csak a setup()
//   sajat kerete (19 byte) es a main() kerete, azaz pont a terulet TETEJE,
//   amit soha nem akarunk merni. Amit merni akarunk - hogy mennyire kozelit
//   a stack a globalisokhoz - teljesen le van fedve.
//
// KOLTSEG
//   A festes egyszeri, bootkor. A beolvasas maximum felmasodpercenkent fut
//   egy byte-osszehasonlitasos vegigjarassal (~3000 lepes, kb. 0,5 ms), es
//   a sorosra csak akkor szolal meg, ha a melypont legalabb RAM_WATCH_STEP
//   byte-tal rosszabb az eddig jelentettnel. Nyugalomban nulla forgalom.
//
// KIMENET
//   "RAM,<valaha_legkisebb_szabad>,<most_szabad>" - mindket szam byte-ban.
//   A serial_reader minden bejovo sort a teljes session-naploba ir, igy ez
//   utolag visszakeresheto anelkul, hogy a GUI-t hozza kellene igazitani.
//   A "RAM?" parancs kikenyszerit egy azonnali jelentest.

#define RAM_WATCH_CANARY 0xC5
#define RAM_WATCH_MARGIN 96   // ennyi byte-ot hagyunk a sajat keretunk alatt
#define RAM_WATCH_STEP   64   // ennyi romlas alatt nem zajongunk
#define RAM_WATCH_PERIOD 500UL

extern uint8_t _end; // a .bss vege = a globalisok teteje (avr-libc szimbolum)

uint16_t ramWatchPainted = 0;      // ennyi byte-ot festettunk be bootkor
uint16_t ramWatchReported = 0xFFFF; // utoljara jelentett melypont
uint32_t ramWatchNextScan = 0;      // millis()-alapu, szandekosan fix szelessegu

// A tiszta szamolas kulon all, hogy a hoszt-forditoval, igazi RAM nelkul is
// tesztelheto legyen (test/run_ram_watch.py).
uint16_t RamWatchCanaryRun(const uint8_t* base, uint16_t len) {
  uint16_t n = 0;
  while (n < len && base[n] == RAM_WATCH_CANARY) {
    n++;
  }
  return n;
}

// A setup() LEGELSO sorakent hivando, meg a konyvtarak initje elott.
void RamWatchPaint() {
  uint8_t marker;                        // kozel a jelenlegi stack-tetohoz
  uint8_t* top = &marker - RAM_WATCH_MARGIN;
  uint8_t* p = &_end;
  uint16_t n = 0;
  // MIERT ALL A MEGSZAKITAS: a Timer0 ora mar jar, amikor a setup() elindul.
  // Egy kozbejovo megszakitas a stack-pointer ALA menti a regisztereit es a
  // visszateresi cimet - eppen abba a savba, amit itt felulirunk. Ez bootkor
  // random osszeomlast okozna. A festes alatt ezert egyaltalan nem engedunk
  // megszakitast; ~1 ms, meg a jatek es a hang initje elott, egy millis()
  // tick a teljes vesztesege. A RAM_WATCH_MARGIN emellett is megmarad.
  noInterrupts();
  while (p < top) {
    *p = RAM_WATCH_CANARY;
    p++;
    n++;
  }
  interrupts();
  ramWatchPainted = n;
}

// Pillanatnyi szabad hely: a stack teteje es a globalisok teteje kozti res.
uint16_t RamWatchFreeNow() {
  uint8_t marker;
  return (uint16_t)(&marker - &_end);
}

// A valaha mert legkisebb szabad hely.
uint16_t RamWatchMinFree() {
  if (ramWatchPainted == 0) {
    return 0;
  }
  return RamWatchCanaryRun(&_end, ramWatchPainted);
}

void RamWatchPrint() {
  Serial.print(F("RAM,"));
  Serial.print(RamWatchMinFree());
  Serial.print(',');
  Serial.println(RamWatchFreeNow());
}

// A loop()-bol hivando. Csak uj melypontnal szolal meg.
void RamWatchReport() {
  if (ramWatchPainted == 0) {
    return; // a festes kimaradt, nincs mit merni - inkabb csendben vagyunk
  }
  uint32_t now = millis();
  // Elojeles 32 bites kivonas: a millis() 49,7 naponkenti atfordulasa
  // igy sem fagyasztja le a merest. A fix szelessegu tipus azert kell, hogy
  // a hoszt-forditoval futo teszt ugyanezt az aritmetikat lassa.
  if (ramWatchNextScan != 0 && (int32_t)(now - ramWatchNextScan) < 0) {
    return;
  }
  ramWatchNextScan = now + RAM_WATCH_PERIOD;

  // A melypont monoton csokken, ezert a kivonas sosem fordul at.
  uint16_t minFree = RamWatchMinFree();
  if (ramWatchReported - minFree < RAM_WATCH_STEP) {
    return;
  }
  ramWatchReported = minFree;
  RamWatchPrint();
}

// A "RAM?" parancsra adott azonnali valasz, a lepteto kapu nelkul.
void RamWatchForceReport() {
  if (ramWatchPainted == 0) {
    Serial.println(F("RAM,0,0"));
    return;
  }
  uint16_t minFree = RamWatchMinFree();
  if (minFree < ramWatchReported) {
    ramWatchReported = minFree;
  }
  RamWatchPrint();
}
