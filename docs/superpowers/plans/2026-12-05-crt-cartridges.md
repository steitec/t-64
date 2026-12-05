# Steckmodule (.crt) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** t-64 lädt `.crt`-Module (Normal/Ultimax, Ocean, Magic Desk, EasyFlash mit Flash-Speichern in `.sav`) aus der
Spieleliste; Maniac Mansion & Zak McKracken (EasyFlash, de) läuft und speichert.

**Architecture:** Neue, plattformneutrale Modulschicht in `src/cart/` (nur C++17-Standardbibliothek, in der
`native`-Umgebung getestet): PLA-Tabelle, `.crt`-Parser, Flash-Baustein, Modulklassen, `.sav`-Format. `C64Sys`
ersetzt die `bank*`-`if`-Kette durch eine 16-Block-Tabelle (`Area readMap[16]`) und reicht ROML/ROMH/I/O1/I/O2 an
ein optionales `Cartridge`-Objekt weiter. Die T-Deck-Schicht (`src/tdeck/`) lädt Module und `.sav` von der SD-Karte
und baut sie in Spieleliste und Menü ein.

**Tech Stack:** C++17, PlatformIO (`tdeck`: ESP32-S3/Arduino, `native`: Unity-Tests), Python-Hostskript.

**Spec:** `docs/superpowers/specs/2026-12-05-crt-cartridges-design.md`

## Global Constraints

- `.crt` wird nie geschrieben oder verändert; Spielstände nur in `<name>.sav` im selben Ordner (`/c64/`).
- Ohne Modul muss die Speicherabbildung bitgenau dem heutigen Verhalten entsprechen; die `.d64`-Spiele dürfen nicht
  langsamer werden.
- Unbekannter/kaputter Modultyp: Meldung, kein Absturz, kein Hänger; die Liste bleibt bedienbar.
- `.sav` wird ca. 2,5 s nach dem letzten Flash-Schreibzugriff geschrieben (nicht erst beim Beenden), über
  `<name>.sav.tmp` + Umbenennen.
- Code in `src/cart/` nutzt keine Arduino-/ESP-Header (läuft auch in `native` und im Linux-Build, `Makefile` sammelt
  `src/**/*.cpp` automatisch).
- Anzeigenamen höchstens 38 Zeichen; UI-Texte auf Englisch (wie seit 0.1.2).
- Commits und Doku ohne „Claude“/„Co-authored-by“. Tests: `~/.platformio/penv/bin/pio test -e native`,
  Build: `~/.platformio/penv/bin/pio run -e tdeck`.
- Nicht im Umfang: Freezer-Module, Ultimax-Grafik im VIC, Snapshots mit Modul.

## Review Focus

1. Kaputte oder abgeschnittene `.crt` (CHIP-Paket länger als die Datei, Bank ≥ 64, Größe 0, falsche Kennung) →
   Fehlertext, kein Lesen außerhalb des Puffers. Test in Task 2.
2. Reset-Vektor im Ultimax-Modus kommt aus dem Modul-ROMH, nicht aus dem KERNAL (EasyFlash bootet so). Tests in
   Task 1 (Tabelle) und Task 5 (Boot-Zustand), Prüfung auf dem Gerät in Task 9.
3. `.sav` von einem anderen Modul, abgeschnitten oder falsche Version → ignoriert, nicht gelöscht. Test in Task 6.
4. Ausschalten oder „Back to T-Boot“ kurz nach dem Speichern, bevor die 2,5 s um sind → Spielstand trotzdem auf der
   Karte. Test in Task 6 (`pending()`), Gerät in Task 9.
5. Diskettenwechsel im Spiel ohne Modul darf **nicht** resetten; nur wenn ein Modul steckt, wird beim Wählen einer
   `.d64` abgezogen und neu gestartet. Test in Task 8.

---

### Task 1: PLA-Tabelle (`MemMap`) und Testumgebung

**Files:**
- Create: `src/cart/MemMap.h`, `src/cart/MemMap.cpp`
- Modify: `platformio.ini` (`[env:native]`)
- Test: `test/test_logic_cart_memmap/test_main.cpp`

**Interfaces:**
- Produces:
  ```cpp
  enum class Area : uint8_t { RAM, BASIC, KERNAL, CHAR, IO, ROML, ROMH, OPEN };
  // cpuPort = $01 & 7 (Bit0 LORAM, Bit1 HIRAM, Bit2 CHAREN); exrom/game = Leitung aktiv (low)
  void computeMemMap(uint8_t cpuPort, bool exromActive, bool gameActive, Area out[16]);
  ```

- [ ] **Step 1: `platformio.ini` [env:native] erweitern**
  `build_flags = -std=gnu++17 -I src/tdeck/logic -I src/cart`, `build_src_filter = -<*> +<tdeck/logic/> +<cart/>`.

- [ ] **Step 2: Failing test schreiben**
  Referenztabelle als Testdaten (Blöcke $0–$7 und $C sind außerhalb Ultimax immer RAM; Spalten = $8000/$A000/$D000/$E000):

  | EXROM/GAME aktiv | Port 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
  |---|---|---|---|---|---|---|---|---|
  | keins (Standard) | R,BAS,IO,KER | R,R,IO,KER | R,R,IO,R | alles R | R,BAS,CH,KER | R,R,CH,KER | R,R,CH,R | alles R |
  | nur EXROM (8K) | ROML,BAS,IO,KER | R,R,IO,KER | R,R,IO,R | alles R | ROML,BAS,CH,KER | R,R,CH,KER | R,R,CH,R | alles R |
  | beide (16K) | ROML,ROMH,IO,KER | R,ROMH,IO,KER | R,R,IO,R | alles R | ROML,ROMH,CH,KER | R,ROMH,CH,KER | alles R | alles R |
  | nur GAME (Ultimax) | für jeden Port: $0=RAM, $1–$7=OPEN, $8/$9=ROML, $A/$B/$C=OPEN, $D=IO, $E/$F=ROMH |

  Tests: `test_standard_modes_match_table`, `test_8k_modes_match_table`, `test_16k_modes_match_table`,
  `test_ultimax_all_ports` – je alle 8 Ports, alle 16 Blöcke gegen die Tabelle (Blöcke $8/$9 = Spalte 1,
  $A/$B = Spalte 2, $D = Spalte 3, $E/$F = Spalte 4).

- [ ] **Step 3: Test laufen lassen** – `~/.platformio/penv/bin/pio test -e native -f test_logic_cart_memmap`
  Expected: FAIL (Header fehlt).

- [ ] **Step 4: `computeMemMap` implementieren** (Fallunterscheidung oder Lookup-Tabelle, freie Wahl).

- [ ] **Step 5: Test laufen lassen** – Expected: 4 Tests PASS; danach `pio test -e native` gesamt PASS.

- [ ] **Step 6: Commit** – `git commit -m "feat(cart): PLA memory map for cartridge modes"`

---

### Task 2: CRC32 und `.crt`-Parser

**Files:**
- Create: `src/cart/Crc32.h`, `src/cart/CrtFile.h`, `src/cart/CrtFile.cpp`
- Modify: `src/tdeck/SerialUpload.cpp` (eigene `crc32Update` durch `Crc32.h` ersetzen)
- Test: `test/test_logic_cart_crt/test_main.cpp`

**Interfaces:**
- Produces:
  ```cpp
  // Crc32.h (header-only): gleiche Semantik wie bisher in SerialUpload.cpp
  uint32_t crc32Update(uint32_t crc, const uint8_t *p, size_t n);
  uint32_t crc32(const uint8_t *p, size_t n);   // vollständige CRC32 (zlib-kompatibel)

  struct CrtChip { uint16_t type; uint16_t bank; uint16_t loadAddr; uint16_t size; const uint8_t *data; };
  struct CrtImage { uint16_t hwType; bool exromActive; bool gameActive; std::string name; std::vector<CrtChip> chips; };
  bool parseCrt(const uint8_t *data, size_t len, CrtImage &out, std::string &err);
  ```
  `data`-Zeiger zeigen in den übergebenen Puffer (der Aufrufer hält ihn, bis das Modul gebaut ist).

- [ ] **Step 1: Failing tests schreiben** – Hilfsfunktion im Test `makeCrt(hwType, exromByte, gameByte, chips)` baut
  Header (Kennung `"C64 CARTRIDGE   "`, Headerlänge 0x40 Big Endian, Version 0x0100, Typ Offset 0x16 BE, EXROM
  0x18, GAME 0x19, Name 0x20 32 Byte) und `CHIP`-Pakete (Paketlänge BE inkl. 0x10 Header, Typ, Bank, Ladeadresse,
  Größe, alles BE). Tests:
  - `test_crc32_known_value`: `crc32("123456789")` == `0xCBF43926`
  - `test_parses_8k_normal`: Typ 0, EXROM-Byte 0, GAME-Byte 1 → `exromActive==true`, `gameActive==false`, 1 Chip
    Ladeadresse `0x8000`, Größe 8192, `data[0]` stimmt
  - `test_parses_easyflash_many_chips`: Typ 32, 3 Chips (Bank 0 $8000, Bank 0 $A000, Bank 5 $8000) → Reihenfolge
    und Bänke stimmen
  - `test_rejects_bad_signature`, `test_rejects_truncated_header` (Länge 0x30)
  - `test_rejects_chip_past_end`: Paket meldet 8192 Byte, Datei endet nach 100 → `false`, `err` nicht leer
  - `test_rejects_zero_size_chip`, `test_header_length_honoured` (Headerlänge 0x50 mit Füllbytes)
  - `test_name_trimmed`: Name ohne abschließende Nullbytes

- [ ] **Step 2: Tests laufen lassen** – `pio test -e native -f test_logic_cart_crt` → FAIL.

- [ ] **Step 3: `Crc32.h` und `parseCrt` implementieren**; jede Längenprüfung vor dem Lesen; Bank ≥ 256 oder
  Paketlänge < 0x10 + Größe → Fehler. `SerialUpload.cpp` nutzt danach `Crc32.h`.

- [ ] **Step 4: Tests laufen lassen** → PASS; `pio run -e tdeck` baut.

- [ ] **Step 5: Commit** – `git commit -m "feat(cart): .crt parser and shared CRC32"`

---

### Task 3: Flash-Baustein AM29F040 (`Flash040`)

**Files:**
- Create: `src/cart/Flash040.h`, `src/cart/Flash040.cpp`
- Test: `test/test_logic_cart_flash/test_main.cpp`

**Interfaces:**
- Produces:
  ```cpp
  class Flash040 {               // 512 KB = 64 Bänke à 8 KB
  public:
    static constexpr uint32_t SIZE = 0x80000;
    explicit Flash040(uint8_t *mem);   // mem gehört dem Aufrufer, SIZE Bytes
    uint8_t read(uint32_t addr) const;  // addr = bank * 0x2000 + offset
    void write(uint32_t addr, uint8_t val);
    void resetState();                  // Befehlszustand -> Lesen
    bool bankDirty(uint8_t bank) const;
    void markDirty(uint8_t bank);
    uint32_t writeCount() const;        // steigt bei jedem Programmier-/Löschvorgang
  };
  ```
  Befehle (Adressvergleich mit `addr & 0x7FF`): `$555←$AA`, `$2AA←$55`, dann `$555←$A0` = nächster Schreibzugriff
  programmiert (`mem[a] &= v`), `$555←$90` = Autoselect (Lesen: Offset 0 → `$01`, 1 → `$A4`, 2 → `$00`),
  `$555←$80`, `$555←$AA`, `$2AA←$55`, dann `$555←$10` = Chip löschen bzw. `beliebig←$30` = Sektor
  `addr >> 16` (8 Bänke) löschen; `$F0` jederzeit = Lesen. Falsche Folge → zurück zu Lesen. Vorgänge sind sofort fertig.

- [ ] **Step 1: Failing tests** – `test_read_returns_memory`, `test_program_byte_clears_bits_only` (0xF0 dann
  0x0F programmieren → 0x00), `test_program_marks_bank_dirty_and_counts`, `test_autoselect_ids` (0x01/0xA4,
  nach `$F0` wieder Daten), `test_sector_erase_sets_ff_and_dirty_8_banks` (Sektor 2 → Bänke 16–23),
  `test_chip_erase_all_ff`, `test_wrong_sequence_ignored` (`$555←$AA`, `$2AA←$54`, `$1234←$00` → Speicher
  unverändert, `writeCount()==0`), `test_plain_write_without_sequence_ignored`.

- [ ] **Step 2: laufen lassen** – `pio test -e native -f test_logic_cart_flash` → FAIL.
- [ ] **Step 3: implementieren.**
- [ ] **Step 4: laufen lassen** → PASS.
- [ ] **Step 5: Commit** – `git commit -m "feat(cart): AM29F040 flash emulation"`

---

### Task 4: Modul-Schnittstelle, Normal/Ultimax, Ocean, Magic Desk, Fabrik

**Files:**
- Create: `src/cart/Cartridge.h`, `src/cart/SimpleCarts.h`, `src/cart/SimpleCarts.cpp`,
  `src/cart/CartFactory.h`, `src/cart/CartFactory.cpp`
- Test: `test/test_logic_cart_types/test_main.cpp`

**Interfaces:**
- Consumes: `CrtImage`, `CrtChip` (Task 2)
- Produces:
  ```cpp
  struct SavBank { uint8_t chip; uint8_t bank; const uint8_t *data; };  // data: 0x2000 Byte
  class Cartridge {
  public:
    virtual ~Cartridge() = default;
    virtual void reset() = 0;
    bool exromActive() const { return exrom; }
    bool gameActive() const { return game; }
    virtual uint8_t readRoml(uint16_t off) = 0;          // off 0..0x1FFF
    virtual uint8_t readRomh(uint16_t off) = 0;
    virtual void writeRoml(uint16_t off, uint8_t v) {}
    virtual void writeRomh(uint16_t off, uint8_t v) {}
    virtual uint8_t readIO1(uint8_t off) { return 0xFF; }
    virtual void writeIO1(uint8_t off, uint8_t v) {}
    virtual uint8_t readIO2(uint8_t off) { return 0xFF; }
    virtual void writeIO2(uint8_t off, uint8_t v) {}
    // Flash (nur EasyFlash)
    virtual uint32_t flashWriteCount() const { return 0; }
    virtual std::vector<SavBank> dirtyFlashBanks() const { return {}; }
    virtual void applyFlashBank(uint8_t chip, uint8_t bank, const uint8_t *data) {}
  protected:
    bool exrom = false, game = false;
  };
  std::unique_ptr<Cartridge> createCartridge(const CrtImage &img, std::string &err);
  ```
  Klassen: `NormalCart` (Typ 0; Leitungen fest aus Header; 8 KB → ROML; 16 KB-Chip bei $8000 → ROML + ROMH;
  Chip bei $A000 bzw. $E000 → ROMH; 4-KB-ROMH wird gespiegelt), `OceanCart` (Typ 5; Bänke nach Chip-Banknummer in
  einem Array, ROML **und** ROMH lesen dieselbe Bank; `$DE00` schreiben → Bank = `v & 0x3F`; Leitungen aus Header),
  `MagicDeskCart` (Typ 19; 8K-Modus; `$DE00` → Bank = `v & 0x7F`, Bit 7 = 1 → EXROM inaktiv (Modul aus)).
  Bank außerhalb der vorhandenen Daten liest `$FF`. Unbekannter Typ → `nullptr` und
  `err = "unsupported cartridge type <n>"`.

- [ ] **Step 1: Failing tests** (Bilder mit `makeCrt` aus Task 2, Hilfsfunktion in den Test kopieren):
  `test_normal_8k_lines_and_roml`, `test_normal_16k_romh_second_half`, `test_normal_ultimax_romh_at_e000`
  (`readRomh(0x1FFC)` liefert Reset-Vektor-Byte aus dem Chip), `test_ocean_bank_switch` (`writeIO1(0,3)` →
  `readRoml(0)` = erstes Byte von Bank 3), `test_ocean_romh_mirrors_bank`, `test_magicdesk_bank_and_disable`
  (`writeIO1(0,0x80)` → `exromActive()==false`), `test_reset_restores_bank0_and_lines`,
  `test_unknown_type_error` (Typ 1 → `nullptr`, `err` enthält `"1"`), `test_missing_bank_reads_ff`.

- [ ] **Step 2: laufen lassen** – `pio test -e native -f test_logic_cart_types` → FAIL.
- [ ] **Step 3: implementieren** (ROM-Daten in `std::vector<uint8_t>`; große Vektoren landen auf dem ESP32-S3 im
  PSRAM, weil Arduino `SPIRAM_USE_MALLOC` aktiv hat – in Task 7 mit `ESP.getFreePsram()` vor/nach dem Laden
  gegenprüfen).
- [ ] **Step 4: laufen lassen** → PASS.
- [ ] **Step 5: Commit** – `git commit -m "feat(cart): cartridge interface, normal/Ocean/Magic Desk types"`

---

### Task 5: EasyFlash

**Files:**
- Create: `src/cart/EasyFlashCart.h`, `src/cart/EasyFlashCart.cpp`
- Modify: `src/cart/CartFactory.cpp` (Typ 32)
- Test: `test/test_logic_cart_easyflash/test_main.cpp`

**Interfaces:**
- Consumes: `Cartridge`, `SavBank` (Task 4), `Flash040` (Task 3), `CrtImage` (Task 2)
- Produces: `class EasyFlashCart : public Cartridge` mit `explicit EasyFlashCart(const CrtImage &img)`; Chip 0 =
  ROML-Flash, Chip 1 = ROMH-Flash (je `Flash040`, Speicher 2 × 512 KB, mit `$FF` vorbelegt). CHIP-Paket bei $8000
  → Chip 0, bei $A000 oder $E000 → Chip 1, 16-KB-Paket bei $8000 → aufgeteilt.
  - `$DE00` schreiben: Bank = `v & 0x3F`; `$DE02`: Bit 0 G, Bit 1 X, Bit 2 M, Bit 7 LED.
    `exrom = X`; `game = M ? G : true` (Boot-Jumper). Nach `reset()`: `$DE02 = 0` → Ultimax, Bank 0, Flash-Zustand
    zurück auf Lesen. I/O1 lesen → `$FF`.
  - `$DF00–$DFFF`: 256 Byte RAM (lesen/schreiben).
  - ROML/ROMH lesen/schreiben → `Flash040::read/write(bank * 0x2000 + off)` des jeweiligen Chips.
  - `flashWriteCount()` = Summe beider Chips; `dirtyFlashBanks()` liefert alle schmutzigen Bänke beider Chips;
    `applyFlashBank()` kopiert 8 KB und markiert die Bank schmutzig (damit sie beim nächsten Speichern erhalten bleibt).

- [ ] **Step 1: Failing tests** – `test_boots_in_ultimax` (nach `reset()`: `gameActive()` true, `exromActive()`
  false; `readRomh(0x1FFC)` = Byte aus Bank 0 $E000-Chip), `test_de02_16k_mode` (`writeIO1(2, 0x07)` → beide
  aktiv), `test_de02_off` (`writeIO1(2, 0x04)` → beide inaktiv), `test_bank_register`, `test_io2_ram`,
  `test_eapi_program_via_romh` (Befehlsfolge über `writeRomh` mit Offsets `$555/$2AA` in Bank 0, dann Byte in Bank 7
  programmieren → `readRomh` nach Bankwechsel liefert es, `dirtyFlashBanks()` enthält `{1,7}`,
  `flashWriteCount()==1`), `test_autoselect_both_chips` (`$01/$A4`), `test_missing_banks_are_ff`,
  `test_apply_flash_bank_overlays_and_marks_dirty`, `test_factory_creates_easyflash` (Typ 32).

- [ ] **Step 2: laufen lassen** – `pio test -e native -f test_logic_cart_easyflash` → FAIL.
- [ ] **Step 3: implementieren.**
- [ ] **Step 4: laufen lassen** → PASS; `pio test -e native` gesamt PASS.
- [ ] **Step 5: Commit** – `git commit -m "feat(cart): EasyFlash with flash writes"`

---

### Task 6: `.sav`-Format und Speicher-Zeitgeber

**Files:**
- Create: `src/cart/SavFile.h`, `src/cart/SavFile.cpp`, `src/cart/SaveTimer.h`
- Test: `test/test_logic_cart_sav/test_main.cpp`

**Interfaces:**
- Consumes: `SavBank` (Task 4)
- Produces:
  ```cpp
  // Format: "T64SAV" | u8 version=1 | u16 hwType | u32 crtCrc | u16 count | count x (u8 chip, u8 bank, 0x2000 Byte); little endian
  std::vector<uint8_t> buildSav(uint16_t hwType, uint32_t crtCrc, const std::vector<SavBank> &banks);
  // true nur bei passender Kennung/Version/hwType/crtCrc und vollständiger Länge; out.data zeigt in data
  bool parseSav(const uint8_t *data, size_t len, uint16_t hwType, uint32_t crtCrc, std::vector<SavBank> &out);

  class SaveTimer {            // reine Logik, Zeit kommt von außen
  public:
    static constexpr uint32_t DELAY_MS = 2500;
    void reset(uint32_t count);                   // nach Laden des Moduls: count = flashWriteCount()
    bool due(uint32_t count, uint32_t nowMs);     // true, wenn seit DELAY_MS keine neue Änderung und noch nicht gespeichert
    bool pending(uint32_t count) const;           // ungespeicherte Änderungen vorhanden
    void saved(uint32_t count);                   // nach erfolgreichem Schreiben
  };
  ```

- [ ] **Step 1: Failing tests** – `test_roundtrip`, `test_rejects_other_crc`, `test_rejects_other_hwtype`,
  `test_rejects_truncated`, `test_rejects_bad_magic_and_version`, `test_empty_bank_list_ok`,
  `test_timer_not_due_before_delay` (Änderung bei 1000 ms, `due(…, 3000)` false, `due(…, 3600)` true),
  `test_timer_restarts_on_new_writes`, `test_timer_pending_until_saved` (`pending` true direkt nach der Änderung,
  false nach `saved`), `test_timer_not_due_without_changes`.

- [ ] **Step 2: laufen lassen** – `pio test -e native -f test_logic_cart_sav` → FAIL.
- [ ] **Step 3: implementieren.**
- [ ] **Step 4: laufen lassen** → PASS.
- [ ] **Step 5: Commit** – `git commit -m "feat(cart): .sav format and save timer"`

---

### Task 7: Speichertabelle und Modul in `C64Sys`

**Files:**
- Modify: `src/C64Sys.h:47-51,78` (`bank*`/`decodeRegister1` entfernen), `src/C64Sys.cpp:108-285` (`getMem`,
  `decodeRegister1`), `src/C64Sys.cpp:287-407` (`setMem`), `src/C64Sys.cpp:879-891` (`initMemAndRegs`)

**Interfaces:**
- Consumes: `computeMemMap`, `Area` (Task 1), `Cartridge` (Task 4)
- Produces (öffentlich in `C64Sys`; Aufruf nur bei angehaltener CPU, `cpuhalted == true`):
  ```cpp
  void attachCartridge(std::unique_ptr<Cartridge> c);  // ersetzt ein vorhandenes, ruft updateMemMap()
  void detachCartridge();
  Cartridge *getCartridge();                           // nullptr ohne Modul
  ```
  Privat: `Area readMap[16]; void updateMemMap(); bool cartExrom, cartGame;` (zuletzt gesehene Leitungen).

- [ ] **Step 1: Ausgangsmessung** – Vor dem Umbau: in `C64Sys::init` vorübergehend
  `perf.store(true, std::memory_order_release);` (nicht committen), `pio run -e tdeck`, App-Image in Slot 2 flashen
  (siehe `docs/TDECK.md`), Boulder Dash und Defender of the Crown je 60 s laufen lassen, Log-Zeilen `noc:`/`nbc:` vom
  seriellen Monitor notieren (`nbc` = Leerlauf in µs/s; höher = mehr Reserve).

- [ ] **Step 2: `getMem`/`setMem` umbauen**
  - `updateMemMap()`: `computeMemMap(register1 & 7, cart && cart->exromActive(), cart && cart->gameActive(), readMap)`;
    aufrufen beim Schreiben von `$01`, in `attach/detachCartridge` und nach jedem Modulzugriff, wenn sich
    `exromActive()`/`gameActive()` gegenüber `cartExrom/cartGame` geändert haben.
  - Lesen per `switch (readMap[addr >> 12])`: `RAM` → wie bisher (`addr == 1` → `register1`), `BASIC`/`KERNAL`/
    `CHAR` → ROM-Arrays, `IO` → bisheriger I/O-Code; `$DE00–$DEFF`/`$DF00–$DFFF` → mit Modul `readIO1/readIO2(addr & 0xFF)`,
    ohne Modul `ram[addr]` (wie heute), `ROML` → `cart->readRoml(addr & 0x1FFF)`, `ROMH` → `cart->readRomh(addr & 0x1FFF)`,
    `OPEN` → `0xFF`.
  - Schreiben: `IO` → bisheriger Code plus `writeIO1/writeIO2` mit Modul (ohne: `ram[addr]`); `ROML`/`ROMH` →
    `cart->writeRoml/Romh(...)` und zusätzlich `ram[addr] = val`, außer im Ultimax-Modus (GAME aktiv, EXROM inaktiv);
    `OPEN` → verwerfen; alles andere → RAM bzw. `$01` wie bisher.
  - `initMemAndRegs`: vor `setMem(1, 0x37)` `if (cart) cart->reset();`; Reset-Vektor über
    `getMem(0xfffc) | (getMem(0xfffd) << 8)` statt `kernal_rom` direkt.

- [ ] **Step 3: Build** – `pio run -e tdeck` → erfolgreich.

- [ ] **Step 4: Gegentest auf dem Gerät** – gleicher Ablauf wie Step 1 (perf vorübergehend an). Erwartet: Boulder
  Dash, Grog's Revenge, Defender of the Crown, Commando, Raid over Moscow, Pac-Man starten und spielen sich wie
  vorher; `nbc` nicht niedriger als in Step 1 (Abweichung im Rauschen < 2 % ist okay). perf-Zeile wieder entfernen.

- [ ] **Step 5: Commit** – `git commit -m "feat(core): table-based memory map with optional cartridge"`

---

### Task 8: Spieleliste mit `.crt` und Entscheidungslogik beim Starten

**Files:**
- Modify: `src/tdeck/logic/D64List.h`, `src/tdeck/logic/D64List.cpp`
- Create: `src/tdeck/logic/GameAttach.h`
- Test: `test/test_logic_d64list/test_main.cpp` (erweitern), `test/test_logic_gameattach/test_main.cpp`

**Interfaces:**
- Produces:
  ```cpp
  struct D64Entry { std::string file; std::string display; bool cart = false; };  // file ohne Endung
  std::string gameFileName(const D64Entry &e);   // file + ".crt" bzw. ".d64"
  // buildD64List: nimmt .d64 und .crt (Groß-/Kleinschreibung egal); Module: display endet auf " [crt]"
  // (Name vorher so gekürzt, dass alles in 38 Zeichen passt, Kürzung wieder mit '>');
  // Sortierung nach file (case-insensitive), bei gleichem Namen .d64 vor .crt

  struct AttachPlan { bool detachCart; bool reset; bool autostart; };
  // cartInserted: steckt gerade ein Modul; selectedCart: Auswahl ist .crt; fromStartup: erste Auswahl nach dem Einschalten
  AttachPlan planAttach(bool cartInserted, bool selectedCart, bool fromStartup);
  ```
  Regeln: `.crt` → `{detachCart: true, reset: true, autostart: false}`; `.d64` mit Modul →
  `{true, true, true}`; `.d64` ohne Modul → `{false, false, fromStartup}` (heutiges Verhalten: Diskwechsel im
  Spiel ohne Reset und ohne Autostart).

- [ ] **Step 1: Failing tests** – in `test_logic_d64list`: `test_crt_accepted_and_marked` (`"MM.crt"` →
  `cart==true`, `display=="MM [crt]"`, `gameFileName=="MM.crt"`), `test_uppercase_CRT_accepted`,
  `test_same_name_d64_and_crt_both_listed` (d64 zuerst), `test_long_crt_name_truncated_with_marker` (Länge genau 38,
  endet auf `"> [crt]"`), `test_filters_non_d64` bleibt grün (`.prg`, `.d81` weiter raus, `.sav` raus).
  In `test_logic_gameattach`: `test_crt_resets_without_autostart`, `test_d64_with_cart_detaches_resets_autostarts`,
  `test_disk_change_without_cart_no_reset` (`planAttach(false,false,false)` → alles false),
  `test_startup_d64_autostarts`.

- [ ] **Step 2: laufen lassen** – `pio test -e native -f test_logic_d64list -f test_logic_gameattach` → FAIL.
- [ ] **Step 3: implementieren** (`GameAttach.h` header-only).
- [ ] **Step 4: laufen lassen** → PASS; `pio test -e native` gesamt PASS.
- [ ] **Step 5: Commit** – `git commit -m "feat(t-deck): game list shows .crt modules"`

---

### Task 9: Module laden/speichern auf dem T-Deck, Menü, Doku

**Files:**
- Create: `src/tdeck/CartStore.h`, `src/tdeck/CartStore.cpp`
- Modify: `src/tdeck/TDeckMenu.h`, `src/tdeck/TDeckMenu.cpp` (`readGames`, `attachGame`, `chooseAndAttach`,
  Fehlerbildschirm `:196-215`, `drawMenu:254-256`, `itemText` „Change disk“, `loop`, PowerOff/BackToTBoot `:376-389`,
  Leerer-Ordner-Text `:129`), `scripts/t64_upload.py` (Docstring), `docs/TDECK.md` (Abschnitt „Games on the SD card“), `README.md:24,34,40`,
  `CHANGELOG.md` (Abschnitt `## Unreleased`)

**Interfaces:**
- Consumes: `parseCrt`, `crc32` (Task 2), `createCartridge` (Task 4/5), `buildSav`/`parseSav`/`SaveTimer` (Task 6),
  `attachCartridge`/`detachCartridge`/`getCartridge` (Task 7), `D64Entry`, `gameFileName`, `planAttach` (Task 8)
- Produces:
  ```cpp
  // CartStore: SD-Zugriffe immer unter PlatformManager::lock()/unlock() (SPI-Bus mit dem Display geteilt)
  struct LoadedCart { std::unique_ptr<Cartridge> cart; uint16_t hwType; uint32_t crtCrc; };
  bool loadCart(const std::string &file, LoadedCart &out, std::string &err);  // file ohne ".crt"
  bool saveCartFlash(const std::string &file, const Cartridge &c, uint16_t hwType, uint32_t crtCrc);
  ```
  `loadCart`: `/c64/<file>.crt` komplett lesen, parsen, Modul bauen; dann `<file>.sav` lesen, sonst `<file>.sav.tmp`
  (Rest eines abgebrochenen Speicherns); passt `parseSav` → `applyFlashBank` für jede Bank, sonst Log-Eintrag und
  ignorieren (nicht löschen). `saveCartFlash`: `buildSav(... c.dirtyFlashBanks())` → `<file>.sav.tmp` schreiben und
  schließen, alte `.sav` löschen, `.tmp` → `.sav` umbenennen. Die Bänke werden bei angehaltener CPU kopiert
  (`cpuhalted` setzen, 30 ms warten wie `TDeckMenu::halt`, vorherigen Zustand wiederherstellen).

- [ ] **Step 1: `CartStore` implementieren** (Signaturen oben).

- [ ] **Step 2: `TDeckMenu` einbauen**
  - `currentGame` wird zu `D64Entry currentEntry`; Joystick-Port weiter über `loadGamePort/saveGamePort(file)` (gilt für
    `.d64` und `.crt` gleichen Namens).
  - `attachGame(const D64Entry &e, bool defaultPort2, bool fromStartup)`: `planAttach(getCartridge()!=nullptr, e.cart,
    fromStartup)`; bei `.crt` erst `loadCart` (Fehler → Fehlerbildschirm `"Cannot load module:"`, Name, `err`), dann
    `floppy.detach()`, `attachCartridge`, `SaveTimer::reset`, Modul-Metadaten (`hwType`, `crtCrc`) merken; bei
    `detachCart` → `.sav` ggf. sofort schreiben, dann `detachCartridge()`; bei `reset` → `ExtCmd::RESET` in die
    Queue; bei `autostart` → `autostart = Autostart::WaitReady` (statt bisher nur in `loop`).
  - Fehlerbildschirm `.d64` bleibt `"Cannot load disk:"`; Text bei leerem Ordner: `"Put .d64/.crt files into the folder"`;
    Menüpunkt `"Change disk/module"`.
  - `loop()`: steckt ein Modul und `SaveTimer::due(cart->flashWriteCount(), millis())` → `saveCartFlash`, bei Erfolg
    `saved(...)`, bei Fehler Log und nach `DELAY_MS` erneut versuchen.
  - PowerOff und BackToTBoot: vor `floppy.detach()` bei `pending(...)` sofort `saveCartFlash`.

- [ ] **Step 3: Doku** – `t64_upload.py`-Docstring, `docs/TDECK.md` und die T-Deck-Zeilen der `README.md`: `.crt` (Normal, Ocean, Magic Desk, EasyFlash)
  wird unterstützt, Spielstände in `<name>.sav`, Modul zurücksetzen = `.sav` löschen
  (`t64_upload.py rm name.sav`); Satz „Only `.d64` is supported (no … `.crt` …)“ anpassen. `CHANGELOG.md`:
  `## Unreleased` mit „Cartridges (`.crt`): normal 8K/16K/Ultimax, Ocean, Magic Desk, EasyFlash with saving to
  `<name>.sav`.“

- [ ] **Step 4: Build und native Tests** – `pio run -e tdeck` erfolgreich, `pio test -e native` PASS.

- [ ] **Step 5: Gerätetest**
  - App-Image in Slot 2 flashen (Slot 1 = Meshtastic nie überschreiben).
  - `t64_upload.py put "Maniac_Mansion_&_Zak_McKracken_(Easyflash)_(de)_(ONS).crt"` (900 KB; Upload muss mit `OK` enden).
  - In der Liste erscheint `… [crt]`; Start → Auswahlmenü von Maniac Mansion/Zak. Maniac Mansion starten, spielen,
    speichern. Nach ~3 s zeigt `t64_upload.py ls` eine `.sav`. T-Deck aus- und einschalten, Modul starten, Spielstand
    laden → stimmt. Dasselbe kurz mit Zak McKracken.
  - Speichern und **sofort** über das Menü „Power off“ → nach dem Einschalten ist der Spielstand da.
  - Mindestens je ein Modul Normal 8K/16K, Ocean, Magic Desk (frei verfügbare Homebrew-Module) startet.
  - Eine absichtlich abgeschnittene `.crt` (`head -c 1000`) hochladen → Fehlerbildschirm, Liste bleibt bedienbar.
  - Mit gestecktem Modul eine `.d64` wählen → Neustart, Spiel lädt automatisch. Im `.d64`-Spiel ohne Modul
    „Change disk/module“ auf Seite 2 (Defender of the Crown S2) → kein Reset.
  - `t64_screenshot.py --scale 2` von Maniac Mansion für Wiki/README.

- [ ] **Step 6: Commit** – `git commit -m "feat(t-deck): start .crt modules, save EasyFlash flash to .sav"`
