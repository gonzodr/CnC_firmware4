# Az optós golyótár új vezérlése

A CnC Pinball Mega golyótárának programterve és ellenőrzési jegyzete, a 2026. december 15-i [`611f325`](https://github.com/gonzodr/CnC_firmware4/commit/611f3258abc3a3c4d82e7b84d86d518d8fba839b) javításig. A firmware a régi megoldás készletszemléletére épül. A tár készletét az optók elfogadott állapota adja. Az adagolás állapotát és a játék igényeit külön tároljuk. A dokumentum a jelenlegi beállításokat és a még nyitott kabinetméréseket is rögzíti.

**A kabinetpróba még hátravan.** Az optók küszöbei és szűrése változatlanok. A tele tárat eredményező visszatérés könyvelése körülbelül fél másodperccel későbbre kerülhet. A mentés jogosultságát már az első alkalmas mérés rögzíti.

## 1. Hatókör és megőrzendő viselkedés

Az új mag végzi a tár megfigyelését, a készlet egyeztetését és a tártekercs vezérlését az átadás visszaigazolásával. A normál kezdés, extra ball, játékosváltás, summary és timeout, ball-save, multiball, SpaceCoke, Mayhem és UFO/minigame továbbra is a saját szabályait alkalmazza. A tekercsvédelem és a karok engedélyezése külön vezérlés alatt áll. A tilt a kör lezárásához, a szerviz a megszakított játék helyreállításához kér begyűjtést.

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
    SWP["Pályakapcsolók"] -->|Tele tárnál 500 ms várakozás| ACC
    TX --> LOG
```

Komponensenként egy tulajdonos írja az állapotot. A tármegfigyelő akkor is fut, amikor a mód vagy a GUI tiltja a kiadást. VUK-minigame alatt így megmaradnak a többi golyó visszatérései. A menüből indított arcade nem kér fizikai golyót. Az `UpdateBallTrough()` a szenzorok olvasását és a készletegyeztetést a módkezelés előtt végzi. A kapcsolófigyelés még a játékszabályok kiértékelése előtt jelezhet pályatalálatot. A soros napló a megfigyelés tárolt eredményét használja.

## 3. Szűrés és mérési szabályok

| Réteg | Szabály | Beállítás és ellenőrzés |
|---|---|---|
| ADC | A csatornákat egy rövid pásztázásban olvassuk, a pásztázás idejét mérjük. A jelenlegi 7 mintás medián a rövid ADC-tüskék ellen marad első körben. | Egy 7 elemű ablakban legfeljebb három egyirányú szélső minta mellett a medián a fennmaradó minták tartományában marad. Tartós vagy közös jelváltozás átjuthat. Mérni kell a MUX-váltás utáni első és további minták eltérését, a forrásimpedanciát és az AVCC/AREF viselkedését, különösen tekercs és flipper alatt. |
| Hiszterézis | Az alsó határon vagy alatta takart, felsőnél vagy fölötte szabad. A sávban az előző állapot él. Induláskor a sávba eső csatorna ismeretlen, amíg valamelyik határt át nem lépi. | Kezdetben a meglévő EEPROM-beállítás és a jelenlegi határok. Példa a 30-as küszöb és 12-es eltérés mellett: takart ≤18, szabad ≥42. Mindkét valódi jelszint tartományát csatornánként mérjük. |
| Tármaszk | Bármelyik hiszterézises optóél azonnal visszavonja a döntéshez használható készletet és újraindítja a közös rendeződési időt. A régi érték megmarad az egyeztetéshez. | A beállított mintavételi periódus 10 ms, a megengedett mintaköz legfeljebb 30 ms, a rendeződési ablak 500 ms. A túl nagy mintaköz újraindítja az ablakot. A beállítások a főciklus terhelése mellett még mérendők. |
| Fizikai érvényesség | Csak a kiadási végtől összefüggően megtelt maszk ad új készletet. Például bit0=A0 esetén `00111` három golyó, `10111` rendeződésre vagy eltérésre utal. | A lyukas állapot alatt nincs készletközlés. Ha elhúzódik, külön állapotjelzést kap. A maszk azonos darabszám melletti változása is újraindítja az ablakot. |
| Kiadási út | SW13 stabil zárása és nyitása külön esemény. A tártekercs lekapcsolása után az átadás még függőben marad. | A tárimpulzus névleg 50 ms, az SW13 pergésszűrése 25 ms, a sáv nyitása után 500 ms kell az út szabaddá nyilvánításához. Az érkezési ablak 2 s. A rendezett, eggyel kisebb köztes tárkép 60 ms után lehet távozási bizonyíték. A következő tárimpulzus legkorábban az előző kezdetétől számított 2 s után indulhat. Ha az előző kiadás részleges tárból indult, a minimum 2,5 s. |
| Tele tárat eredményező visszatérés | A normál optószűrést külön ellenőrzés követi. Az üres sáv, az üres VUK és az ellentmondásmentes mérés is feltétel. | A maszk több mint 1000 ms-ig maradjon változatlan. Az új játék induló készletéhez továbbra is 500 ms elég. |

Az ADC gyártói adatlapja a mintavételi kondenzátor feltöltését és körülbelül 10 kΩ vagy kisebb jeloldali impedanciát emel ki. Ha a jelenlegi panel és illesztés ettől eltér, előbb mérjük meg a csatornaváltás hatását. A TI két küszöbös megoldása a küszöb körüli oda-vissza váltásokat csökkenti. A Microchip AN2805 az időbeli stabilitás szerepét tárgyalja, míg a Williams mechanikánál a rövid takarás maga is lehet valódi mozgás. Az MPF forrásában bármelyik frissen változó kapcsoló miatt elhalasztható az egész számlálás. A CnC firmware ezt egészíti ki a saját tárunk összefüggő maszkjának vizsgálatával. [ATmega2560 adatlap, 26.6.1](https://ww1.microchip.com/downloads/en/devicedoc/atmega640-1280-1281-2560-2561-datasheet-ds40002211a.pdf#page=275) · [TI TIPD144](https://www.ti.com/tool/TIPD144) · [Microchip AN2805](https://onlinedocs.microchip.com/oxy/GUID-7FD12F93-9B28-4EF0-B36F-3A147484BEA1-en-US-3/GUID-5B5C8194-1C66-43F0-A557-ADC76635525B.html) · [Ataman, Aatre és Wong, mediánszűrés](https://doi.org/10.1109/TASSP.1980.1163426) · [MPF számláló](https://github.com/missionpinball/mpf/blob/dev/mpf/devices/ball_device/switch_counter.py) · [MPF 500 ms alapérték](https://missionpinball.org/latest/config/ball_devices/#entrance_count_delay)

A közös rendeződési ablak váltja ki az optónkénti 100 ms és a tárra rakott 450 ms egymásra építését az új magban. A megfelelő értéket külön teszteljük gyors áthaladásra és lassú beülésre. Egy 500 ms-ig fizikailag hihető, folyamatosan azonos, de hibás kép így is megfigyelhetetlen lehet egyetlen érzékelőréteggel. A küszöbök és a mechanika ellenőrzése ezért a terv része.

## 4. Döntési diagram

```mermaid
flowchart TD
    T["Új pásztázás és játékállapot"] --> S{"Friss, rendezett és érvényes tármaszk?"}
    S -->|Nem| W["Tartsd meg a régi készletet<br/>Új tárimpulzus és lezárás vár"]
    S -->|Igen| F{"Függő kiadási művelet?"}
    F -->|Igen| E{"Van SW13-érkezés és<br/>a távozást alátámasztó jel?"}
    E -->|Nem, határidőn belül| W
    E -->|Nem, határidő lejárt| U["6-os kód, halasztott egyeztetés<br/>Példa: 5 → 5 távozási nyom nélkül"]
    E -->|Időben igazolt| Q{"Részleges kép vagy már ellenőrzött tele tár?"}
    Q -->|Nem| W
    Q -->|Igen| D["Fogadd el a mérést<br/>Számold el a kiadást és a visszatéréseket"]
    E -->|A készlet több mint eggyel csökkent| L["4-es kód, reteszelt készlethiba"]
    F -->|Nincs| C{"Kisebb a készlet kiadás nélkül?"}
    C -->|Igen| K["2-es kód, reteszelt készlethiba"]
    C -->|Nem| V{"Telítő visszatérés ellenőrzése még tart?"}
    V -->|Igen| W
    V -->|Nem| A["Fogadd el a mérést<br/>A növekmény visszatérés"]
    A --> G{"A mód begyűjtést kér?"}
    D --> G
    G -->|Igen| B["A már kint lévő golyók begyűjtése<br/>Teljes tárnál jelezz a módnak"]
    G -->|Nem| P{"Van engedély, igény, készlet és szabad út?"}
    P -->|Igen| I["Foglalj le egy igényt<br/>Indíts egy tárimpulzust"]
    P -->|Nem| Z{"Teljes tár, üres út,<br/>nincs függő mentés, a mód lezárhat?"}
    Z -->|Igen| R["Egy labdavég az aktív körhöz"]
    Z -->|Nem| N["Várj vagy folytasd a játékot<br/>Ellenőrizd a multiball végét"]
    W --> X["Az útfigyelés, határidők és begyűjtés futnak"]
    E -->|Késői érkezés vagy sávellentmondás| U
    U -->|Egynél nagyobb igazolt fogyás| L
    U -->|Egyeztethető mérés a kivárás után| Q
    U -->|Részleges tárból indult, teljes és szabad a tár| Q
    U -->|Vár| X
    L --> H["Halasztott alaphelyzet<br/>Teljes tár, üres út, szükség esetén új fogyási jel"]
    K --> H
    H -->|Sikeres feloldás| Y["500 ms várakozás az új kiadás és lezárás előtt"]
```

### Átadás és készlet egyeztetése

1. **Indulás.** Csak friss, elfogadott tárképre, szabad kilövősávra és rendezett kiadási útra indulhat kiadás. A kiadási művelet rögzíti a kiinduló készletet, időt és az igényt. Lefoglalja az igényt. A kiadási parancs nem írja át a mért készletet. A tárkép használhatósága az impulzus kezdetén megszűnik, így egy változatlan korábbi kép sem nyit újabb kiadást.
2. **Átadás.** Új, szűrt SW13-zárás és a távozást alátámasztó jel kell. A firmware elfogadja a legalább 60 ms-ig megfigyelt, rendezett egygolyós csökkenést. Teljes tárból indulva az érvényes, ötnél kisebb tárkép is alátámasztja a távozást. Külön eset a négygolyós tárból adott DAVE-csere, ha egyetlen másik golyó a DAVE visszatérő ágában van. A sáv felszabadulása külön feltétele a következő impulzusnak.
3. **Átfedés.** Igazolt kiadás mellett `visszatért = készlet_utána − készlet_előtte + 1`. Kiadás nélkül a növekmény adja a visszatérést. Például 3 → 3 igazolt kiadással egy, 3 → 5 kiadás nélkül két visszatérés. **5 → 5 esetén az SW13-zárás mellé megfigyelt, rendezett 5 → 4 átmenet is kell.** Ha ez hiányzik, a változatlan tárkép alapján nem keletkezik mentési igény.
4. **Bizonytalan átadás.** Ha hiányzik a sávérkezés vagy a távozás bizonyítéka, lejáratkor a kiadás 6-os kóddal függőben marad. Az érkezési ablak 2 s. A határidő számításában az SW13 szűrése és a tár rendeződése is kap időt. A halasztott egyeztetés legalább 1500 ms-ot vár a hibakód beállításától, majd csak rendezett tárképet fogadhat el. Addig az útfigyelés fut, a tártekercs és a labdavég vár. A vezérlő az első szűrt SW13-zárás nyers kezdetét menti. Pontosan 2000 ms még időben van. A későbbi zárást is megőrzi, és a 6-os ágon értékeli, akkor is, ha a szűrés még a határidő utáni türelmi időben fejeződik be.
5. **Helyreállás.** A késői, egyeztethető tárkép és sávérkezés lezárhatja ugyanazt a kiadást. Részleges tárból indított bizonytalan kiadásnál az egyező feltételekkel megfigyelt teljes tár is új alapállapotot adhat. Ehhez üres kilövősáv és szabad VUK kell. Ez az ág törli a `shoot` jelzőt és megtartja a már megszerzett, még el nem számolt mentést. Az eleve teljes tárból indított kiadást a változatlan 5/5 kép önmagában nem oldja fel. A szűrt sávnyitás is törli a `shoot` jelzőt. Ez a jelző csak a naplózást szolgálja. A kiadási művelet és a sáv tényleges állapota szabályozza az adagolást és a labdavéget.
6. **Készletellentmondás.** A kiadás nélküli készletcsökkenés (2) és az egy kiadáshoz képest túl nagy csökkenés (4) reteszeli az egyeztetést. Aktív játékban friss teljes tár, üres kilövősáv és szabad VUK mellett a legalább 1,5 s múlva végzett újraszinkron feloldhatja a reteszt. Ha a 4-es hiba a nyitó kiadást érinti, az SW13 korábbi jelzése dönti el, hogy a normál begyűjtés folytatódhat vagy ugyanaz a kezdő golyó újra kiadható. A szerviznek saját begyűjtési és helyreállítási útja van. A 6-os várakozásban igazolt túlzott fogyás is 4-es hibára vált. A reteszelés törli a korábbi távozási bizonyítékot. Ha teljes tárból indult a kiadás és az SW13 látta a golyót, automatikus feloldáshoz a hiba után új, legalább 60 ms-os 4/5 kép, majd rendezett teljes tár kell.

### Mikor hihető a tele tár?

- **Kiadás teljes tárból.** Ha a sáv foglalt, ugyanaz az öt golyó nem lehet egyszerre a tárban. Nyitó kiadáskor az első sávnyitás utáni 500 ms is az ellenőrzés része. A túl korán kezdődő, tartós 5/5 kép akkor is 6-os várakozáshoz vezethet, ha a firmware már elfogadta a 4/5 készletet. Ilyenkor új 4/5 kép vagy szervizes helyreállítás kellhet.
- **Visszatérés teljes tárra.** Az első alkalmas, legalább 500 ms óta rendezett kép rögzíti, hogy él-e a mentés. A könyvelés az utolsó maszkváltozás után több mint 1000 ms-mal történhet meg. Ha a védelem közben lejár, a jogosultság megmarad. Egy optóél vagy 30 ms-nál nagyobb mintaköz elveti a jelöltet és újraindítja a megfigyelést. A normál labdavéghez a többi feltétel teljesülése után még 400 ms-os megerősítés kell.
- **Pályatalálat vagy hibafeloldás.** Tele tárnál egy figyelembe vett pályakapcsoló-zárás, valamint a 2-es vagy 4-es retesz feloldása 500 ms-ra felfüggeszti az új adagolást és a lezárást. Új találat újraindítja ezt az időt. A kezelőgombok és a keresés saját tekercsének kiszűrt visszajelzése nem számítanak találatnak.
- **A védelem korlátja.** A tartósan hamis, fizikailag hihető tele képet a rendszer továbbra is elfogadhatja. A hosszabb kiadási szünet csökkenti a visszagurulással átfedő adagolás kockázatát. Az SW13 önmagában nem tudja azonosítani, melyik golyó érkezett.

Az igazolt forrás–cél átadás a gyors út, a visszatérési idő külön korlát a bizonytalan útra. Az MPF szintén külön tárgyalja a célkészülék általi visszaigazolást és a visszagurulási idő hangolását. [MPF kiadási időzítés](https://missionpinball.org/latest/finalization/ball_devices/)

| A kiadás állapota | Bemenet | Következő állapot és kimenet |
|---|---|---|
| Várakozik | A közös kapu nyitva | Egy impulzus, az igény lefoglalva, indul az érkezési határidő. |
| Úton van | Az impulzus véget ér | A tekercs lekapcsol. A kiadás tovább vár a bizonyítékra. |
| Úton van | Az új sávzárás összefér a kiadással, és a rendezett tár pontosan eggyel fogyott | Egy kiadás igazolható, nulla visszatéréssel. A sáv foglaltsága külön tiltja a következő adagolást. |
| Úton van | A tár változatlan vagy nőtt | A sávérkezés mellett távozási bizonyíték kell. Változatlan teljes tárnál ezt csak az egygolyós köztes csökkenés adhatja. Az út foglalt marad az egyeztetésig. |
| Úton van | Az érkezési határidő lejár és a megfigyelés kétértelmű | 6-os kód. Az igény foglalt marad. Halasztott egyeztetés, igazolt teljes begyűjtés vagy szerviz oldhatja fel az eset szabályai szerint. |
| A sáv foglalt | Kézi indítás, automatikus kilövés vagy begyűjtés kéri | A sáv kap impulzust. Ha a kontaktus zárt marad vagy ismét zár, a sáv kezelője vár és szükség szerint újralök. |
| A sáv nyitott | A nyitás szűrt és az út a beállított sávürítési szabály szerint felszabadult | A következő igény elbírálható. A sávnyitás pályára jutást önmagában nem igazol. |

A tár teljes állapotának ellenőrzésekor a firmware a rendezett maszk mellett friss és szabad kilövősávot és üres VUK-ot kér. A december 14-i kabinetnapló mutatja, hogy hibás optókép mellett az SW13 a golyó érkezését még helyesen jelezheti. Ezért a változatlan tele tár és az SW13 együtt sem igazol egy teljes kiadás–visszatérés ciklust.

### Mentés, multiball és lezárás

| Esemény | Pontos döntés |
|---|---|
| Első golyó, következő golyó, extra ball | Az aktív kör tulajdonosa egy indulási igényt ad. A summary alatt a fizikai kiadás vár, a már létező ACK/timeout nyitja a kaput. Az ismételt ACK nem hoz új igényt. |
| Multiball feltöltés | A mód célja 2–5. Rendezett készletből `kint = 5 − készlet`, így a sávban, UFO-ban és úton lévő golyó is kint van. Nyitott kiadás mellett nincs új döntés. Feltöltési engedély idején legfeljebb a célhiányig indul kiadás. A SpaceCoke utolsó golyójának jelenlegi késleltetése után a kaput újra ki kell értékelni. |
| Normál ball-save | A játék a rendezett visszatérések darabszámából ad mentési igényt a célhiány mértékéig. Első iterációban az általános drain időpontja a visszatérés megerősítésének ideje. A védelem lejárta után is teljesíthető a már megszerzett igény. Átfedésnél a visszatérés időpontja az egyeztetéskor rendelkezésre álló rendezett minta ideje. |
| DAVE | Aktív védelem és ismert készlet mellett a D/E jelzés a rendelkezésre álló keretig előrehozott cserét kérhet. Friss tárképnél és szabad kiadási útnál a csere a kifutó golyó visszakerülése előtt indulhat. A következő, az egyeztetési ablakba eső visszatérések darabszám szerint felhasználják a DAVE-jelzéseket. Ugyanaz a visszatérés legfeljebb egy igényt hoz létre. A 8 s-os ablak végén a párosítatlan jelzés diagnosztikai eseményként zárul. A hitelbe adott csere időzítését és az ablakot a kabineten kell megmérni. |
| Kiadás és mentési igény | Az impulzus lefoglal egy igényt. Igazolt átadás teljesíti. Bizonytalan átadásnál foglalt marad. A részleges tárból indított kiadás teljes táras feloldása után a még tartozott csere a közös kiadási kapun át újra kérhető. Célcsökkenéskor a még el nem indított igényeket újraértékeljük, a fizikailag elindult golyót rendezzük. |
| Multiball vagy labdavég | Pótlásra jogosult, illetve lefoglalt csere mellett várunk. Pótlás nélkül, rendezett számítás szerint legfeljebb egy kint lévő golyónál lezárható a multiball, akkor is, ha a rendezett készlet közvetlenül eléri az ötöt. Normál labdavéghez mind az öt golyó a tárban, üres kiadási út és UFO, lezárt művelet, rendezett mentési állapot és módengedély kell. A mód az eseményt körönként egyszer kapja. |
| Tilt, szerviz, Mayhem lezárás | Normál játékban az összesítő alatt és az első kiadásra várva az üresjárati tilt nem indít begyűjtést. Aktív tilt, szerviz vagy Mayhem-lezárás alatt az új igények leállnak, a még el nem indított mentések törlődnek. A már kiadott golyó útja megmarad a könyvelésben. A nem blokkoló begyűjtés a sávot és UFO-t saját, védett kimenetükkel üríti. A teljes tár eseményét az aktív tulajdonos kapja. |

A DAVE nyitott jelzéseinek kerete `5 − BIS − elszámolt foglalt sáv − foglalt VUK`. A sávot csak lezárt kiadás mellett vonjuk le, mert a függő kiadás golyóját a könyvelt tárkészlet még tartalmazza. Ha négy golyó van a tárban, egyetlen kint lévő golyóra két gyors D-jel is legfeljebb egy előrehozott cserét adhat.

A mentések felső korlátja `hiány = min(5, max(0, BIS + BIP + várt DAVE-visszatérések − 5))`, ahol `BIS` a könyvelt tárkészlet, `BIP` a cél. A kiadás elbírálása csak az előző művelet egyeztetése után fut, így a már kiadott golyó benne van az öt mínusz készlet értékében. Megerősített visszatéréskor először a megfelelő DAVE-jogosultságokat használjuk fel, utána a még szabad visszatérésekre alkalmazzuk az általános védelmet. A meglévő mentések és az újak összege legfeljebb a hiány lehet. Ezen túl a mód külön kérhet feltöltést a fennmaradó hiányra, amíg az erre vonatkozó engedély él. Az első golyó önálló módigény. Egy ciklusban legfeljebb egy igény kerülhet lefoglalásra.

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
        bool full_pending
        bool full_save_eligible
        bool full_conflict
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
        bool departure_seen
        bool lane_arrival_seen
        uint32 lane_arrival_ms
        bool full_serve_route_pending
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

Egy tárhoz egy aktuális készletkép és egy aktív kiadás tartozhat. A diagram múltbeli kiadásokat és készleteseményeket is ábrázol a napló összekapcsolásához. Normál működésben a mentéseket kis, korlátos darabszámként tároljuk körönként. A DAVE soron álló jogosultságát külön számoljuk, a program nem rendel egyedi azonosítót a fizikai golyókhoz. A firmware-ben a `feedSeq` az egyes tárimpulzusokat köti a diagnosztikai sorokhoz. Az ER-diagram logikai mezőket ábrázol. Firmware időzítéshez átfordulásbiztos eltelt időt használunk.

## 6. Mérési és ellenőrzési terv

Az itt leírt ellenőrzések eredményeit a 8. fejezet rögzíti. A kabinetre vonatkozó további mérések és a régi firmware-rel közös visszajátszás még nyitottak.

1. **Kabinetmérés.** Rögzítsük az egyes optók hiszterézises éleit, a mintavételi rést, a tár- és kilövőimpulzus élét, valamint SW13-at közös monoton időalapon. A 100 ms-os CSV mellett használjuk az új `T_EDGE` sorokat, mert két CSV-sor között átmehet egy golyó. Ellenőrizzük, hogy a plusz naplóterhelés nem okoz érdemi mintavételi réseket. Mérjünk 0–4 bent lévő golyóval, gyors egymásutánban és kiadással átfedve. Mérjük a leghosszabb köztes hihető mintát és a teljes rendeződést.
2. **Jelvisszajátszás.** A meglévő tesztpad marad a játékszabályok ellenőrzésére. A korábbi 30 ms-os általános maszkrendezetlenséget egészítsük ki optónkénti valós vagy szintetikus jelekkel. Legyen külön teszt `00111 → 10111 → 01111` egyetlen visszatérésre, azonos darabszámú köztes maszkokra, hosszú részleges takarásra, 3 → 5 ugrásra, nulla nettó változású kiadásra és visszatérésre, illetve hamis készletcsökkenésre. A mintavételi kimaradást, A4-tüskét, egyidejű többcsatornás zavart és időszámláló-átfordulást külön injektáljuk.
3. **A mag próbája.** A meglévő függvények helyére először a megfigyelő és a közös kiadási állapot kerül a tesztpadon. A mutánsok között legyen kimaradó ablakreset, impulzus végén idő előtti lezárás, nettó nulla hibás kezelése, DAVE dupla mentés és ismétlődő labdavég. A teszt ellenőrizze, hogy rendezett normál beérkezésből végül egy visszatérés születik, bizonytalan útra pedig nem jut második tárimpulzus.
4. **Összehasonlítás.** Ugyanazon bemeneti felvételeken futtassuk a régi és az új döntéseket, először kimenetvezérlés nélkül. Az eltérést időbélyeggel és okkal rögzítsük. Az elfogadás feltétele a tényleges firmware-fordítás, a meglévő regressziók és a célzott kabinetpróba. A mérésből hangolt határok mellett ellenőrizzük a mentési válaszidőt és a multiball feltöltési tempóját is.

A felülvizsgálat fő játékszabálybeli kérdése a DAVE-csere időzítése és a középső drain lejárati határa. A fizikai kérdés az, hogy a jelenlegi érzékelőkkel milyen gyakran marad kétértelmű az átfedő átadás. Ezek alapján dönthető el, melyik egyszerűsítés tartható meg a kabineten.

## 7. A bevezetés és javítások

| Firmware | Változás és következmény |
|---|---|
| `d0954bc` · december 8. | A készlet és a kiadás külön állapotot kapott. Egy időben legfeljebb egy tárkiadás lehet függőben. A visszatérés és a ballsave elszámolása a rendezett tárképből indul. A DAVE előre kiadhatja a cseregolyót, a DAVE-jelzéshez tartozó beérkezést később párosítjuk. |
| `82f6718` · december 8. | Bevezetésre került a 6-os kód és a halasztott egyeztetés. A részleges tárból indított kiadás teljes tárral feloldható, ha a sáv és a VUK üres. A teljes táras feloldáskor a `shoot` jelző törlődik. A korábban megszerzett csere akkor is teljesülhet, ha közben lejárt a ballsave. |
| `db413c0`, `4f8fb8b`, `7fbb800` · december 8. | A VUK 2 s-os impulzusközben is követi, hogy a golyó bent maradt-e. Tartós foglaltságnál egy védett ismételt lökést tud adni. Aktív játékban, ismert hiányzó golyó mellett a pályakeresés a slingeket és a pop bumpereket próbálja. A játékból nyitható szerviz kezeli a már kint lévő golyók begyűjtését és a frissítést követő visszatérést. |
| `a59e7e8` · december 9. | A 2-es és 4-es reteszelt hibánál aktív játékban is lehetséges a halasztott újraszinkron friss, teljes tár és szabad kiadási út mellett. A nyitó kiadást érintő 4-es kódnál külön kezeli, hogy az SW13 látta-e a golyót. |
| `1e5d064` · december 15. | Teljes → teljes tárképnél az SW13 mellé ténylegesen megfigyelt tárfogyás kell. Ezzel egy hibásan tele optókép nem hoz létre egymás után ballsave-kiadásokat. Az igazolt négygolyós tárkép utólag lezárhatja az eredeti kiadást, és a következő valódi visszatérés ismét menthető. |
| `611f325` · december 15. | Külön tele táras ellenőrzés, késői SW13-élek megőrzése, DAVE-keret, összesítő alatti tilt kezelése, új 4-es hibafeloldási feltétel és pufferelt optóél-napló. |

### Diagnosztika

| Kód | Jelentés és feloldás |
|---|---|
| 1 | Tartósan lyukas optómaszk. A rendezett mintára vonatkozó szabály állítja vissza a használható készletet. |
| 2 | Kiadás nélküli készletcsökkenés. A firmware tartja az elfogadott készletet. Teljes és szabad alaphelyzetben halasztott helyreállás lehetséges. |
| 4 | A függő kiadáshoz képest legalább két golyó hiányzik a rendezett tárképből. A 6-os várakozásból is elérhető. Teljes tárból indulva igazolt sávérkezés esetén új fogyási bizonyíték kell az automatikus feloldáshoz. |
| 5 | A tár pásztázásában 30 ms-nál nagyobb rés volt. Új rendeződési ablak indul. |
| 6 | Halasztott egyeztetés. A `TROUGH_RECHECK,6,WAITING` okai a hiányzó sávérkezés (`LANE_ARRIVAL_UNCONFIRMED`), hiányzó távozás (`SOURCE_DEPARTURE_UNCONFIRMED`), késői érkezés (`LATE_LANE_ARRIVAL`) vagy sávellentmondás (`RACK_LANE_CONFLICT`). |

A hibasorok a `feedSeq`, a könyvelt és megfigyelt készlet, a maszk és az érkezési jelek alapján köthetők a kiadáshoz. A sikeres egyeztetés vagy reteszfeloldás `TROUGH_SAFETY,OK` jelzést ad. A GUI erre törli a golyótár hibajelzését. A `SENSOR_DATA` sor 100 ms-os mintákban mutatja az A0–A5 értékeket, az állapotot és az utolsó kiadás okát. A `COIL` sorok a firmware kimeneti parancsait rögzítik. Az `SW` sorokkal együtt követhető a tárimpulzus, az SW13 és a kilövőimpulzus sorrendje.

### Eseménynapló a kabinetpróbához

A `SENSOR_LOG,START` a változatlan `SENSOR_DATA` mellett bekapcsolja az [él-naplózót](n_trough_log.ino). Az új sorok a tárolt mintából készülnek. A `feedSeq` és a firmware ideje alapján összevethetők az SW13 és a tekercsek naplójával.

```text
T_EDGE,ms,feedSeq,mask,flags,gapMs,A0,A1,A2,A3,A4
T_EDGE_LOST,darab
```

A `mask` legalsó bitje A0. A `gapMs` az előző pásztázás óta eltelt idő, az első sorban 0, 255 ms felett 255. Az A0–A4 értékek a hétmintás mediánok. Az A5 a `SENSOR_DATA` sorban maradt. A `T_EDGE` saját `flags` mezőjének kiosztása eltér a `SENSOR_DATA` állapotjelzőitől.

| Bitek | Jelentés |
|---|---|
| 0–1 | 0 nyugalom, 1 impulzus, 2 úton, 3 bizonytalan |
| 2, 3 | SW13 nyers és szűrt zárása |
| 4, 5 | Sávérkezés és megfigyelt tárfogyás |
| 6, 7 | Érvényes és rendezett maszk |
| 8, 9, 10 | Tele kép ellenőrzése, döntés felfüggesztve, sávellentmondás |
| 11–13 | Tárhibakód |

A hatmintás puffer a változásokat és a túl nagy mintaközöket tárolja. Ha a soros adón nincs elegendő hely, a küldés vár. Túlcsorduláskor a puffer ürülése után a `T_EDGE_LOST` jelzi a kimaradt bejegyzések számát. A kabineten ellenőrizni kell, hogy a GUI menti-e ezeket a sorokat.

## 8. Ellenőrzési eredmények

| Futás | Eredmény |
|---|---|
| December 8., első új mag | 50 tesztcsoportból 48 átment. A 2244 előállított helyzetben 189 bizonytalan átadás szerepelt. A 10 000 véletlen menetből 5 hibázott és 1744 lett bizonytalan mindkét gombprofilban. A jelentés a halasztott egyeztetés és a helyreállítás előtti állapotot rögzíti. |
| December 8., bővített mutációs handoff | Az akkori munkafán 125 mutánsból 71-et buktattak meg a tesztek, 53 túlélte a futást, 1 módosítás kívül esett a tesztpadon. A bővített teszt reprodukálta a részleges tárból indított, elakadt DAVE-cserénél beragadó `shoot` jelzőt. A javítását a részleges táras helyreállítás és a mentési igény megőrzése teszteli a későbbi tesztkészletben. |
| `1e5d064`, korábbi modellteszt | 63/63 tesztcsoport és 2244/2244 mátrixhelyzet átment. Mindkét gombprofilban 10 000 véletlen menet futott hiba és bizonytalan átadás nélkül. Az akkori, 20 elemes mutációs készlet mindegyikét kiszűrték a tesztek, a véletlen részhez profilként 200 maggal. |
| December 14-i hiba regressziója | A szintetikus visszajátszás mozgó golyó és működő SW13 mellett befagyasztja az optóképet 5/5 állapotban. A javítás előtt elbukik az egyetlen kiadást elváró ellenőrzés. A javítással egy tárimpulzus és egy kilövés után a 6-os ág vár, és a későbbi 4/5 tárkép új impulzus nélkül feloldja. Ezután egy valódi visszatérésből sikeres ballsave lesz. |
| További ellenőrzés az `1e5d064` javításon | A célzott tárteszt és mind a 113 Python-teszt átment. A Mega AVR fordítása sikerült, a program 232 559 bájtot, a globális változók 5 223 bájtot használnak. |
| `611f325` · modell és mutációk | 78/78 csoport, 2244/2244 mátrixhelyzet. Mindkét gombprofilban 10 000 véletlen menet hiba és bizonytalan átadás nélkül. A tesztek mind a 25 szándékos hibát felismerték. |
| `611f325` · célzott próbák | A korábbi 23 szintetikus próbafutásban jelzett 14 tünet egyike sem ismétlődött. A 800 ms-os hamis tele kép kétgolyós játékban nem indított harmadik golyót. Az 1000 ms-os hamis tele kép nem zárta le a kört. A 2000–2100 ms között vizsgált SW13-élek megmaradtak. |
| `611f325` · további ellenőrzés | 113 Python-teszt és 6 natív C++ teszt átment. A célzott tár-, analóg-, flipper- és RAM-próba is sikeres. A Mega 2560 fordítása 234 395 bájt programot és 5370 bájt globális RAM-ot használ. A helyi változóknak 2822 bájt marad. |

A teljes modellteszt és a mutánsok futtatása: `py -3.12 -B test/run_ballstack_model.py --seeds 10000 --mutation-seeds 200 --mutations`. A célzott regresszió futtatása: `py -3.12 -B test/run_trough_runtime.py`. A szimuláció a valódi készlet- és játékszabály-függvényeket futtatja elkülönített fizikai modellel. A normál zajmodell és a célzott hibainjektálás teszteseteket fed le. A kabineten előforduló jelhibák gyakorisága ebből nem határozható meg. [A tesztpad leírása](test/README.md)

### Kabinetpróbák

- **Korábbi próba.** A kabinetbeszámoló szerint két normál játék és egy Multiball Mayhem során a tár jól működött. A VUK-ban golyó ragadt, ez külön vezérlési javítást kapott.
- **December 9.** A `session_20261209_075434.csv` napló egy váratlan 5 → 4 készletcsökkenést és egy kiadást követő, 5 → 2 tárképpel jelzett 4-es hibát rögzített. Ezeket a szituációkat a célzott regresszió lefedi. A változásból önmagában nem következik az optójel villamos oka.
- **December 14.** A `session_20261214_190506.zip` rövid szervizmenüs rögzítés. A hibás indítás a `session_20261214_190508.zip` fájlban látszik. Az első tárimpulzus kezdő kiadás volt (`1`), a következő négyet ballsave kérte (`2`). Az első négy kiadás alatt az A0–A4 minden naplózott mintában foglaltnak látszott, miközben az SW13 ismételten érzékelte a sávba érkező golyókat. Az ötödik kiadás után a tárkép rövid időre nullára váltott, és 4-es hiba jelent meg. A teljes táras újraszinkront egy hatodik tárimpulzus követte. Ennél nem volt igazolt érkezés, ezért a gép 6-os hibával várakozott.
- **Még ellenőrizendő.** A `611f325` verzióval végzett kabinetpróba eredménye még hiányzik. A fontos esetek a normál első kiadás, valódi ballsave, Mayhem és a bizonytalan átadásból való helyreállás. Az A0–A4 közös állapotváltozásának villamos oka nyitott. A 100 ms-os naplót és a `T_EDGE` sorokat érdemes összevetni a közös táp vagy referencia mérésével. Mérjük meg, előfordulhat-e valódi visszatérés az első sávnyitás utáni 500 ms-ban. Ellenőrizzük a két DAVE-kifutót, a védelem végén érkező golyót, a részleges tárból történő feltöltés tempóját és a 4-es hiba utáni új 4/5 jelet.
