# Éter – fejlesztési kérések (állapot: 2026-12-06, 0.52.1)

A funkciólista a GitHub-beküldők kéréseiből. A teljes táblázat: `Éter_fejlesztési_kérések.xlsx` (a felhasználónál).
A „#” a táblázat sorszáma. Méret/munka a Claude becslése (nap).

## Kész (kiadva)
Hangtár importálása CSV/TXT/M3U-ból (0.51.0) · Választható playlist-nézet (0.50.0) · Csend levágása (Trim, 0.49.0) · Intel macOS build (0.48.0) ·
Műfaj mező és szabály (0.52.0) · Gyors voice track, intróra segue (0.47.0), kérések fix elem előtt (0.51.1, 0.52.1), kitöltés fix elemek közt (0.51.2).

## Nyitott

| # | Kérés | Állapot | Méret | Munka | Ami már megvan | Ami még kell | Döntés / kérdés |
|---|-------|---------|-------|-------|----------------|--------------|-----------------|
| 2 | Állomás-arculat: színek és logó, váltás óra vagy műsor szerint | Részben | Nagy | 3,5 | Beállítások → Megjelenés: szerepenkénti színek, lejátszószínek, egyéni színek a kategóriákhoz, sémákhoz, cartwallokhoz | Logó a főablakban, az info panelen, a webes távvezérlőn, az indítóképernyőn; több arculat mentése profilként; váltás a heti rácsban (órára vagy műsorra) vagy időzített eseménnyel | Hol látszódjon a logó? Elég az óránkénti váltás, vagy műsoronként is kell? |
| 3 | A C lejátszó elrejtése, ha nem kell | Nincs | Közepes | 1,5 | Három fix lejátszó (A/B/C), felváltva | Egyszerű (0,5 nap): a C magától összecsukódik, amíg üres. Teljes: kétlejátszós mód, a C csak akkor jelenik meg, ha egy átmenethez három kell | Csak elrejtés, vagy valódi kétlejátszós mód? |
| 6 | Automatikus felvétel a beszédről (amikor nem szól zene), fájlok egy mappába | Nincs | Közepes | 2 | Hangbemenet felvétele (voice track a Mix editorban, Mixdown), Mikrofon (ON AIR) gomb, MP3/WAV írás | Figyelő, amely indítja a felvételt, ha nincs zene vagy a mikrofon be van kapcsolva, és leállítja, ha a zene visszajön; fájlnév dátum+idő szerint; beállítások: mappa, formátum, minimális hossz, előtekerés, régi fájlok törlése | A mikrofonbemenetet vegye fel, vagy a teljes adásképet? **Előbb GUI-terv.** |
| 7 | Axia (Livewire) panel támogatása | Nincs | Nagy | 3 | MIDI-vezérlés, távvezérlő protokoll, webhookok | Livewire LWRP (TCP) GPIO: konzolgomb/fader indítja a lejátszót, ON AIR jelzés és lámpa vissza a konzolra; beállítási oldal | Hardver nélkül nem tesztelhető. Melyik eszköz (Element, iQ, Fusion, xNode GPIO), milyen funkciók? |
| 10 | Egyszerűbb műsorvezetői nézet | Nincs | Nagy | 3 | Mini mix, info ablak, jegyzetek panel, dokkolható panelek | Külön nézet: nagy kijelzés (mi szól, mi következik), visszaszámlálók (intro, vége, következő fix), jegyzetek, mikrofon; a beállító vezérlők rejtve; váltás egy gombbal | **Előbb GUI-terv.** |
| 11 | Másolás másik kategóriába (egy fájl több kategóriában) | Nincs | Nagy | 5 | Elemenként egy kategória, áthelyezés | Kapcsolótábla elem–kategória (sémaváltás); át kell írni: ütemező, szűrők, hangtár, MySQL-szinkron, webes távvezérlő, statisztikák. Olcsóbb (2–3 nap): másodlagos kategóriák csak az ütemezőnek | Csak az ütemezőnek kell, vagy mindenhol? |
| 14 | Kapcsolódó előadók, előadócsoportok | Részben | Közepes | 2 | Előadó-elválasztás az ütemezőben; közös előadók szétbontása (feat., &, beállítható elválasztók); előadói adatok a MusicBrainz aliasokkal | Előadócsoport-szerkesztő (zenekar és tagjai szólóban), az elválasztásnál egy előadónak számítanak; javaslatok MusicBrainz kapcsolatokból | |
| 17 | Egyenletes hangerő a kimeneten (OUT) külső hangprocesszor (Stereo Tool) felé – GitHub #24 | Részben | Közepes | 3 | Stream-enkóderekhez hangfeldolgozó (AGC, kompresszor, true-peak limiter, BS.1770 mérés); elemenként kézi hangerőgörbe | 1) elemenkénti hangosság-kiegyenlítés (~2 nap): háttérelemzés méri (EBU R128, LUFS), lejátszáskor célszintre hoz (pl. −18 LUFS, korlátozott erősítés), kategóriánként kivétel, hangtár-oszlop. 2) opcionális lassú AGC a fő kimeneten (~1 nap), limiter/kompresszor nélkül | Elég-e az elemenkénti kiegyenlítés, vagy a kimeneti AGC is kell? Alapértelmezett célszint (−18 vagy −16 LUFS)? A mikrofonra nem hat. |

## Egyéb függő téma
- A német és holland fordítás gépi, anyanyelvi átnézésre vár.
- Weblate / #28-as PR: döntés függőben.
- Távoli szerkesztő: playlist-nézetváltó (a főablakban kész, a távoli szerkesztő külön táblát használ; ~fél nap).
- Adományozás beállítása (a felhasználó oldalán).
