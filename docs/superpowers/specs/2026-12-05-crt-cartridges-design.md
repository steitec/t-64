# t-64: Steckmodule (.crt) – Design

Stand: 2026-12-05

## Absicht

t-64 (C64-Emulator auf dem LilyGO T-Deck) lädt bisher nur Disketten-Images (`.d64`). Viele C64-Spiele gibt es
aber nur oder am besten als Steckmodul im `.crt`-Format, zum Beispiel die deutsche EasyFlash-Version von
„Maniac Mansion & Zak McKracken“. t-64 soll deshalb **allgemein Steckmodule** laden können. Maßstab für
„fertig“ ist, dass **Maniac Mansion & Zak McKracken (EasyFlash, de)** spielbar ist und sich Spielstände speichern
lassen.

## Ziele

- `.crt`-Dateien aus `/c64/` auf der SD-Karte starten, und zwar aus derselben Spieleliste wie die `.d64`.
- Unterstützte Modultypen in der ersten Runde (CRT-Hardwaretyp in Klammern):
  - normale Module 8 KB / 16 KB / Ultimax (0, über die EXROM/GAME-Bytes im Header)
  - Ocean (5)
  - Magic Desk (19)
  - EasyFlash (32), einschließlich Flash-Schreiben (Spielstände)
- Spielstände, die ein Modul in seinen Flash schreibt, landen in einer eigenen Datei `<name>.sav` neben der
  `.crt`. Die `.crt` selbst wird **nie** verändert.
- Die Modulschicht ist so gebaut, dass ein weiterer Modultyp nur eine kleine zusätzliche Klasse braucht.
- `scripts/t64_upload.py` und die USB-Upload-Gegenseite in der Firmware nehmen auch `.crt` (und `.sav`) an.

## Nicht-Ziele

- Freezer- und Utility-Module (Action Replay, Final Cartridge, Retro Replay usw.)
- Grafik im Ultimax-Modus (der VIC sieht dort ROMH bei $3000/$7000/$B000/$F000). Das wird erst nachgerüstet,
  wenn ein konkretes Modul es zum Anzeigen braucht. EasyFlash nutzt Ultimax nur kurz beim Start.
- Snapshots mit eingestecktem Modul. `Snapshot.cpp` speichert den Modulzustand nicht; das bleibt so.
- Modul und Diskette gleichzeitig (Modul + `.d64` angehängt) ist kein Ziel, darf aber auch nicht abstürzen.
- Andere Boards als T-Deck müssen nicht getestet werden, dürfen aber nicht kaputtgehen (gemeinsamer Kern).

## Anti-Ziele (wäre ein Fehlschlag, auch wenn Module laufen)

- Die vorhandenen `.d64`-Spiele laufen langsamer oder schlechter als vorher.
- Eine `.crt` wird beschädigt oder überschrieben.
- Ein unbekannter oder kaputter Modultyp lässt t-64 abstürzen oder hängen, statt eine Meldung zu zeigen.
- Ein Spielstand geht verloren, weil die `.sav` nur beim Beenden geschrieben wird (das T-Deck wird oft einfach
  ausgeschaltet).

## Ausgangslage im Code

- `src/C64Sys.cpp`: `getMem()`/`setMem()` entscheiden über eine `if`-Kette mit `bankARAM`, `bankDRAM`, `bankERAM`,
  `bankDIO`, die `decodeRegister1()` aus den unteren drei Bits von $01 setzt. EXROM/GAME, ROML/ROMH, I/O1
  ($DE00–$DEFF) und I/O2 ($DF00–$DFFF) gibt es nicht.
- Der VIC (`src/VIC.cpp`) greift über Zeiger direkt auf `ram` und das Zeichen-ROM zu. In allen Modi außer Ultimax
  ist das auch mit Modul korrekt.
- Spieleliste: `src/tdeck/logic/D64List.cpp` (`buildD64List`, `d64NameLoadable`) filtert auf `.d64`, die
  Startlogik ist `TDeckMenu::attachGame()` in `src/tdeck/TDeckMenu.cpp`.
- USB-Upload: `src/tdeck/SerialUpload.cpp`, Host-Seite `scripts/t64_upload.py`.
- Tests: PlatformIO-Umgebung `native`, Testordner `test/test_logic_*`.
- Das T-Deck hat 8 MB PSRAM (`BOARD_HAS_PSRAM`, `ps_malloc`). Modul-ROMs (EasyFlash bis 1 MB) passen dorthin.

## Wege (Approaches)

1. **Modulschicht mit Speichertabelle** – *gewählt.* Lese- und Schreibzugriffe laufen über eine Tabelle mit
   16 Einträgen (je 4 KB), die angibt, was dort liegt: RAM, BASIC, KERNAL, Zeichen-ROM, I/O, ROML, ROMH, offen.
   Die Tabelle wird nur neu berechnet, wenn sich $01, EXROM oder GAME ändern. Jeder Modultyp ist eine Klasse
   hinter einer gemeinsamen Schnittstelle. Vorteile: Ein neuer Modultyp kostet nur eine Klasse, und der häufigste
   Codepfad wird eher schneller. Nachteil: Der Eingriff in den Emulatorkern ist größer und muss gegengetestet
   werden.
2. **Zusätzliche Abfragen in der bestehenden `if`-Kette.** Weniger Arbeit, aber jeder Modultyp verlängert den
   häufigsten Codepfad und macht ihn langsamer. Für „allgemein Module“ wäre das eine Sackgasse. Verworfen.
3. Teile eines anderen Emulators übernehmen: kam nicht in die engere Wahl. Die Architektur von t-64 ist zu
   verschieden; als Referenz für das Verhalten der Hardware sind andere Emulatoren (z. B. VICE) aber erlaubt.

Der Benutzer hat Weg 1 gewählt.

## Entscheidungen des Benutzers

- Allgemeine Modulunterstützung; Maniac Mansion (EasyFlash) muss laufen.
- Saubere Modulschicht (Weg 1).
- Spielstände in einer eigenen `.sav`-Datei, die `.crt` bleibt unverändert.

## Entwurf

### Speicherabbildung (PLA)

- Die Speicherkonfiguration ergibt sich aus LORAM/HIRAM/CHAREN (Bits 0–2 von $01) und den Leitungen EXROM/GAME
  des Moduls, wie beim echten PLA (32 Kombinationen; Standardtabelle aus der C64-Dokumentation).
- Daraus wird eine Tabelle `readMap[16]` / `writeMap[16]` erzeugt (je 4-KB-Block). Für ROM-Bereiche reicht für
  das Lesen ein Zeiger auf den Speicher plus Offset. Nur für I/O und modulgesteuerte Bereiche braucht es einen
  Sonderfall. Wie genau die Tabelle aussieht (Zeiger und Kennungen gemischt, `switch` über Kennungen o. ä.),
  entscheidet der Umsetzer nach Messung.
- Ohne Modul muss das Ergebnis **bitgenau** dem heutigen Verhalten entsprechen.
- Schreiben in einen ROM-Bereich geht weiterhin in das darunterliegende RAM. Ausnahmen sind Bereiche, die das
  Modul für sich beansprucht (Ultimax ROML/ROMH, Flash-Schreiben bei EasyFlash). Dort wird das Modul gefragt.
- Ultimax: $1000–$7FFF und $A000–$CFFF sind für die CPU offen (Lesen liefert einen festen Wert, z. B. $FF oder
  den letzten Buswert; Schreiben wird verworfen oder geht ins RAM, je nachdem, was Referenzemulatoren tun).
- I/O1 ($DE00–$DEFF) und I/O2 ($DF00–$DFFF) werden ans Modul durchgereicht, wenn eines steckt. Ohne Modul gilt
  das heutige Verhalten.

### Modul-Schnittstelle

Eine abstrakte Klasse (Arbeitsname `Cartridge`) mit etwa diesen Aufgaben:

- `reset()`: Zustand nach Kaltstart (Bank 0, Start-EXROM/GAME)
- `exrom()` / `game()`: aktuelle Leitungen. Ändern sie sich, wird `C64Sys` benachrichtigt, das die
  Speichertabelle neu berechnet.
- Lesen und Schreiben für ROML ($8000–$9FFF), ROMH ($A000–$BFFF bzw. $E000–$FFFF in Ultimax), I/O1, I/O2
- `tick()` oder Zeitstempel für verzögertes Speichern (siehe `.sav`), falls nötig

Eine Fabrikfunktion liest eine `.crt`-Datei, prüft sie und liefert das passende Modulobjekt oder einen Fehler
mit Klartext (unbekannter Typ, kaputter Header, zu groß).

### .crt-Parser

- Header: Kennung `C64 CARTRIDGE   `, Headerlänge (Big Endian), Version, Hardwaretyp, EXROM, GAME, Name.
- Danach `CHIP`-Pakete: Länge, Chiptyp (ROM/RAM/Flash), Bank, Ladeadresse, Größe, Daten.
- Die Daten kommen ins PSRAM. Der Parser ist reine Logik ohne Hardwarebezug, damit er in der `native`-Umgebung
  testbar ist (vorgegebene Byte-Puffer statt SD-Karte).

### Modultypen

- **Normal (0):** 8 KB (EXROM aktiv), 16 KB (EXROM+GAME), Ultimax (nur GAME) laut Header.
- **Ocean (5):** Bankumschaltung durch Schreiben nach $DE00 (Bank in den unteren Bits), Banks in ROML (und ROMH
  bei den 16-KB-Varianten).
- **Magic Desk (19):** Bank durch Schreiben nach $DE00; Bit 7 schaltet das Modul ab (EXROM inaktiv).
- **EasyFlash (32):**
  - 64 Bänke × (8 KB ROML + 8 KB ROMH), also zwei Flash-Chips mit je 512 KB
  - $DE00: Bankregister; $DE02: Steuerregister (GAME, EXROM, Modus-Bit, LED). Nach dem Reset Start im
    Ultimax-Modus, wie beim echten Modul mit Boot-Jumper.
  - 256 Byte RAM bei $DF00–$DFFF
  - Flash-Befehle der AM29F040-Chips nachbilden: Reset, Autoselect (Hersteller-/Geräte-ID), Byte programmieren
    (nur 1→0), Sektor löschen (64 KB = 8 Bänke eines Chips), Chip löschen. Statusabfrage so, dass der EAPI-Treiber
    im Modul (der mit der `.crt` mitkommt) zufrieden ist; Schreibvorgänge dürfen sofort abgeschlossen sein.
  - Nicht in der `.crt` enthaltene Bänke sind gelöschter Flash ($FF).

### Spielstände (.sav)

- Dateiname: `<crt-name ohne .crt>.sav` im selben Ordner.
- Inhalt: nur die Flash-Bereiche, die sich gegenüber der `.crt` geändert haben, mit einem kleinen Header
  (Kennung, Version, Modultyp, Prüfsumme/CRC der zugehörigen `.crt`, damit eine `.sav` nicht auf ein anderes
  Modul angewendet wird). Feinheiten des Formats entscheidet der Umsetzer.
- Laden: beim Start des Moduls wird eine passende `.sav` über die Daten aus der `.crt` gelegt. Passt sie nicht
  (falsche CRC, kaputt), wird sie ignoriert, nicht gelöscht, und es gibt einen Log-Eintrag.
- Schreiben: ein paar Sekunden (etwa 2–3 s) nach dem letzten Flash-Schreibzugriff des Spiels, außerhalb des
  Emulations-Hotpaths. Erst in eine temporäre Datei, dann umbenennen, damit ein Abbruch keine halbe `.sav`
  hinterlässt.
- „Modul zurücksetzen“ = `.sav` löschen (z. B. mit `t64_upload.py rm`). Ein eigener Menüpunkt ist nicht nötig.

### Bedienung auf dem T-Deck

- `D64Entry.file` speichert heute den Namen ohne `.d64`, und `currentGame`/`loadGamePort` hängen daran. Ein
  Eintrag muss künftig seine Art (Diskette/Modul) kennen. Gibt es `Foo.d64` und `Foo.crt`, erscheinen beide.
  Der gemerkte Joystick-Port darf für beide gelten.
- Die Spieleliste zeigt `.d64` und `.crt` gemeinsam, alphabetisch. Ob Module optisch markiert werden, entscheidet
  der Umsetzer (z. B. ein kurzes Kennzeichen), solange die Namen lesbar bleiben (38 Zeichen).
- Ein Modul auswählen: Diskette abhängen, Modul einstecken, Kaltstart. Ein `.d64` auswählen, während ein Modul
  steckt: Modul abziehen, dann wie bisher.
- Fehler beim Laden (unbekannter Typ usw.) werden wie bei einem nicht ladbaren `.d64` als Meldung angezeigt; die
  Liste bleibt bedienbar.
- Joystick-Port: wie bei `.d64` pro Spiel gemerkt (`loadGamePort`), Standard Port 2.
- Der Hinweistext bei leerem Ordner („Put .d64 files…“) nennt auch `.crt`.

### Upload

- `SerialUpload.cpp` filtert weder nach Endung noch nach Größe (geprüft: nur Namenslänge ≤ 200, kein `/`).
  `.crt` und `.sav` lassen sich also schon heute hochladen. Nur die Hilfetexte (`t64_upload.py`, `docs/TDECK.md`)
  nennen künftig auch `.crt`.
- Ein Upload von 1 MB (EasyFlash) einmal auf dem Gerät prüfen.

## Prüfung

- **Automatische Tests (native):** CRT-Parser (gültige Header, alle vier Typen, kaputte Dateien), PLA-Tabelle (alle
  32 Kombinationen gegen die Referenztabelle; ohne Modul identisch zum alten Verhalten), EasyFlash-Register und
  Flash-Befehlsfolgen, `.sav` erzeugen/laden/ablehnen, Spieleliste mit gemischten `.d64`/`.crt`.
- **Auf dem Gerät:**
  - Maniac Mansion & Zak McKracken (EasyFlash, de): beide Spiele starten, spielen, speichern, T-Deck aus- und
    einschalten, Spielstand laden.
  - mindestens je ein Modul der Typen Normal 8 KB/16 KB, Ocean und Magic Desk
  - Gegentest: die vorhandenen `.d64`-Spiele (Boulder Dash, Grog's Revenge, Defender of the Crown, Commando,
    Raid over Moscow, Pac-Man) laufen wie vorher.
- **Geschwindigkeit:** Emulationstempo mit und ohne Modul gegen den Stand vor dem Umbau messen (z. B. CPU-Zeit pro
  Frame oder Anteil verpasster Frames, vorher/nachher mit demselben Spiel). Ohne Modul darf es nicht langsamer
  werden. Modul-ROM liegt im PSRAM; falls das messbar bremst, häufig genutzte Bänke in internes RAM kopieren.

## Dem Umsetzer überlassen

- Genaue Form der Speichertabelle und der Klassenschnittstelle
- Dateiformat der `.sav` im Detail
- Ob Module in der Liste markiert werden und wie
- Testmodule für die Typen Normal/Ocean/Magic Desk (frei verfügbare Homebrew-Module bevorzugen)
- Verhalten des offenen Busses im Ultimax-Modus (an einem Referenzemulator orientieren)

## Vom Assistenten getroffene Annahmen (vom Benutzer bestätigt am 2026-12-05)

- Erste Runde: Normal, Ultimax, Ocean, Magic Desk, EasyFlash; keine Freezer.
- `.crt` in derselben Liste wie `.d64`, Start als Kaltstart mit Modul, klare Fehlermeldung bei unbekanntem Typ.
- `.sav` wird verzögert nach dem letzten Flash-Schreibzugriff geschrieben, nicht beim Beenden.
- Ultimax-Grafik erst bei Bedarf.
- Tests in der `native`-Umgebung plus Prüfung auf dem Gerät.

## Beim Gegenlesen selbst entschieden

- Gibt es `Foo.d64` und `Foo.crt`, stehen beide in der Liste, und sie teilen sich den gemerkten Joystick-Port.
- Kaputte oder unpassende `.sav` wird ignoriert, nicht gelöscht.
- Löschen und Neuschreiben der `.sav` über eine temporäre Datei plus Umbenennen.
- Zum Upload ist keine Firmware-Änderung nötig, nur die Hilfetexte werden angepasst.
