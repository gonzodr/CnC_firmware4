# Refaktor-tesztpad (regressziós háló)

## Ballstack: elvi modell, fizikai szimuláció és mutációk

`py -3.12 -B test/run_ballstack_model.py --seeds 10000 --mutation-seeds 200 --mutations`

Linuxon/macOS-en `python3` használható GCC/Clang fordítóval. Windows alatt
Visual Studio 2022 Community vagy GCC/Clang szükséges. A 32 bites `millis()`
átfordulási esetek akkor futnak, ha a natív `unsigned long` is 32 bites
(Windows/MSVC); a többi eset ettől függetlenül fut.

Ez elemző tesztpad: a jelenlegi firmware ismert eltéréseit is kimutatja,
ezért sikertelen alapesetnél **1** a kilépési kód. A programhiba vagy
fordítási hiba külön eredmény, nem sikeresen észlelt mutáns.

A futtató a valódi, módosítatlan `Ballhandler`, `Ballsave`, `Multiball`,
`Tilt`, kiadási és tárérzékelési függvényeket fordítja be. A tár,
adagolási út, kilövősáv, pálya, UFO és visszaút egy külön fizikai modell;
a kimeneti parancs csak későbbi mozgást ütemez. Az elvárt eredményt a
fizikai készlet, a kiadási engedély és a mentési igény adja, nem a
firmware `BIS` értéke. A pontozási, fény- és hanghatások helyettesítettek.

Lefedés:

- Normál indítás és körváltás, summary-kapu, extra ball, game over;
  két–öt golyós feltöltés, többes visszatérés és mentés.
- Gyenge kilövés, visszagurulás, kiadás közbeni visszatérés, UFO-tartás,
  minigame alatti visszatérés és folytatás, Mayhem életciklus-tulajdonlás.
- Nyomva tartott kilövőgomb, lassú adagolás és visszagurulás együtt,
  mentési időhatár, tiltelt begyűjtés és időszámláló-átfordulás.
- Mind a 102 megengedett fizikai helyeloszlásból induló 2244 kombináció:
  célgolyószám 1–5, mentés be/ki, illetve külön begyűjtési cél;
  két ütemezési/adagolási profil. Ezek tudatosan előállított kezdeti
  állapotok, nem az összes belső firmware-állapot elérhetőségi bizonyítása.
- Rögzített magokkal reprodukálható véletlen menetek, külön tartott és
  elengedett kilövőgombbal. A mutánsok ugyanezeknek rövidebb, rögzített
  részhalmazát és a teljes determinisztikus/mátrix tesztkészletet kapják.

A normál zajprofil: foglalt ADC 0–4, üres 180–380, fizikai mozgás utáni
legfeljebb 30 ms rendezetlen tárkép, kilövősáv-kontaktus változása utáni
legfeljebb 20 ms pergés; változó 5–30 ms főciklus, 10–39 ms kiadási
késés, 60–1459 ms sávba érés, 60–149 ms kilövési mozgás, 40–739 ms
visszatérés, esetenként egy gyenge kilövés. A fix stresszesetek 2 ms-os
ciklust, 1,9 másodperces sávba érést, illetve átforduláskor 100 ms-os
cikluskihagyást is vizsgálnak. Ezek választott teszthatárok; nem mért
kabinet-hibaarányok. Az ADC a mediánolvasó helyettesített kimenete.
Tartós hibás szenzorjelet a teszt nem injektál.

A `policy_*` esetek elkülönített, javasolt szabályt ellenőriznek: a
védelem alatt már jelzett DAVE-mentés nem veszhet el átmeneti tiltás vagy
későbbi lejárat miatt. A középső drain elvesztési időpontját a firmware
önmagában nem ismeri; abból nem készítünk megfigyelhetetlen követelményt.

A 28 mutáció csak ideiglenes forrásmásolatot módosít. Mutáns csak akkor
„killed”, ha legalább egy **eredetileg sikeres** ellenőrzés elbukik vele;
a már ismert hibák nem növelik a mutációs eredményt. A túlélő mutáns
jelenthet redundáns feltételt vagy hiányzó megkülönböztető tesztet;
önmagában egyik sem bizonyított. A túlélők névsora is a jelentés része.

Kimenet: `logs/ballstack-model/report.json`, külön alapeset- és mutánsnaplók,
az első hibás eseménysor és a reprodukáláshoz szükséges mag/kezdeti állapot.
A könyvtár gitből kizárt. A teszt nem ír firmware-t, EEPROM-ot, GUI-t vagy
soros portot. A teljes GUI-protokoll, a valódi minigame/Mayhem koordinátor,
a CoilGuard ISR és a fizikai mechanika együttműködése nincs teljes egészében
ebben a natív tesztpadban; ezekhez külön regresszió és kabinetteszt kell.

A firmware alrendszerenkénti refaktorjához: minden változtatás után a
tesztpadi Mega SIM-demója ugyanazt a soros eseménysort kell adja, mint a
`golden_demo.events.txt` referencia. Ha a diff üres, a refaktor
bizonyítottan megőrizte a viselkedést.

## Ballstack javítás: mentési igények és begyűjtés

A DAVE-esemény és a minősített tár-visszatérés megszerzett mentési igényt
hozhat létre. A közös kiadási ág sikeres induláskor költ el egy igényt;
a mentési idő lejárata csak az új jogosultságokat tiltja. A külön
`expectedSidelaneReturns` számláló párosítja az előre kért DAVE-cseréhez
később beérkező golyót, így ugyanaz a veszteség nem kap két cserét.
Az igények új labdánál, új játéknál, tilt, szerviz és Mayhem-begyűjtés
kezdetén törlődnek. Az időzítő nulláról indulásának korábbi inaktív
jelentése változatlan.

A tár visszatéréseinek könyvelése a kilövősáv/UFO átmeneti tiltása alatt
is folytatódik, ha már van igazolt kiadási alapállapot. A tiltás továbbra
is megakadályozza a téves labdavéget. Az általános utánpótlás mindig
figyelembe veszi a célgolyószámot; egy teljes tár nem jelent öt mentési
igényt egygolyós játékban.

A kiadások közötti mechanikai védelmi idő 2 s (korábban 1,2 s); ez a
1,9 s-os lassú adagolás és visszagurulás együttes tesztesetét is lefedi.
Ez véges mechanikai feltételezés, nem tetszőleges ideig a pályán kívül
rekedt golyó felismerése. Az első kiadás nem kap 2 s-os késleltetést;
a következő kiadás és a drain várja meg ezt az időt. A kézi újrapróbálás
legalább 3 s elteltével, csak olyan kiadáshoz adhat új impulzust, amelynél
még egyáltalán nem láttunk kilövősáv-kontaktust. Egy foglalt sáv és egy
gyenge kilövés nem indít új tárimpulzust.

Tiltkor a főciklus a már kiadott golyókat gyűjti: új tárkiadás nincs,
a kilövősáv automatikusan ürül, az UFO 50 ms-os impulzusokkal, legalább
3 s-os újrapróbálási szünettel enged el. A karok azonnal lekapcsolnak.
A normál körvégi bónuszkezelés, illetve a Mayhem saját játékosváltása
marad az életciklus tulajdonosa. A kilövőimpulzus eltelt időt használ,
így `millis()`-átfordulás és cikluskihagyás együtt sem hagyja benn a
kilövés állapotát.

## Flipperkarok játékállapot szerinti tiltása

`python -B test/run_flipper_safety.py` a firmware valódi flipperkezelőit
fordítja és futtatja tartott gombokkal. Lefedi a drain utáni ugyanazon
ciklusban történő visszakapcsolást, a summary/ACK/várakozás állapotokat,
game overt, névbevitelt, attractot, játékosválasztást, szervizt, tiltet és
minigame-et. A tiltás mindkét kimenetet és belső bekapcsolási jelzőt törli,
a főciklus elején és végén is érvényesül. Aktív normál játékban és a
Mayhem játszható átmeneteiben továbbra is tarthatók a karok; nem kaptak
CoilGuard-időkorlátot. Fizikai teszt: mindkét gombot tartva drain, summary,
majd game over után is le kell ejteniük a karoknak.

## Előfeltétel: determinizmus

A SIM-init fix `randomSeed()`-et állít (`0xC0FFEE`), így a demó minden
lefutása BITRE azonos. Enélkül a 6 `random()`-hívás miatt a diff zajos
lenne. (Éles buildben — SIM_MODE ki — nincs seed, marad a változatosság.)

## Egy iteráció (a Pi-n)

```bash
# 1. refaktor a forrasban (F: gepen), commit+push
# 2. Pi: pull + flash a padra
cd ~/CnC_firmware4 && git pull && bash test/flash_sim.sh
# 3. golden rogzitese egy teljes ciklusra (~300s)
~/CnC-Pinball-GUI-V3/venv/bin/python3 test/watch.py 300 /tmp/fw/uj
# 4. diff a golden ellen (a "Start"-tol)
awk '/^Start$/{p=1} p' /tmp/fw/uj.events.txt > /tmp/fw/uj.trim
diff test/golden_demo.events.txt /tmp/fw/uj.trim && echo "TISZTA - a refaktor OK"
```

## Mit fed le és mit NEM

### Pontozasi smoke test

A kezi `H` parancs SIM modban ki-/bekapcsolja a Hurry Up allapotot. Ugyanazt
a kapcsolot normal, majd Hurry Up modban megnyomva a `T,score` sor `scr`
erteke pontosan ketszeres, a `bns` pedig valtozatlan kell legyen. Pelda:

```text
s   -> scr=250,bns=25
H
s   -> scr=500,bns=25
```

Az `E`, majd `u`, vegul `x` sorozat cinkelt `Ufo8` EXTRA BALL LIT
lottery-kimenetet, UFO-kidobast es nagyhidas `ExtraB` collectet tesztel.

A balance pass szandekosan megvaltoztatja a golden demo pontsorait. A
kovetkezo padi futasnal uj `golden_demo.events.txt` baseline-t kell rogzitani;
a regi fajl a refaktor elotti pontozas torteneti referenciaja addig.

### Jackpot-pontozas es video (2026-09-04)

A jackpot kulon emelest kap a Hurry Up 2x szorzo UTAN: 40000 helyett 50000,
60000 helyett 100000. A `T,score` es a `Jackpot_<pont>` sor ugyanazt az
osszeget kell tartalmazza. Az alap 10000/15000/20000/25000/30000 jackpotok
normal modban valtozatlanok; Hurry Up alatt 20000/30000/50000/50000/100000
jar ertuk. A loop alap 30000-es jackpotja Hurry Up alatt 100000.

A padon ellenorizendo: bonusz valtozatlan; jackpot-emeles nem kap ujabb 2x
szorzot; a sima `Score(20000, ...)` Hurry Up alatt tovabbra is 40000-et,
a `Score(30000, ...)` 60000-et ad. Az emeles csak `ScoreJackpot`-ra ervenyes.

Jackpotnal a `Jackpot_<pont>` utan egy `T,speech,<track>` jon SIM buildben.
A bemondo minden talalatnal fuggetlen 50/50 valasztas: Cheech vagy Chong.

| Jovairt pont | Cheech | Chong |
|---|---|---|
| 10000 | 209 | 210 |
| 15000 | 211 | 212 |
| 20000 | 213 | 214 |
| 25000 | 221 | 222 |
| 30000 | 299 | 300 |
| 50000 | 305 | 306 |
| 100000 | 307 | 308 |

Az uj hang melle nem indul el a regi 073-as bemondas. Hurry Up alatt a
20000-es alapbol 50000 pont es 305/306 hang, a 30000-es alapbol 100000 pont
es 307/308 hang kell legyen. Mindket hid es a loop ugyanazt a feedback
helpert hasznalja. A forrasszintu kiosztas-ellenorzes kulon futtathato:
`python -m unittest discover -s test -p test_jackpot_audio.py`.

Jackpot-feny: ID19 FULL, 40 frame x 50 ms, ket teljes lejatszas (kb. 4 s).
Uj jackpot ujrainditja a ket kort. A masodik kor utan visszaall a jatekfeny;
a regi loop-ID1 / hid-ID5 nem indul ra. Elozo UFO hold/vegtelen allapot nem
oroklodhet. A Danger tovabbra is 3 kort fut, a Tilt pedig drainig vegtelent.
Forrasszintu ellenorzes: `python -m unittest discover -s test -p test_jackpot_lights.py`.

- **Lefedi:** pontozás (Score choke-point trace), játékfolyam, videó-
  triggerek, hangválasztás ott, ahol soros-látható.
- **NEM fedi:** a LED-rutinokat (a pad nem capture-özi a szalagot) és a
  hardver-közeli időzítést (MIV/debounce - a SIM kiváltja a bemeneteket).
  Ezeket érveléssel + a gépen ellenőrizzük, nem a diffel.

## Fájlok

### Folyamatos Multiball Mayhem (2026-10-04)

Negy szint: Acapulco / Michoacan / Thai Stick / Labrador, 2 / 3 / 4 / 5
celgolyoval. Szintenkent 180 s es 3 / 4 / 5 / 6 jackpot. Az utolso
kotelezo jackpot az adott talalat vegleges normal ertekenek pontosan 2x-ese.
Sikerre nincs karleallitas vagy teljes tarra varakozas: Mayhem Jackpot
jelzes -> kovetkezo multiball intro (meglevo video, zene, feny) -> a
trusted BIS alapjan felpotlas az uj BIP celra. Az uj ora csak az intro
utan indul. Az atvezetes alatti jackpot-lovesek nem fizetnek es nem
szamitanak a kovetkezo szintbe; a karok es a korabbi golyocel aktiv marad.
Idotullepesre a jatekos probaja veget er. A negyedik szint sikere kulon
gyozelmi jelzest kap. Csak ezeknel jon drain es stabil teljes-tar ellenorzes.

Firmware -> GUI: `MAYHEM_TRANSITION,sid,INTRO|JACKPOT|VICTORY,player,stage,points`.
GUI -> firmware: `MAYHEM_DONE,sid`; firmware -> GUI: `MAYHEM_ACK,sid`.
Ismetelt uzenet nem inditja ujra a videot, nem valt masodik szintet es
nem ad plusz golyot. Kapcsolathibara a firmware 15 s intro / 6 s unneples
utan tovabblep. A GUI ideiglenesen 3 s szoveges jackpot/gyozelem jelzest
mutat; a sajat Mayhem Jackpot-video, fenyeffekt es bemondas meg TODO.
A drain uzenet uj alakja: `MAYHEM_STAGE_END,stage,jackpots,0,WIN|TIMEOUT`.

Forras-integracio: `python -B -m unittest discover -s test -p test_mayhem_mode.py`.
Tenyleges koordinator: `g++ -std=c++11 test/mayhem_lifecycle_test.cpp -o /tmp/mayhem-test`
es `/tmp/mayhem-test` (Windows/MSVC: `cl /EHsc test/mayhem_lifecycle_test.cpp`).
GUI: a GUI-repo sajat Python kornyezetevel `python -B -m unittest discover -s tests`.
Vason ellenorizendo: siker alatt vegig elnek a karok; a 3 -> 4 atmenet
csak a hianyzo golyokat adja ki; drain/intro alatti szenzorzaj nem indit
extra adagolast; idotullepes utan nincs uj szint vagy golyovisszapotlas.

### UFO-kidobas ujraelesitesi regresszio (2026-10-04)

A kidobas egyetlen 50 ms-os impulzus. A tekercs kikapcsolasatol 3000 ms-ig
nem fogadunk el uj UFO-talalatot; utana a szenzornak legalabb 150 ms-ig
folyamatosan uresnek kell lennie (kuszob + 40 ADC hiszterezis). Ha a golyo
bent marad, a normal UFO-logika nem kezdi ujra a jutalom/kidobas ciklust.
A Munchies kulon, egyszeri retry-a tovabbra is megmarad, de ugyanazt az
egyszeri impulzus-helpert hasznalja es ujrainditja az ujraelesitesi vedelmet.

Az uj UFO-talalat idozitoi kozos millis() mintat kapnak, majd a rutin
visszater: nem hasonlitunk regi `now` mintat frissebb timerhez. Igy a
32 bites unsigned alulcsordulas nem ugorhatja at a VUK varakozasi idejet.

Forras-integracio: `python -B -m unittest discover -s test -p test_ufo_eject_guard.py`.
Tenyleges guard viselkedes: `g++ -std=c++11 test/ufo_eject_guard_test.cpp -o /tmp/ufo-guard-test`
majd `/tmp/ufo-guard-test` (Windows/MSVC: `cl /EHsc test/ufo_eject_guard_test.cpp`).
Ez lefedi a 3 mp-es pihenot, a stabil ures jelet, pergést, hiszterezist,
millis() atfordulast, nullas idobelyeget, retry-t es resetet. A tekercs
valodi mozgasat es a tap viselkedeset tovabbra is a gepen kell tesztelni.

Highscore/I2C regresszio: `python -m unittest discover -s test -p test_highscore_serial_i2c.py`.
A GUI `Exit1\n` parancsat most a kozos parser kezeli highscore modban is.
A Wire timeout 25 ms, a servo-meter legfeljebb haromszor probalkozik,
250 ms idokozzel. A fizikai A13 resetet es a szervo UNO hibaesetet csak a
gepen lehet veglegesen igazolni.

- `golden_demo.events.txt` - a referencia eseménysor (2 játékos, teljes
  parti multiballal + SpaceCoke-kal + névbeírással)
- `watch.py` - soros-figyelő, kanonikus eseménysort ír
- `flash_sim.sh` - padi SIM-flash; a `SIM_MODE` es `SIM_BUILD_CONFIRMED`
  build flageket egyutt adja at, a forrast nem modositja


### Digital switch logger

`SWITCH_LOG,START` reports the initial state of all 34 digital inputs as
`SWITCH_LOG,STARTED,<pin>:<0|1>,...`. Subsequent observed changes produce
`SW,<pin>,<0|1>,<millis>`. `SWITCH_LOG,STOP` stops the stream and reports
`SWITCH_LOG,STOPPED`. Values are electrical levels (0 means closed for
the active-low cabinet switches). Idle inputs produce no traffic.

This logger polls from the main loop, at most once every 5 ms. It is not
an interrupt recorder or a debounce filter: short pulses between scans
can be missed, and observed switch bounce can appear in the log.

Runtime test: `g++ -std=c++11 test/switch_log_test.cpp -o /tmp/switch-log-test`
then `/tmp/switch-log-test` (Windows/MSVC: `cl /EHsc test/switch_log_test.cpp`).
It covers the initial snapshot, physical pin IDs, both transition edges,
minimum scan interval, idle traffic and stop/restart behavior.

## Fresh trough evidence for drain and multiball end

### Latched accounting safety and post-feed baseline

Every trough feed requires a fresh physical/trusted match. Feeding
sets `feed_baseline_pending`. Departure is observed during feeding too,
including while the ball waits on the closed shooter switch. Once the
trough pulse is over, a confirmed matching lower count can establish the
baseline even inside the 2000 ms return/drain inhibition window. Filtering
is retained when that window ends instead of erasing departure evidence.

When a very fast return or overlapping Dave save hides the intermediate
count, the current feed's actual shooter-switch detection followed by a
completed physical kick also confirms departure. This witness is reset
for each feed and consumed once; a re-kick cannot invent a new feed.
Missing an intermediate sample only waits for evidence (diagnostic 3),
not a permanent fault 4. Multiball may return several balls in one window.

A confirmed physical count below the trusted count latches fault 2.
All feed paths, normal drain, multiball end and summary release decisions
are then blocked; later full-rack readings and shooter kicks cannot clear
that real inventory contradiction. The previous missing-baseline latch
blocked valid ball-save and multiball and has been removed. Physical sensor repair is still needed:
an initially healthy sensor that lies long enough can still cause the
first bad decision; the latch contains the subsequent cascade.

Recovery requires either an explicitly started new game that acquires a
fresh, confirmed five-ball rack, or the existing service-abort procedure
with a fresh full-rack observation for an additional 500 ms and an empty
shooter lane. Gather all five balls before recovery. Service abort ends
the current attempt. There is no automatic downward rebasing of BIS and
no automatic unlatch when an intermittent sensor happens to recover.

`TROUGH_SAFETY,FAULT,<code>,<trusted>,<observed>,<feedSeq>` is sent on the
fault and repeated every two seconds, even with sensor logging off.
`TROUGH_SAFETY,OK` follows verified recovery and is also repeated while
initialized and healthy, so a reconnect or lost OK cannot leave a stale
GUI warning. Sensor `stateFlags` bits 8
and 9 report the latch and pending baseline; existing fields retain their
positions. The matching GUI shows a persistent `BALL SENSOR FAULT - SERVICE`
message until firmware confirms recovery.

`python -B test/run_trough_runtime.py` now also checks the recorded
57/34/48 ADC failure levels, all feed reasons including Dave/SpaceCoke,
missing departure without a shooter witness, latch retention, controlled
service/new-game recovery, closed-shooter departure measurement, fast
ball-save, overlapping Dave return and three-ball top-up followed by
multiball-end/final-drain. Lifecycle tests run with the current 30 ADC
ballstack default; the historical 57/34/48 trace retains its original
100 ADC threshold. Tilt collection now runs without a blocking wait, using the common shooter
handler and bounded UFO pulses. Serial/status and service controls stay alive.

Run `python test/run_trough_runtime.py` (GCC, Clang or Visual Studio 2022
Community). It compiles the actual firmware trough functions and decision
conditions with deterministic ADC/time inputs. Cases cover A4 recovering
before a drain, short spikes, two-ball multiball with only A4 falsely low,
real final returns, simultaneous returns, sample gaps and stale multiball
end evidence. The old one-second sampling gate reproduces a false drain.

Gameplay now samples the trough on every MIV pass. Pending sensor changes,
samples older than 150 ms and interrupted confirmation windows cannot
justify a drain or multiball end. Sensor logging remains observer-only.
A sustained false signal identical to a real occupied sensor still needs
hardware/log diagnosis; this change does not claim to distinguish those.

## SRAM watchdog

`RAM,<lowest_free_ever>,<free_now>` reports the measured SRAM headroom in
bytes. The compiler only knows the globals (62% at `69738b7`); the stack
depth that eats the remaining 3044 bytes is a runtime fact, and overflowing
it has no error message - it silently overwrites game state and shows up as
a random freeze or a misfired coil. `l_ram_watch.ino` paints the free area
with a canary at the top of `setup()` and counts the bytes still untouched,
which is the lowest free level ever reached.

The line is printed once at boot as a baseline and afterwards only when the
low-water mark drops at least `RAM_WATCH_STEP` (64) bytes further, scanned
at most every 500 ms, so a healthy machine produces no traffic. `RAM?` on
the control serial forces an immediate answer. `serial_reader` writes every
incoming line into the full session log, so no GUI change is needed to keep
the history.

Measured budget for comparison: the deepest single stack frame in the
firmware is `SendData()` at 109 bytes and `loop()` itself is 3, so the
realistic peak is a few hundred bytes against 3044 free. If `RAM,` ever
reports a few hundred, something new is recursing or buffering on the stack.

`python test/run_ram_watch.py` (GCC, Clang or Visual Studio 2022 Community)
compiles the real reporting functions against a simulated SRAM array and
checks the canary count, the silence when painting never ran, the step and
period gates, `millis()` rollover and the forced `RAM?` path.
`python -m unittest test_ram_watch` covers what cannot run off-target: that
painting is the first statement in `setup()`, that it runs with interrupts
disabled (an ISR saves its context below the stack pointer, right into the
band being overwritten), that it stays clear of the live stack, and that the
watchdog is actually called from `setup()`, `loop()` and the parser.

## Ball sensor thresholds live in EEPROM, not in the source

`ANALOG_DEFAULT_BALLSTACK` (30) and `ANALOG_DEFAULT_VUK` (100) are only the
fallback used when the Arduino's EEPROM holds no valid record. The service
menu writes the live values, the firmware reads them at boot, and the stored
record overrides the constants - so editing a default alone changes nothing
on a machine that has ever been tuned. `AnalogThresholdsLoad()` therefore
converts an old v1 record once (2026-12-04): the five ballstack sensors move
to the new default, the VUK keeps its tuned value, and the result is saved as
v2 so the conversion never runs again. A v2 record is read untouched, so the
service menu keeps full control afterwards.

Why 30 and not the previous 90, measured from the cabinet's own sensor logs
(13 860 samples, 2026-12-03/04):

| ADC band | samples | meaning |
|---|---|---|
| 0-3 | 12 095 | ball present |
| 4-29 | 13 | transition |
| 30-89 | 48 | transition |
| 90-99 | 0 | - |
| 100+ | 1 704 | empty (typically 160-380) |

A real ball reads 0-3 and an empty slot 160-380, so only 0.44% of samples
fall anywhere near either candidate threshold. 30 sits in the middle of that
gap; 90 sat at the top edge of the transition band. With
`TROUGH_SENSOR_HYSTERESIS` at 12 the effective rule becomes `<= 18` to claim
occupancy and `>= 42` to release it, both far from the real clusters. This is
also what made the recorded fault possible: at 90 the logged A4 level of 57
still looked like a returning ball (57 <= 78), which is the phantom save that
`run_trough_runtime.py` reproduces. At 30 that reading cannot create
occupancy at all. Note 13 is the practical floor for any threshold - below it
the hysteresis lower bound clamps to 0 and only an exact 0 reading counts.

`python test/run_analog_thresholds.py` (GCC, Clang or Visual Studio 2022
Community) compiles the real loader against a simulated EEPROM: blank EEPROM,
the v1 conversion with the VUK carried over, idempotence after conversion, a
corrupt checksum, a changed sensor count, a tuned v2 record that must not be
flattened, and out-of-range stored values.
