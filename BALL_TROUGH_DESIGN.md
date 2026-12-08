# Az optós golyótár új vezérlése

Felülvizsgálati programterv a CnC Pinball Mega firmware-éhez. A cél a régi megoldás készletszemléletét visszahozni a jelenlegi firmware-be. A tár készletét az optók elfogadott állapota adja. Az adagolás állapotát és a játék igényeit külön tároljuk. Az alábbi időértékek mérési kiindulópontok.

## 1. Hatókör és megőrzendő viselkedés

Az új mag a `MIV`, a tárkészlet egyeztetése, a tártekercs indítása és a hozzá tartozó átadás magja helyére kerül. A normál kezdés, extra ball, játékosváltás, summary és timeout, ball-save, multiball, SpaceCoke, Mayhem és UFO/minigame továbbra is a saját szabályait alkalmazza. A tekercsvédelem és a karok játékállapot szerinti engedélyezése független marad. A tilt és a szerviz egyaránt begyűjtést kérhet. A tilt a kör lezárásához, a szerviz a megszakított játék helyreállításához használja annak eredményét.

A modell öt golyóval és öt vízszintes tárpozícióval számol. A fizikai pozíciósorrendet ellenőrizni kell a gépen. A jelenlegi kód A0-t tekinti a sor első pozíciójának. A5 az UFO, SW13 a kilövősáv. Ha van külön, a kiadó fölé szerelt torlódásérzékelő, típusa és helye szerint külön bemenetként kezeljük. A Williams szabadalma ilyen felső optót is leír. Az egyes gépek kapcsolókiosztása eltérhet. [Williams US5358243A, 4–6. ábra](https://patents.google.com/patent/US5358243A/en) · [MPF Bally/Williams optós tár](https://missionpinball.org/latest/mechs/troughs/modern_opto/)

## 2. Komponensdiagram

```mermaid
flowchart LR
    OPT["A0–A4 optók"] --> OBS["Tármegfigyelő<br/>ADC, hiszterézis, stabil maszk"]
    SW["SW13 kilövősáv, opcionális torlódásjel"] --> PATH["Út megfigyelése<br/>szűrt állapot és időbélyeg"]
    UFO["A5 és UFO állapota"] --> COL["Begyűjtés<br/>tilt vagy szerviz"]
    OBS --> ACC["Készletegyeztetés<br/>rendezett készlet és visszatérések"]
    PATH --> TX["Kiadási művelet<br/>egyszerre legfeljebb egy"]
    TX --> ACC
    ACC --> GAME["Játékszabályok<br/>cél, mentés, labdavég"]
    GUI["GUI és módvezérlés<br/>summary, arcade, Mayhem"] --> GAME
    GAME -->|Engedélyezett kiadási igény| TX
    GAME -->|Begyűjtési kérés| COL
    COL -->|A már kiadott golyó rendezése| PATH
    COL -->|Engedélyezett elengedés| COILS["Tekercskimenetek és CoilGuard"]
    TX -->|Tárimpulzus| COILS
    PATH -->|Kézi vagy automatikus kilövési kérés| COILS
    OBS --> LOG["Diagnosztika<br/>ugyanabból a mintából"]
    ACC --> LOG
    TX --> LOG
```

Komponensenként egy tulajdonos írja az állapotot. A tármegfigyelő akkor is fut, amikor a mód vagy a GUI tiltja a kiadást. VUK-minigame alatt így megmaradnak a többi golyó visszatérései. A menüből indított arcade nem kér fizikai golyót. A ciklus sorrendje: mintavétel → események és tulajdonos frissítése → készletegyeztetés → jogosultsági és lezárási döntés → kimenetek. Minden döntés ugyanahhoz az időbélyeghez tartozik. A soros napló a megfigyelés eredményét használja.

## 3. Szűrés és mérési szabályok

| Réteg | Szabály | Beállítás és ellenőrzés |
|---|---|---|
| ADC | A csatornákat egy rövid pásztázásban olvassuk, a pásztázás idejét mérjük. A jelenlegi 7 mintás medián a rövid ADC-tüskék ellen marad első körben. | Egy 7 elemű ablakban legfeljebb három egyirányú szélső minta mellett a medián a fennmaradó minták tartományában marad. Tartós vagy közös jelváltozás átjuthat. Mérni kell a MUX-váltás utáni első és további minták eltérését, a forrásimpedanciát és az AVCC/AREF viselkedését, különösen tekercs és flipper alatt. |
| Hiszterézis | Alsó küszöb alatt takart, felsőnél vagy fölötte szabad. A sávban az előző állapot él. Induláskor a sávba eső csatorna ismeretlen, amíg valamelyik határt át nem lépi. | Kezdetben a meglévő EEPROM-beállítás és a jelenlegi határok. Példa a 30-as küszöb és 12-es eltérés mellett: takart ≤18, szabad ≥42. Mindkét valódi jelszint tartományát csatornánként mérjük. |
| Tármaszk | Bármelyik hiszterézises optóél azonnal visszavonja a döntéshez használható készletet és újraindítja a közös rendeződési időt. A régi érték megmarad a kijelzéshez és egyeztetéshez. | Kezdeti próba 500 ms az utolsó megfigyelt él után. Friss, megszakítás nélküli pásztázások szükségesek. Első mérési cél 10 ms körüli pásztázási periódus, 30 ms kezdeti réskorlát, mindkettő csak a tényleges főciklus terhelésének mérése után rögzítendő. Túl nagy rés újraindítja a minősítést. Azonos ciklusban két olvasat nem pótolja az eltelt időt. |
| Fizikai érvényesség | Csak a kiadási végtől összefüggően megtelt maszk ad új készletet. Például bit0=A0 esetén `00111` három golyó, `10111` rendeződésre vagy eltérésre utal. | A lyukas állapot alatt nincs készletközlés. Ha elhúzódik, külön állapotjelzést kap. A maszk azonos darabszám melletti változása is újraindítja az ablakot. |
| Kiadási út | SW13 stabil zárása és nyitása külön esemény. Tekercsimpulzus vége kimeneti állapot. | Az SW13 pergését külön kell mérni. A tár 500 ms-os értéke és a kiadás vagy visszagurulás fizikai időhatára külön paraméter. A meglévő 2 s kiadási védelem használható a próbapadon kezdőértéknek, a valós út felső határát méréssel kell ellenőrizni. |

Az ADC gyártói adatlapja a mintavételi kondenzátor feltöltését és körülbelül 10 kΩ vagy kisebb jeloldali impedanciát emel ki. Ha a jelenlegi panel és illesztés ettől eltér, előbb mérjük meg a csatornaváltás hatását. A TI két küszöbös megoldása a küszöb körüli oda-vissza váltásokat csökkenti. A Microchip AN2805 az időbeli stabilitás szerepét tárgyalja, míg a Williams mechanikánál a rövid takarás maga is lehet valódi mozgás. Az MPF forrásában bármelyik frissen változó kapcsoló miatt elhalasztható az egész számlálás. A terv ezt egészíti ki a saját tárunk összefüggő maszkjának vizsgálatával. [ATmega2560 adatlap, 26.6.1](https://ww1.microchip.com/downloads/en/devicedoc/atmega640-1280-1281-2560-2561-datasheet-ds40002211a.pdf#page=275) · [TI TIPD144](https://www.ti.com/tool/TIPD144) · [Microchip AN2805](https://onlinedocs.microchip.com/oxy/GUID-7FD12F93-9B28-4EF0-B36F-3A147484BEA1-en-US-3/GUID-5B5C8194-1C66-43F0-A557-ADC76635525B.html) · [Ataman, Aatre és Wong, mediánszűrés](https://doi.org/10.1109/TASSP.1980.1163426) · [MPF számláló](https://github.com/missionpinball/mpf/blob/dev/mpf/devices/ball_device/switch_counter.py) · [MPF 500 ms alapérték](https://missionpinball.org/latest/config/ball_devices/#entrance_count_delay)

A közös rendeződési ablak váltja ki az optónkénti 100 ms és a tárra rakott 450 ms egymásra építését az új magban. A megfelelő értéket külön teszteljük gyors áthaladásra és lassú beülésre. Egy 500 ms-ig fizikailag hihető, folyamatosan azonos, de hibás kép így is megfigyelhetetlen lehet egyetlen érzékelőréteggel. A küszöbök és a mechanika ellenőrzése ezért a terv része.

## 4. Döntési diagram

```mermaid
flowchart TD
    T["Új pásztázás és játékállapot"] --> S{"Friss, rendezett és érvényes tármaszk?"}
    S -->|Nem| W["Tartsd meg a régi készletet<br/>Új tárimpulzus és lezárás vár"]
    S -->|Igen| F{"Függő kiadási művelet?"}
    F -->|Igen| E{"Van egyeztethető átadási bizonyíték?"}
    E -->|Nem, határidőn belül| W
    E -->|Nem, határidő lejárt| U["Bizonytalan átadás<br/>Naplózás és rendezés"]
    E -->|Igen| D["Fogadd el a mérést<br/>Számold el a kiadást és a visszatéréseket"]
    F -->|Nincs| C{"Kisebb a készlet kiadás nélkül?"}
    C -->|Igen| U
    C -->|Nem| A["Fogadd el a mérést<br/>A növekmény visszatérés"]
    A --> G{"A mód begyűjtést kér?"}
    D --> G
    G -->|Igen| B["A már kint lévő golyók begyűjtése<br/>Teljes tárnál jelezz a módnak"]
    G -->|Nem| P{"Van engedély, igény, készlet és szabad út?"}
    P -->|Igen| I["Foglalj le egy igényt<br/>Indíts egy tárimpulzust"]
    P -->|Nem| Z{"Teljes tár, üres út,<br/>nincs függő mentés, a mód lezárhat?"}
    Z -->|Igen| R["Egy labdavég az aktív körhöz"]
    Z -->|Nem| N["Várj vagy folytasd a játékot<br/>Ellenőrizd a multiball végét"]
    W --> X["Az útfigyelés, határidők és begyűjtés futnak"]
    U --> X
```

### Átadás és készlet egyeztetése

1. **Indulás.** Csak friss, elfogadott tárképre, szabad kilövősávra és rendezett kiadási útra indulhat kiadás. A kiadási művelet rögzíti a kiinduló készletet, időt és az igényt. Lefoglalja az igényt. A kiadási parancs nem írja át a mért készletet. A tárkép használhatósága az impulzus kezdetén megszűnik, így egy változatlan korábbi kép sem nyit újabb kiadást.
2. **Átadás.** A szűrt SW13-zárás önmagában kilövősáv-foglaltság. A forrásból való távozást és a célba érkezést külön kell értelmezni. Rendezett egyes tárfogyás és a kiadással összeférő sávérkezés normál átadás. A sáv kiürülését külön figyeljük, és a következő tárimpulzus csak az út felszabadulása után indulhat. Egy gyenge kilövés vagy újralökés a sáv művelete.
3. **Átfedés.** Egy igazolt kiadás mellett `visszatért = készlet_utána − készlet_előtte + 1`. Kiadás nélkül a növekmény a visszatérés. Példa: 3 → 3 egy **igazolt** kiadás mellett egy visszatérés, 3 → 5 kiadás nélkül két visszatérés. Az egyeztetés egy műveletben közli a végső készletet és a darabszámot, majd az azonosítóját felhasználtnak jelöli. Az átadás során látott köztes rendezett minta bizonyítékként megőrizhető, a visszatérést csak egyszer közöljük. Az időzítésbe bele kell számolni, hogy a védelem lejárhat az egyeztetés előtt.
4. **Bizonytalan ág.** Példa: egy régi golyó visszagurul SW13-ra, közben az új úton van, és egy másik eltalálja a tárat. Ha az öt tárpozíció és SW13 alapján több fizikai történet illik ugyanarra a megfigyelésre, az átadás nyitva marad. A gépen mért ürülési határ és elszámolható mérési nyom feloldhatja az esetet. A határidő önmagában a bizonytalansági ágra visz. Új tárimpulzus csak igazolt sikertelenség, üres út és egyező kiinduló készlet mellett próbálható, ugyanahhoz az igényhez, korlátozott számban. Ha a jelenlegi bemenetek ezt nem tudják igazolni, rendezés szükséges. Egy külön kiadási kapu akkor kerül napirendre, ha a mérések szerint ez gyakori és a meglévő jelek kétértelműek.
5. **Helyreállás.** Rendeződés közben nincs reteszelt hiba. Tartós lyukas maszk, túl hosszú kiadási út vagy kiadás nélküli készletcsökkenés külön diagnosztikai ok. A váratlan csökkenés a régi könyvelt készletet megtartja, újraellenőrzést és tartós eltérésnél szervizjelzést kér. A begyűjtés közben üres kilövősávval, üres UFO-val és frissen rendezett teljes tárral visszaállhat az alapállapot a meglévő szervizfolyamaton belül.

Az igazolt forrás–cél átadás a gyors út, a visszatérési idő külön korlát a bizonytalan útra. Az MPF szintén külön tárgyalja a célkészülék általi visszaigazolást és a visszagurulási idő hangolását. [MPF kiadási időzítés](https://missionpinball.org/latest/finalization/ball_devices/)

| A kiadás állapota | Bemenet | Következő állapot és kimenet |
|---|---|---|
| Várakozik | A közös kapu nyitva | Egy impulzus, az igény lefoglalva, indul az érkezési határidő. |
| Úton van | Az impulzus véget ér | A tekercs lekapcsol. A kiadás tovább vár a bizonyítékra. |
| Úton van | Az új sávzárás összefér a kiadással, és a rendezett tár pontosan eggyel fogyott | Egy kiadás igazolható, nulla visszatéréssel. A sáv foglaltsága külön tiltja a következő adagolást. |
| Úton van | A tár változatlan vagy nőtt | A nettó különbség kevés. Csak az adott kiadáshoz köthető érkezés vagy külön kiadási jel igazolhatja a távozást. Közben a kiadási út marad foglaltként kezelve. |
| Úton van | Az érkezési határidő lejár és a megfigyelés kétértelmű | Bizonytalan átadás. Az igény foglalt marad. Begyűjtés vagy szerviz feloldhatja a helyzetet. |
| A sáv foglalt | Kézi indítás, automatikus kilövés vagy begyűjtés kéri | A sáv kap impulzust. Ha a kontaktus zárt marad vagy ismét zár, a sáv kezelője vár és szükség szerint újralök. |
| A sáv nyitott | A nyitás szűrt és az út a mért visszagurulási szabály szerint felszabadult | A következő igény elbírálható. A sávnyitás pályára jutást önmagában nem igazol. |

Az érkezés akkor tekinthető az adott kiadáshoz köthetőnek, ha az észlelt forrás- és célváltozásnak a megállapított mechanikai korlátokon belül egyetlen elszámolása van. Például egyedüli játékban, ahol a tárból indul az első golyó és az indulás előtt mind az öt bent volt, nincs korábbi pályagolyó, amely SW13-ra visszagurulhatna. Multiballban az ilyen kizárás feltételes. Ha a mérések szerint a meglévő bemenetek normál esetben is rendszeresen kétértelműek, a teljes átállás előtt meg kell oldani a kiadás igazolását. A lejárati idő növelése csak a mért út felső határán belül segít.

### Mentés, multiball és lezárás

| Esemény | Pontos döntés |
|---|---|
| Első golyó, következő golyó, extra ball | Az aktív kör tulajdonosa egy indulási igényt ad. A summary alatt a fizikai kiadás vár, a már létező ACK/timeout nyitja a kaput. Az ismételt ACK nem hoz új igényt. |
| Multiball feltöltés | A mód célja 2–5. Rendezett készletből `kint = 5 − készlet`, így a sávban, UFO-ban és úton lévő golyó is kint van. Nyitott kiadás mellett nincs új döntés. Feltöltési engedély idején legfeljebb a célhiányig indul kiadás. A SpaceCoke utolsó golyójának jelenlegi késleltetése után a kaput újra ki kell értékelni. |
| Normál ball-save | A játék a rendezett visszatérések darabszámából ad mentési igényt a célhiány mértékéig. Első iterációban az általános drain időpontja a visszatérés megerősítésének ideje. A védelem lejárta után is teljesíthető a már megszerzett igény. Ha az átadás miatt később kerül sor az elszámolásra, megőrizzük a tényleges megerősítés időpontját, amennyiben a visszatérés a korábbi mintából már elkülöníthető. |
| DAVE | A D/E jelzés az aktív védelem alatt azonnal létrehozza a hitelbe adott csere igényét. Friss tárképnél és szabad kiadási útnál a csere a kifutó golyó visszakerülése előtt indulhat. A következő, az egyeztetési ablakba eső visszatérések darabszám szerint felhasználják a DAVE-jelzéseket. Ugyanaz a visszatérés legfeljebb egy igényt hoz létre. Az ablak végén a párosítatlan jelzés diagnosztikai eseményként zárul. A hitelbe adott csere időzítését és az ablakot a kabineten kell megmérni. |
| Kiadás és mentési igény | Az impulzus lefoglal egy igényt. Igazolt átadás teljesíti. Bizonytalan átadásnál foglalt marad, igazolt sikertelenségnél újrapróbálható. Célcsökkenéskor a még el nem indított igényeket újraértékeljük, a fizikailag elindult golyót rendezzük. |
| Multiball vagy labdavég | Pótlásra jogosult, illetve lefoglalt csere mellett várunk. Pótlás nélkül, rendezett számítás szerint legfeljebb egy kint lévő golyónál lezárható a multiball, akár köztes tárkép nélkül is. Normál labdavéghez mind az öt golyó a tárban, üres kiadási út és UFO, lezárt művelet, rendezett mentési állapot és módengedély kell. A mód az eseményt körönként egyszer kapja. |
| Tilt, szerviz, Mayhem lezárás | Az új igények leállnak, a még el nem indított mentések törlődnek. A már kiadott golyó útja megmarad a könyvelésben. A nem blokkoló begyűjtés a sávot és UFO-t saját, védett kimenetükkel üríti. A teljes tár eseményét az aktív tulajdonos kapja. |

Egy rendezett készletesemény feldolgozása után a felső korlát `hiány = max(0, cél − (5 − készlet))`. A kiadás elbírálása csak az előző művelet egyeztetése után fut, így a már kiadott golyó benne van az öt mínusz készlet értékében. Megerősített visszatéréskor először a megfelelő DAVE-jogosultságokat használjuk fel, utána a még szabad visszatérésekre alkalmazzuk az általános védelmet. A meglévő mentések és az újak összege legfeljebb a hiány lehet. Ezen túl a mód külön kérhet feltöltést a fennmaradó hiányra, amíg az erre vonatkozó engedély él. Az első golyó önálló módigény. Egy ciklusban legfeljebb egy igény kerülhet lefoglalásra.

Ha egy átfedésben csak a végső nettó kép és a kiadás igazolása ismert, a visszatérések közös időpontja az egyeztetéskor rendelkezésre álló rendezett minta megerősítése. A közben lejárt általános védelemre így nem találunk ki korábbi drain-időpontot. Ez a lejárat körüli esetekben érezhető játékszabálybeli kompromisszum, ezért a kabinetpróba külön méri.

A begyűjtés és az időkorlátok ellenőrzése minden ciklusban fut. Rendezetlen tár mellett is elengedhető egy igazoltan foglalt UFO vagy kilövősáv, ha az aktív tulajdonos engedi. A tártekercs ekkor zárva marad. Tartós eltérést csak friss mérésekből jelzünk. Egy időzítési vagy mintavételi rés külön diagnosztikai ok. A jelzés, a további adagolás tiltása és a kabineten elvégzendő szerviz három külön döntés.

## 5. ER-diagram és tárolás

A kapcsolatok logikaiak. Az AVR-en rögzített méretű struktúrák, számlálók és időbélyegek adják őket. A napló tartja az eseménytörténetet.

```mermaid
erDiagram
    TROUGH ||--o{ SAMPLE : produces
    TROUGH ||--o| STOCK : holds_latest
    ROUND ||--o{ REQUEST : owns
    REQUEST ||--o{ DELIVERY : fulfills
    SHOOTER_LANE ||--o{ DELIVERY : observes
    STOCK ||--o{ DELIVERY : starts_from
    DELIVERY o|--o| RECONCILIATION : closes
    STOCK ||--o{ RECONCILIATION : measures
    ROUND ||--o{ RECONCILIATION : receives
    TROUGH {
        uint8 capacity
        uint8 candidate_mask
        uint32 candidate_since_ms
        uint32 last_sample_ms
    }
    SAMPLE {
        uint32 sampled_at_ms
        uint8 occupancy_mask
        bool fresh
    }
    STOCK {
        uint16 version
        uint8 count
        bool ready
        uint32 confirmed_at_ms
    }
    ROUND {
        uint16 round_id
        uint8 target
        uint32 save_deadline_ms
        enum lifecycle_owner
    }
    REQUEST {
        uint16 round_id
        enum reason
        uint8 quantity
        uint32 qualified_at_ms
    }
    DELIVERY {
        uint16 delivery_id
        uint8 stock_before
        enum phase
        uint32 phase_started_ms
    }
    SHOOTER_LANE {
        bool occupied
        uint32 last_edge_ms
        bool ready
    }
    RECONCILIATION {
        uint16 stock_version
        uint8 confirmed_departures
        uint8 confirmed_returns
        uint32 confirmed_at_ms
    }
```

Egy tárhoz egy aktuális készletkép és egy aktív kiadás tartozhat. A diagram múltbeli kiadásokat és készleteseményeket is ábrázol a napló összekapcsolásához. Normál működésben a mentéseket kis, korlátos darabszámként tároljuk körönként. A DAVE soron álló jogosultságát külön számoljuk, a program nem rendel egyedi azonosítót a fizikai golyókhoz. A verziók a naplózást és az egyszeri feldolgozást szolgálják. Firmware időzítéshez átfordulásbiztos eltelt időt használunk.

## 6. Mérés, tesztek és bevezetés

1. **Kabinetmérés.** Rögzítsük az egyes optók hiszterézises éleit, a mintavételi rést, a tár- és kilövőimpulzus élét, valamint SW13-at közös monoton időalapon. A meglévő 100 ms-os CSV mellett célzott, eseményvezérelt optóél-napló kell, mert két CSV-sor között átmehet egy golyó. Ellenőrizzük, hogy a plusz naplóterhelés nem okoz érdemi mintavételi réseket. Mérjünk 0–4 bent lévő golyóval, gyors egymásutánban és kiadással átfedve. Mérjük a leghosszabb köztes hihető mintát és a teljes rendeződést.
2. **Jelvisszajátszás.** A meglévő tesztpad marad a játékszabályok ellenőrzésére. A korábbi 30 ms-os általános maszkrendezetlenséget egészítsük ki optónkénti valós vagy szintetikus jelekkel. Legyen külön teszt `00111 → 10111 → 01111` egyetlen visszatérésre, azonos darabszámú köztes maszkokra, hosszú részleges takarásra, 3 → 5 ugrásra, nulla nettó változású kiadásra és visszatérésre, illetve hamis készletcsökkenésre. A mintavételi kimaradást, A4-tüskét, egyidejű többcsatornás zavart és időszámláló-átfordulást külön injektáljuk.
3. **A mag próbája.** A meglévő függvények helyére először a megfigyelő és a közös kiadási állapot kerül a tesztpadon. A mutánsok között legyen kimaradó ablakreset, impulzus végén idő előtti lezárás, nettó nulla hibás kezelése, DAVE dupla mentés és ismétlődő labdavég. A teszt ellenőrizze, hogy rendezett normál beérkezésből végül egy visszatérés születik, bizonytalan útra pedig nem jut második tárimpulzus.
4. **Összehasonlítás.** Ugyanazon bemeneti felvételeken futtassuk a régi és az új döntéseket, először kimenetvezérlés nélkül. Az eltérést időbélyeggel és okkal rögzítsük. Az elfogadás feltétele a tényleges firmware-fordítás, a meglévő regressziók és a célzott kabinetpróba. A mérésből hangolt határok mellett ellenőrizzük a mentési válaszidőt és a multiball feltöltési tempóját is.

A felülvizsgálat fő játékszabálybeli kérdése a DAVE-csere időzítése és a középső drain lejárati határa. A fizikai kérdés az, hogy a jelenlegi érzékelőkkel milyen gyakran marad kétértelmű az átfedő átadás. Ezek alapján dönthető el, melyik egyszerűsítés tartható meg a kabineten.
