# Agent Handoff Log

Kurzes Übergabe-Protokoll für die sequenzielle Zusammenarbeit auf `main` zwischen **Antigravity** und **OpenAI Codex**.

---

## 2026-12-31 – Antigravity (Initiales Repo-Setup & Recherche-Import)

**Was wurde gemacht:**
- Perplexity-Recherche-Archiv (`Alpina_B3_NBT_Xiaomi_Recherche_KI_Erweitert.zip`, 17 Dateien) nach `docs/research/perplexity_alpina_b3_nbt_xiaomi/` entpackt und ausgewertet.
- `AGENTS.md` eingerichtet (sequenzieller Workflow auf `main`, Programmiersprache **Blood**, Projektkontext Alpina B3 2013 / Original-NBT / Xiaomi 18 Pro Max China-ROM).
- `README.md`, `.gitignore` und dieses `docs/HANDOFF.md` angelegt.

**Offene Punkte / Nächste Schritte:**
- OpenAI Codex richtet das Repo ergänzend nach seinen Vorlieben ein (z. B. `AGENTS.md`-Ergänzungen, Blood-Toolchain/Struktur-Vorschläge oder Checklisten).
- Gemeinsame Abstimmung mit dem Nutzer über das genaue Ziel/Endergebnis und die Architektur in **Blood**.
- Klärung der offenen Fahrzeug-/Telefon-Fakten gemäß `docs/research/perplexity_alpina_b3_nbt_xiaomi/12_ENTSCHEIDUNGSBAUM_UND_NAECHSTE_PRUEFUNGEN.md` (tatsächliche Headunit `HU_NBT`/`NEXT`, exakter HyperOS-Build, vorhandener OBD/ENET-Adapter).

## 2026-12-31 – OpenAI Codex (Vorbereitung der Zielklärung)

- [Zielklärung](ZIELKLAERUNG.md) mit Prüffragen und Vorlage für den ersten Funktionstest ergänzt und in der README verlinkt. In AGENTS.md den Ablauf auf main präzisiert und die Ordnerstruktur als Vorschlag gekennzeichnet.
- Recherche unverändert. Kein Produktivcode, keine Festlegung auf eine Architektur oder Compiler-Version.
- Als Nächstes mit dem Nutzer das erste Telefon, das Protokoll, USB oder WLAN und das sichtbare Erfolgskriterium festlegen. Danach die offenen Geräte- und Blood-Nachweise gezielt prüfen.

## 2026-12-31 – Antigravity (Projektstruktur, Architektur & Masterplan)

**Was wurde gemacht:**
- Nutzer-Screenshot ausgewertet und unter `docs/evidence/xiaomi_carwith_settings.jpg` abgelegt (belegt `com.miui.carlink` / CarWith mit **„Über CarLife verbinden“** und **„EasyConnection“**).
- 2-Phasen-Architektur in [`docs/ARCHITECTURE.md`](ARCHITECTURE.md) festgelegt: **Phase A** Host-First in **Blood** (`packages/`), **Phase B** Portierung auf **C/C++ für BMW NBT / QNX 6.5 x86** (`targets/nbt_qnx65_x86/`). Inkl. technischer Klarstellung BT/BLE Discovery → Wi-Fi-Streaming vs. USB.
- Verbindlichen Masterplan **M0–M9** in [`docs/PLAN.md`](PLAN.md) erstellt (Prio 1: Xiaomi CarWith/CarLife & ICCOA CarLink, Prio 2: Android Auto, Prio 3: Apple CarPlay, plus `nbt_sim` und Read-Only ENET `deployer`).
- Blood-Toolchain-Leitfaden [`docs/BLOOD_TOOLCHAIN.md`](BLOOD_TOOLCHAIN.md) und Protokollspezifikationen unter `docs/protocols/` (`XIAOMI_CARWITH.md`, `ANDROID_AUTO.md`, `APPLE_CARPLAY.md`) angelegt.
- Modulares Verzeichnis-Skeleton mit README-Stubs unter `packages/`, `targets/nbt_qnx65_x86/`, `scripts/`, `tests/` sowie Beispielkonfiguration `config/alpina_b3_nbt.example.json` angelegt.
- `.gitignore` um `.blood/` und `*.blood.cache` ergänzt; `AGENTS.md`, `README.md` und `docs/ZIELKLAERUNG.md` aktualisiert.
- `docs/research/` blieb vollständig unverändert. Kein Produktivcode geschrieben.

**Nächster offener Punkt (Übergabe an OpenAI Codex):**
- **Meilenstein M0** aus [`docs/PLAN.md`](PLAN.md) starten: Blood (`anomalyco/blood`) installieren, `skills/blood/SKILL.md` lesen, `workspace.blood` + minimale `packages/*/package.blood` (mit minimalen `caps`) anlegen und `blood check`, `blood test`, `blood lint` grün laufen lassen. Danach mit **M1** (`core` + `idrive_hmi` inkl. `pkg/verify`) weitermachen.

## 2027-01-01 – OpenAI Codex (M0 abgeschlossen)

- Blood **0.0.29** (`#60aab0c7`, Store `#0a10e4f8`) installiert und in `workspace.blood` festgeschrieben. Offiziellen Blood-Skill vor dem ersten Quelltext gelesen. Linux x86-64 mit Clang 19.1.7.
- Acht Pakete unter `packages/*` mit `caps: []`, `test_caps: []` und je einem Minimaltest. `blood check`, `blood test` (8/8 nativ), `blood test --engine vm` (8/8) und `blood lint` erfolgreich. Cache-Ausschluss mit `git check-ignore` geprüft.
- In dieser Cloud-Instanz vor dem Testen `export PATH="/workspace/.blood/bin:/workspace/llvm/usr/lib/llvm-19/bin:$PATH"` ausführen. Beide Installationen liegen außerhalb des Checkouts.
- Als Nächstes M1 für `core` und `idrive_hmi` mit Service-Fakes und `verify`.

## 2027-01-01 – OpenAI Codex (M1 auf dem Host abgeschlossen)

- [`core`](../packages/core/README.md) enthält Domänentypen, sieben HAL-Services und die sechsphasige Session mit Fehlern, Timeout und Reset. [`idrive_hmi`](../packages/idrive_hmi/README.md) übersetzt Controller- und Lenkradtasten für Rotary und D-Pad. Die beiden M0-Minimaltests dieser Pakete sind durch fachliche Tests ersetzt.
- MENU, PDC, Rückwärtsgang und Warnungen verdrängen die Projektion in einem Schritt. Aktive Fahrzeugmeldungen überstehen einen Verbindungsreset. Nach der Freigabe ist ein neuer langer BACK-Druck vorgesehen.
- `verify` ist nur Testabhängigkeit. Die vollständige Suche ergab je Protokoll und Transport 83 erreichbare Zustände mit 484 zustandsändernden Übergängen. Alle sechs Phasen sind erreichbar, ohne Deadlock. Dazu kamen 2 × 256 generierte Ereignisfolgen und Tests mit HAL-Fakes.
- Blood 0.0.29, `blood check`, `blood test` (18/18) und `blood lint` erfolgreich. Auch mit leerem Cache nach `blood pkg fetch` und `--frozen` reproduziert. Der gemischte Lauf nutzt die VM für 16 Tests und Clang für zwei zustandsbehaftete Fakes. In dieser Instanz liegt der Paketcache unter `XDG_CACHE_HOME=/workspace/.cache`.
- Nächster Schritt ist [M2](PLAN.md) mit `nbt_sim`, priorisierter Eingabe und Replay. Der jeweilige Host-Adapter liefert Timeout-Ereignisse. Reale Sensorlatenz, Telefonverbindung und Fahrzeugverhalten sind weiterhin ungeprüft.

## 2027-01-01 – OpenAI Codex (M2 auf dem Linux-Host abgeschlossen)

- [`nbt_sim`](../packages/nbt_sim/README.md) startet mit `blood run nbt_sim.main`. `B` verbindet, `H` zeigt die Bedienung und `V` wechselt zur reinen 1280 × 480-Anzeige. Der skalierbare SDL2-/Cairo-Host mit Fontconfig nutzt die M1-Session, iDrive 4, synthetische Videomarker und einen stummen PCM-Sink. Nur `nbt_sim` benötigt die Desktop-Bindungen und `.Env`, `.Fs`, `.Stdio`, `.Clock`. In `core` sind drei lesende Zugriffe auf die Fahrzeugsignale hinzugekommen.
- Bei gleichzeitigem Handshake-Abschluss haben MENU, PDC, Rückwärtsgang und Warnung Vorrang. Aufzeichnung und [Beispiel-Replay](../packages/nbt_sim/examples/oem.json) nutzen JSON v1 mit Zeitstempeln und Prüfpunkten. `blood run nbt_sim.main -- --replay packages/nbt_sim/examples/oem.json --headless` bestätigt 19 Ereignisse, 464 Frames und 928 Pakete.
- Blood 0.0.29 und Clang 19.1.7 unter Linux x86-64. `blood check`, `blood test` (28/28, auch mit `--release --guard`), `blood lint` und `blood build` im Paket erfolgreich. Unter Xvfb Tastatur, Maus, Skalierung, Aufnahme und Wiedergabe geprüft. Auch der Fensterlauf mit AddressSanitizer war fehlerfrei.
- In dieser Cloud-Instanz zusätzlich zum PATH aus M0 und zum Paketcache aus M1 `export LIBRARY_PATH=/workspace/nbt-host/usr/lib/x86_64-linux-gnu` setzen. Auf einem eigenen Linux-Desktop gelten die [Installationshinweise](BLOOD_TOOLCHAIN.md).
- Als Nächstes folgt [M3a](PLAN.md) mit Baidu CarLife über USB/TCP. Reale Protokolle, Sensordaten und Telefon- oder Fahrzeugtests stehen noch aus.

## 2027-01-01 – Antigravity (M3a abgeschlossen – `transport` & `proto_carwith` Baidu CarLife)

**Was wurde gemacht:**
- Nach Erreichen des Codex-Nutzungslimits direkt auf `main` (`7891071`) übernommen; Blood **0.0.29** (`#60aab0c7`, Store `#0a10e4f8`) sowie `libsdl2-dev`, `libcairo2-dev` und `libfontconfig1-dev` in der Umgebung eingerichtet.
- **`packages/transport`** (`caps: [.Net]`, `test_caps: []`, `deps: [core]`):
  - `link.blood`: `TransportError` (inkl. `to_core()`), `Mode`, `Route`, `Chunk`, `ReadResult`, `service Link`.
  - `layer ForwardedTcp(ports)`: localhost TCP-Weiterleitung mit Port-/Spur-Validierung, nicht-blockierendem Round-Robin-Lesen, vollständigem Senden bei Short-Writes, Rollback bei Teilfehlern und leak-freiem Cleanup (`Shared<Mutex<TcpState>>` + `defer release_tcp`).
  - `layer MemoryLink` + `service MemoryControl`: deterministischer In-Memory-Mock für reine Protokolltests.
  - `frame.blood`: bounds-geprüfte Big-/Little-Endian-Helfer, `append_bounded` (`FrameTooLarge`), `drain_front` und `slice_checked`.
  - 5/5 Tests in `frame_tests.blood` und `link_tests.blood` (inkl. `std.sim.NetEnv` mit `short_io: true` und Socket-Leak-Prüfung).
- **`packages/proto_carwith`** (`caps: [.Net]`, `test_caps: [.Net]` als Capability-Obergrenze für `transport`; Protokoll-Logik selbst nutzt nur `transport.Link`):
  - `carlife_wire.blood`: 6 CarLife-Kanäle (Spuren 1–6, Standardports `7240–7245`), begrenztes Control-/Media-Framing (64 KiB / 2 MiB), Streaming-`ChannelDecoder` für Splits & coalesced Frames, `FeatureConfig` auf Basis von `std.SecureMap<str, str>` (SipHash-1-3).
  - `input_mapper.blood`: `HardKey`-Modus und auf `0..1279 × 0..479` geklemmter `VirtualCursor`-Modus für die touch-lose iDrive-4-Bedienung.
  - `carlife_session.blood`: `CarLifeReceiver` mit 1280×480-Handshake, H.264-Video- & LE-i16-PCM-Audio-Weiterleitung, Input-Rückkanal auf Spur 6, sofortigem `GoToBackground` + `VideoEncoderPause` bei `PDC`/`Reverse`/`Warning`/`MENU`, sicherer `Backgrounded`-Landung bei OEM-Override während des Handshakes und `GoToForeground` + `VideoEncoderStart` erst nach erneutem `BackLong`.
  - 5/5 Tests in `carlife_tests.blood` (inkl. 6-Spur-`ForwardedTcp`-Session unter `std.sim.NetEnv` mit 0 geleakten Sockets).
- Beide M0-`smoke_tests.blood` in `transport` und `proto_carwith` durch fachliche Tests ersetzt; Paket-READMEs aktualisiert.

**Testergebnisse (Blood 0.0.29, `--frozen`):**
- `blood --frozen check`: ok
- `BLOOD_NO_VERDICT_CACHE=1 blood --frozen test`: 36/36 bestanden (0 failed, 0 skipped, 0 refused)
- `blood --frozen lint`: 0 Befunde
- `blood --frozen build nbt_sim.main -o build/nbt_sim` + `./build/nbt_sim --replay packages/nbt_sim/examples/oem.json --headless`: `Replay OK (19 Ereignisse)`

**Offene Punkte / Nächste Schritte:**
- **M3b:** ICCOA CarLink Wireless (BLE/BT Discovery → Wi-Fi Direct / AP) in `packages/transport` & `packages/proto_carwith`.
- **Realer Feldtest am Laptop:** Verbindungstest zwischen dem echten **Xiaomi 18 Pro Max (China-ROM)** und den Baidu-CarLife-Kanälen (HyperOS-Build in `docs/ZIELKLAERUNG.md` nachtragen).
- `docs/research/` blieb unverändert. Keine realen Fahrzeug- oder Smartphone-Verbindungen getestet.

## 2027-01-01 – Antigravity (M3b abgeschlossen – ICCOA CarLink Wireless)

**Was wurde gemacht:**
- **`packages/transport`:**
  - `link.blood`: `Mode.WifiTcp` ergänzt, `MemoryLink.write` für `(.WifiTcp, .Tcp(lane))` erweitert und `layer WifiTcp(ports)` hinzugefügt (erzwingt `Mode.WifiTcp`, gleiche Validierung, nicht-blockierendes Round-Robin-Lesen und leak-freies Socket-Cleanup per `defer`).
  - `wireless.blood`: `WirelessError` (inkl. `to_core()`), `WifiBand`, `Ipv4Addr` (inkl. `is_valid_unicast()`), `BleAdvertisement`, `WifiHandover` (inkl. strenger `validate()`-Prüfung ohne echte Secrets im Repo), `service BleDiscovery`, `service WifiAp` sowie `layer MockWireless` + `service MockWirelessControl` für deterministische Tests.
  - `wireless_tests.blood`: 3 neue Tests für Handover-Validierung, `MockWireless`-Lebenszyklus/Fehler-Injektion und `WifiTcp` unter `std.sim.NetEnv` (0 geleakte Sockets).
- **`packages/proto_carwith`:**
  - `iccoa_wire.blood`: 12-Byte-BE-Framing (`magic=0x4943`, `version=1`), Streaming-`IccoaDecoder` (Splits, Coalescing, Bounds- & Header-Checks), `IccoaCapabilities` auf Basis von `std.SecureMap<str, str>` (SipHash-1-3), Auth-/Media-Zeitstempel-Helfer und `encode_iccoa_input` (teilt `CarLifeInput` aus M3a).
  - `iccoa_session.blood`: `IccoaReceiver` für BLE/BT-Discovery → validierten Wi-Fi-Handover → `WifiTcp`-Streaming (nutzt `VideoConfig`, `AudioConfig`, `decode_pcm_i16`, `InputMode`, `Cursor`, `map_key` aus M3a). Sofortiges `SessionPause` bei `PDC`/`Reverse`/`Warning`/`MENU` (auch während Handover/Handshake), `SessionResume` erst nach erneutem `BackLong`, sauberer Fallback nach `Idle` mit lesbarer Fehlermeldung ohne Passphrase-Leak bei Timeout, Abbruch, ungültigem Handover oder `WifiUnavailable`.
  - `iccoa_tests.blood`: 4 neue Tests (Wire-Codec/Capabilities, vollständige Wireless-Session über `MockWireless` + `WifiTcp` inkl. Video/Media/TTS/Heartbeat/Cursor-Touch und 0 geleakten Sockets, OEM-Override während Handshake & Streaming, Fallback-Pfade).
- Paket-READMEs (`transport`, `proto_carwith`) und Root-`README.md` aktualisiert.

**Testergebnisse (Blood 0.0.29, `--frozen`):**
- `blood --frozen check`: `ok: check`
- `BLOOD_NO_VERDICT_CACHE=1 blood --frozen test`: 43/43 bestanden (0 failed, 0 skipped, 0 refused)
- `blood --frozen lint`: 0 Befunde
- `blood --frozen build nbt_sim.main -o build/nbt_sim` + `./build/nbt_sim --replay packages/nbt_sim/examples/oem.json --headless`: `Replay OK (19 Ereignisse)`

**Offene Punkte / Nächste Schritte:**
- **Realer Feldtest am Laptop:** Verbindungstest zwischen dem echten **Xiaomi 18 Pro Max (China-ROM)** und `proto_carwith` (HyperOS-Build in `docs/ZIELKLAERUNG.md` nachtragen).
- **M4:** Android Auto Empfänger (`packages/proto_android_auto`, Priorität 2), danach M5 (CarPlay), M6 (Read-Only ENET Deployer) und Phase B (M7–M9, Portierung nach C/C++ für QNX 6.5 x86).
- `docs/research/` blieb unverändert. Keine realen Fahrzeug- oder Smartphone-Verbindungen getestet.

## 2027-01-01 – Antigravity (M6 abgeschlossen – Read-Only Pre-Flight & Deployer-Core; M4/M5 zurückgestellt)

**Priorisierungsentscheidung (Nutzervorgabe):**
- **M4 (Android Auto)** und **M5 (Apple CarPlay)** werden bewusst erst **nach** erfolgreicher Inbetriebnahme von **Xiaomi CarWith** umgesetzt.

**Was wurde gemacht (`packages/deployer`, `caps: []`, `test_caps: []`):**
- `preflight.blood`: `HeadunitType`, `MapFamily`, `WifiHardware`, `DeployError`, `TargetInfo`, `PreflightPolicy`, `PreflightReport` und `validate_preflight()` (strikte Beschränkung auf `HU_NBT` + `NEXT`, nicht-leere SW-Version, Mindest-Speicherplatz, WLAN-Status-Auswertung).
- `manifest.blood`: `sha256_bytes()` via `std.crypto.sha256`, `is_safe_target_path()` (keine relativen Pfade, NUL oder `..`), `ReleaseManifest.validate()` und `BackupArchive.verify_covers()`.
- `deploy.blood`: `DeployMode` (`ReadOnly` als Standard, `DryRun`, `Apply { user_approved }`), `service NbtTarget`, `run_preflight()`, `create_backup()`, `rollback()`, `execute_deploy()` (SHA-256-Readback-Prüfung und automatisches Rollback bei Schreibfehler oder Korruption) sowie `layer MockNbtTarget` / `service MockTargetControl` (One-Shot-Fehler-/Korruptions-Injektion).
- `deployer_tests.blood`: 6 neue Tests ersetzen den M0-`smoke_tests.blood` (Pre-Flight-Erfolg & Hard-Aborts, Manifest-Integrität, Backup-/Approval-Gates, Dry-Run/Apply/Rollback, automatisches Rollback bei Schreibfehler und Readback-Korruption).
- `packages/deployer/README.md` und Root-`README.md` aktualisiert.

**Testergebnisse (Blood 0.0.29, `--frozen`):**
- `blood --frozen check`: `ok: check`
- `BLOOD_NO_VERDICT_CACHE=1 blood --frozen test`: 48/48 bestanden (0 failed, 0 skipped, 0 refused)
- `blood --frozen lint`: 0 Befunde
- `blood --frozen build nbt_sim.main -o build/nbt_sim` + `./build/nbt_sim --replay packages/nbt_sim/examples/oem.json --headless`: `Replay OK (19 Ereignisse)`

**Offene Punkte / Nächste Schritte:**
- **Realer Laptop-Feldtest** mit dem **Xiaomi 18 Pro Max (China-ROM)** (HyperOS-Buildnummer in `docs/ZIELKLAERUNG.md` nachtragen).
- **Phase B (M7–M8):** Offene Fahrzeugnachweise klären (`HU_NBT`/`NEXT`-Foto, NBT-WLAN-Hardware, OBD2/ENET-Adaptermodell), QNX-6.5-x86-Cross-Toolchain aufsetzen und `core`, `idrive_hmi` sowie `proto_carwith` nach C/C++ unter `targets/nbt_qnx65_x86/` portieren (inkl. Parity-Tests).
- **Danach (später):** M4 (Android Auto) und M5 (Apple CarPlay) ergänzen.
- `docs/research/` blieb unverändert. Keine realen Fahrzeug- oder Smartphone-Verbindungen getestet.

## 2027-01-01 – Antigravity (M7-Nachweise aktualisiert – HyperOS-Build, OBDLink CX, Cockpitfoto)

**Dokumentierte Fakten in [`docs/ZIELKLAERUNG.md`](ZIELKLAERUNG.md) (Fotos wegen persönlicher Daten nicht ins Repo übernommen):**
- **Xiaomi-Build:** HyperOS **`4.0.36.0`**, vollständiger Build **`4.0.36.0.XEOCNXM.D02`** (China-ROM `CNXM`, Systemsprache Deutsch).
- **Adapter:** **`OBDLink CX`** (Bluetooth-BLE-OBD2). Geeignet für Diagnose/Codierung (z. B. `HU_NBT`-Prüfung per BimmerCode/BimmerLink), **nicht ENET-fähig** – für Read-Only-Pre-Flight, Backup & Deploy in M7/M9 wird ein BMW-**ENET-Kabel** (OBD2 → RJ45) benötigt.
- **Fahrzeug/Cockpit:** 8,8″-Widescreen im klassischen iDrive-4-(NBT)-Look sichtbar; Antenne vorhanden, internes NBT-WLAN noch unbestätigt („vllt“).
- **Blood-Toolchain:** Als belegt markiert (`Blood 0.0.29`, `#60aab0c7`).

**Noch offen vor M9 am Fahrzeug:**
- Foto von `Navigation → Optionen → Version der Navigationsdaten` (`NEXT`) bzw. Steuergeräte-Auslesung (`HU_NBT`).
- Klärung internes NBT-WLAN und Beschaffung eines ENET-Kabels (OBD2 → RJ45).
- Realer Laptop-Verbindungstest mit dem Xiaomi (`4.0.36.0.XEOCNXM.D02`).
- `docs/research/` blieb unverändert.

## 2027-01-01 – Antigravity (M8 abgeschlossen – C++11-Portierung für QNX 6.5 x86 & Parity-Tests)

**Was wurde gemacht:**
- **`targets/nbt_qnx65_x86/`** (striktes C++11 `-std=c++11 -Wall -Wextra -Werror -pedantic`, 32-bit-sicher, ohne externe Abhängigkeiten):
  - `core.hpp/.cpp`: 1-zu-1-Portierung von `packages/core` (Session-FSM inkl. `PDC`/`Reverse`/`Warning`/`MENU`-Vorrang und HAL-Schnittstellen).
  - `idrive_hmi.hpp/.cpp`: 1-zu-1-Portierung von `packages/idrive_hmi` (`Rotary`/`Dpad`, `translate`, `handle`, `poll`).
  - `carwith.hpp/.cpp`: Shared Input-Pipeline (`Cursor` `0..1279 × 0..479`, `map_key`, `decode_pcm_i16`), Baidu-CarLife-Framing (`ChannelDecoder`) und ICCOA-CarLink-Wireless (`WifiHandover::validate`, `IccoaDecoder`, `encode_iccoa_input`).
  - `qnx_hal.hpp` / `qnx_hal_stub.cpp`: QNX-6.5-HAL-Stubs mit `#ifdef __QNXNTO__`-Einstiegspunkten und POSIX-`clock_gettime(CLOCK_MONOTONIC)`.
  - `replay.hpp/.cpp` & `main.cpp`: `alpina_carwith_nbt` (`--version`, `--replay <oem.json>`).
  - `tests/parity_tests.cpp`: 5 Parity-Tests inkl. `CHECK()`-Makro (auch im Release-Build aktiv) und 19-Ereignis-Replay gegen `packages/nbt_sim/examples/oem.json`.
  - `CMakeLists.txt` und `cmake/toolchain-qnx65-x86.cmake` (`QNX_HOST`, `QNX_TARGET`, `qcc -Vgcc_ntox86`).
- **[`scripts/package_nbt_bundle.sh`](../scripts/package_nbt_bundle.sh):** Verpackt `alpina_carwith_nbt` + Beispielkonfiguration mit deterministischer `SHA256SUMS`.
- `targets/nbt_qnx65_x86/README.md` und Root-`README.md` aktualisiert.

**Testergebnisse:**
- CMake Release-Build (`GCC 13.3.0`, `-Werror -pedantic`): ✅ 0 Warnungen
- `ctest --output-on-failure`: `1/1` (`alpina_parity_tests`, 5/5 Prüfblöcke bestanden)
- `./build/nbt_qnx65_x86/alpina_carwith_nbt --replay packages/nbt_sim/examples/oem.json`: `C++ Parity Replay OK (19 events)`
- `package_nbt_bundle.sh` + `sha256sum -c SHA256SUMS`: ✅ OK
- Blood 0.0.29 (`--frozen`): `check` ok, `test` 48/48 bestanden, `lint` 0 Befunde

**Offene Punkte / Nächste Schritte:**
- Perplexity-Detailrecherche zu HyperOS-4-CarLife/ICCOA-Wire-Details, realen `HU_NBT`/QNX-6.5-HAL-APIs und BimmerCode/BimmerLink-WLAN-Prüfpunkten für `OBDLink CX`.
- Offene Fahrzeugnachweise (`NEXT`/`HU_NBT`, internes WLAN) + realer USB-Laptop-Test mit dem Xiaomi (`4.0.36.0.XEOCNXM.D02`).
- QNX-6.5-SDP-Cross-Compile & `#ifdef __QNXNTO__`-HAL-Anbindung.
- `docs/research/` blieb unverändert. Keine realen Fahrzeug- oder Smartphone-Verbindungen getestet.

## 2027-01-01 – Antigravity (Primärquellen-Abgleich Teil 1 – Ports, `HU_NBT`-HAL & ADB-Helper)

**Eingearbeitete belegte Details aus der Perplexity-Recherche (Teil 1 bis Abschnitt 2.4):**
- **CarLife-TCP-Ports (`wangxso/mcarplay`):** `default_ports()` in `packages/proto_carwith/carlife_wire.blood`, `carlife_tests.blood` und `CARLIFE_PORT_*`-Konstanten in `targets/nbt_qnx65_x86/include/alpina/carwith.hpp` auf `7240, 8240, 9240, 9241, 9242, 9340` umgestellt (`9440` als unverifiziert dokumentiert).
- **`HU_NBT`-HAL (`valinet/nbt-aacp`):** `qnx_hal.hpp`, `qnx_hal_stub.cpp` und `parity_tests.cpp` auf die realen BMW-/NVIDIA- und A2I-Konstanten ausgerichtet (`libnmsdk.so`, `libKD.so`, `libwal_nvidia.so`, `INvVideo::VideoDecode`, Fenster `1024`/`1052`, Z-Order `64`/`256`/`300`, `input_multich_0` gegated auf Quelle `0xF3`, `0xF6`, TTS `0xB8`).
- **USB-/ADB-Testskript:** [`scripts/carwith_adb_forward.sh`](../scripts/carwith_adb_forward.sh) ergänzt (Transport-Vortest mit `adb forward` und `--remove`, inkl. ehrlichem Hinweis).
- **Doku:** `docs/protocols/XIAOMI_CARWITH.md`, `packages/proto_carwith/README.md` und `targets/nbt_qnx65_x86/README.md` aktualisiert (`ft-app`-RFCOMM-IDs, `MiAuto` fehlendes `icar-sdk.dex`/ARM64-Grenze, AOA-VID/PIDs `0x18D1`/`0x2D00–0x2D05`).

**Noch offen:**
- Offene Fahrzeugnachweise (`NEXT`/`HU_NBT`, Read-Only-Checkliste mit `OBDLink CX` in [`docs/ZIELKLAERUNG.md`](ZIELKLAERUNG.md)).
- `docs/research/` blieb unverändert.

## 2027-01-01 – Antigravity (Primärquellen-Abgleich Teil 2 – Kamera-Interlock & `OBDLink CX`-Checkliste)

**Aus dem vollständigen Perplexity-PDF (Abschnitte 2.4–3.5) eingearbeitet (PDF nicht ins Repo kopiert):**
- **`targets/nbt_qnx65_x86/`:**
  - `qnx_hal.hpp` / `qnx_hal_stub.cpp`: `wal::WalListener`-Kamera-Stream-Interlock (`set_oem_video_active`, `can_show_projection`) gegen beobachtete Headunit-Resets bei unsicheren Übergängen sowie Konstanten für `700 ms` BackLong, `sensors.PDCStatus` (`1`/`2`), `NBT_GEAR_REVERSE = 2` und `/fs/ram3/nbt-aa-*`-Signale.
  - `parity_tests.cpp`: Prüfungen für das Kamera-Stream-Interlock (Projektion bleibt hinter Popup & verwirft Frames, solange OEM-Kamera-Video aktiv ist).
- **[`docs/ZIELKLAERUNG.md`](ZIELKLAERUNG.md):**
  - 5-Schritte-Read-Only-Prüfablauf mit **`iDrive` + `OBDLink CX`** (ohne Codierung, ohne Neukauf).
  - Klarstellung zu `HU_NBT`-WLAN-Parametern vs. `HU_NBT2`/Evo, Marvell `SD8688-B1` / `uap0` / `uaputl`-Abfragen sowie Antennengrenzen (`valinet`).
  - Fazit: **Kein vorschneller ENET-/Hardwarekauf nötig** (ENET allein öffnet keinen gesperrten SSH-Dienst).
- `targets/nbt_qnx65_x86/README.md` aktualisiert. `docs/research/` blieb unverändert.

## 2027-01-01 – Antigravity (Echtes CarLife-4.0-Wire-Format, ICCOA-WFD-Notizen & QNX-6.5-C++98)

**Was wurde aus den per `gh api` direkt gelesenen Primärdateien übernommen (`wangxso/mcarplay`, `113324561/iccoa-carplay-sink`, `valinet/nbt-aacp`):**
- **Blood (`packages/proto_carwith`) & C++ (`targets/nbt_qnx65_x86`):**
  - **12-Byte-Media-Header korrigiert** (`>III`: `[0..4]=len`, `[4..8]=timestamp_ms`, `[8..12]=msg_type`; vorher waren `ts` und `msg_type` vertauscht!).
  - Limits korrigiert: `MAX_CTRL_PAYLOAD = 65535`, `MAX_MEDIA_PAYLOAD = 2000000`.
  - **Exakte CarLife-4.0-Hex-IDs** (`0x18001`..`0x68008`, `MediaNormalData = 0x30006`, `TtsNormalData = 0x40003`, `MicRecordData = 0x50003`, `VideoHeartbeat = 0x20002`, `TouchUp = 0x68003`).
  - **Native CarLife-4.0-HardKey-Codes:** `6` (Knob CW), `7` (Knob CCW), `14` (Back), `15/16` (Seek), `20` (OK), `21–24` (D-Pad), `31` (Media), `33` (Voice).
  - `DISABLE_RESOLUTION_OPTION=1` in `CarLifeReceiver.start()` (`CarWithVideoNegotiation.kt`) ergänzt.
- **QNX SDP 6.5.0 Kompatibilität:** `targets/nbt_qnx65_x86/` komplett auf striktes **C++98** (`-std=c++98 -Wall -Wextra -Werror -pedantic`, ohne `nullptr`/`enum class`/`<cstdint>`) umgestellt, passend für **GCC 4.4.2 (`-V4.4.2,gcc_ntox86_cpp -lang-c++`)**. Toolchain-Datei entsprechend angepasst.
- **ICCOA CarLink:** Erkenntnis aus `113324561/iccoa-carplay-sink/docs/iccoa-protocol-notes.md` in `docs/protocols/XIAOMI_CARWITH.md` festgehalten (basiert auf **Miracast / Wi-Fi Display P2P** + RTSP M1–M7 + RTP/AVP + UIBC).
- Keine weiteren Perplexity-Recherchen nötig, bis die echten Auto-/Laptop-Tests vorliegen. `docs/research/` blieb unverändert.

## 2027-01-01 – Antigravity (Aktivierung: 3× `MEDIA` & Favoritentasten `1–8`, Dual-Transport-Konfig)

**Nutzerwunsch:** USB-Port im Auto unsicher → beide Transportoptionen aktiv lassen; Projektion per **3× `MEDIA`** oder per **BMW-Favoritentaste `6`** (live umprogrammierbar per langem Drücken, lässt **Sportanzeigen auf Taste `8`** unberührt).

**Was wurde umgesetzt:**
- **Blood (`packages/core`, `packages/idrive_hmi`):**
  - `domain.blood`: `FavoriteShort(u8)` und `FavoriteLong(u8)` ergänzt.
  - `controller.blood`: `Action.Ignore` ergänzt; Favoritentasten werden nie als Telefon-Taste weitergeleitet.
  - `launcher.blood`: Konfigurierbarer `Launcher` (`media_triple_press = true`, `750 ms`, `favorite_button = .Some(6)`, `allow_live_rebind_on_long_press = true`, `favorite_long_also_launches = true`, `back_long_enabled = true`). `PDC`/`Reverse`/`Warning`/`MENU` setzen den Klickzähler sofort zurück und übersteuern alles.
  - `launcher_tests.blood`: 3 neue Tests (3× `MEDIA` Timing/Resume, Live-Belegung Taste `6` vs. Taste `8`, `PDC`/`MENU`-Priorität).
- **C++98 (`targets/nbt_qnx65_x86`):**
  - `core.hpp`, `idrive_hmi.hpp`, `idrive_hmi.cpp`: 1-zu-1-Portierung von `FavoriteShort`/`FavoriteLong` und `Launcher`.
  - `tests/parity_tests.cpp`: 6. Parity-Test `test_launcher_media_triple_and_favorite_buttons()`.
- **Konfiguration & Doku:**
  - `config/alpina_b3_nbt.example.json`: `"activation"`-Block + `"transport.mode": "dual_auto"` (USB + Wireless aktiv) + `android_auto`/`apple_carplay` auf `enabled: false`.
  - `packages/idrive_hmi/README.md` und `docs/ZIELKLAERUNG.md` aktualisiert.
- `docs/research/` blieb unverändert. Reale Fahrzeug-Tasten-Dekodierung (MOST/`nbt_knob`) bleibt Aufgabe der QNX-6.5-HAL-Anbindung.

## 2027-01-01 – Antigravity (CarLife-4.0-Protobuf-Codec, Runtime-Config & POSIX-TCP-Probe)

**Was wurde umgesetzt:**
- **Blood (`packages/proto_carwith`):**
  - `carlife_pb.blood`: Abhängigkeitsfreier LEB128-Varint-/Field-Codec für Baidu CarLife 4.0 (`ProtocolVersion`, `VideoFormat`, `TouchPoint`, `CarHardKey`, `DeviceInfo` mit Feldern `4`/`14`/`20`, `PbFeatureMap` via `std.SecureMap<str, u32>`). Modulkopfkommentar von `///` auf `//` korrigiert.
  - `carlife_pb_tests.blood`: Golden-Vector `[0x08, 0x04, 0x10, 0x01]` (`4.1`), Round-Trips, `DISABLE_RESOLUTION_OPTION=1` sowie Ablehnung fehlerhafter Varints/Auflösungen.
- **C++98 (`targets/nbt_qnx65_x86`, `-std=c++98 -Wall -Wextra -Werror -pedantic`):**
  - `carlife_pb.hpp/.cpp`: Strikte C++98-Portierung von `carlife_pb.blood`.
  - `config.hpp/.cpp`: Flat-JSON-`RuntimeConfig`-Loader (`--config <json>`) mit harten Sicherheitsinvarianten (`pdc_reverse_camera_always_overrides == true`, `menu_key_returns_to_oem_idrive == true`, `favorite_button` in `1..8` oder `null`, gültige Display-Maße).
  - `carlife_client.hpp/.cpp`: Live-POSIX-TCP-CarLife-4.0-Probe (`--probe-carlife [host] [--cmd-port P] [--video-port P] [--timeout-ms MS]`) inkl. `select()`-Timeout, `QNXNTO`-Link gegen `socket` und korrigiertem `peer_closed`-Drain, damit bereite Video-Frames beim gleichzeitigen EOF auf dem Kommandokanal nicht verworfen werden.
  - `CMakeLists.txt`, `src/main.cpp` und `tests/parity_tests.cpp` erweitert (Tests #7–#9 inkl. POSIX-`fork()`/`waitpid()`-Loopback-Server).
- **Doku:** `packages/proto_carwith/README.md`, `targets/nbt_qnx65_x86/README.md` und `README.md` aktualisiert. `docs/research/` blieb unverändert.

**Testergebnisse:**
- Blood 0.0.29 (`--frozen`): `check` ok, `test` **53/53** bestanden (`BLOOD_NO_VERDICT_CACHE=1`), `lint` **0 Befunde**, `nbt_sim`-Replay `Replay OK (19 Ereignisse)`.
- C++98 Release-Build (`GCC 13.3.0`, `-Werror -pedantic`): **0 Warnungen**, `ctest` **1/1** (`alpina_parity_tests`, **9/9** Prüfblöcke inkl. Loopback-TCP-Test), `--config` `Config OK`, `--replay` `C++ Parity Replay OK (19 events)`.
- `scripts/package_nbt_bundle.sh` + `sha256sum -c SHA256SUMS`: ✅ OK.

**Nächster Schritt (nur mit echter Hardware prüfbar):**
- 5-Schritte-Read-Only-Check am Fahrzeug (`iDrive` + `OBDLink CX` gemäß [`docs/ZIELKLAERUNG.md`](ZIELKLAERUNG.md)).
- Realer USB-/ADB-Laptop-Test mit dem **Xiaomi 18 Pro Max (`4.0.36.0.XEOCNXM.D02`)** via `scripts/carwith_adb_forward.sh` und `alpina_carwith_nbt --probe-carlife` (ohne Umgehung von CarWith-Authentifizierung/Verschlüsselung).

---

## 2027-01-01 – OpenAI Codex · Review von CarWith, OEM-Vorrang und Rücksicherung

**Ausgangspunkt.** `origin/main` wechselte im Verlauf von `6e747bc` auf `5dbb0ea`. Beide Commits hatten denselben Git-Dateibaum. Die Review setzt auf `5dbb0ea` auf. Frühere Meilensteineinträge beschreiben den jeweiligen damaligen Stand. Die [Prüfanleitung](../tests/README.md) und die [Grenzen des CarLife-Profils](protocols/XIAOMI_CARWITH.md) sind aktualisiert.

- **Hoch.** ASan reproduzierte schon mit der Beispielkonfiguration einen Zugriff über einen ungültig gewordenen `strtoul`-Endzeiger in `config.cpp`. Ein begrenzter JSON-Parser prüft jetzt Typen, UTF-8, Escapes, Zahlen und doppelte Namen. Unsichere Konfigurationen werden vollständig verworfen.
- **Hoch.** Verspätete Startsignale konnten eine abgebrochene Vordergrundanforderung erneuern. Session und Launcher priorisieren MENU, PDC, Rückfahrt und Warnung auch während des Handshakes und bei Eingabestau. Der HAL-Stub sperrt Bild und Ton bei unbekanntem Kamerastatus und verlangt für Audio zusätzlich Quelle `0xF3`.
- **Hoch.** Backup- und Rollback-Pfade waren zu weit gefasst. Der lesende Dienst ist getrennt. Schreibzugriffe und manuelle Rücksicherung erfordern ausdrückliche Freigabe, exakte Pfadabdeckung, passende Softwareversion und geprüfte Dateistände. Der Mock vergleicht und schreibt atomar. Bei einem Fehler werden bestätigte Änderungen rückwärts geprüft und rückgängig gemacht. Fremde Änderungen bleiben erhalten.
- **Mittel.** Die CarLife-Session nutzte den Protobuf-Codec nur unvollständig. Beide Sprachen prüfen Header, Kanal, Längen, Status, Geräteangaben, Features und Encoderantwort. Heartbeat ab bestätigter Version. Die Probe verlangt zusätzlich ein plausibles IDR-NAL. Schutzanforderungen führen zum Abbruch. TCP behandelt kurze Übertragung, EINTR, SIGPIPE, EOF, Zeitbudget und Ressourcenfreigabe.
- **Mittel.** Das C++-Replay berechnet nun die Prüfpunkte selbst. Beide Launcher prüfen die Grenze von 750 ms pro MEDIA-Abstand, Zeitrücklauf und Favoriten. Standard `6`, live `1–7`, Sportanzeigen auf `8` bleiben ohne ausdrückliche Konfiguration frei. ADB schützt fremde Weiterleitungen. Das lokale Bundle wird vor der Veröffentlichung geprüft.

| Verifikation auf Linux | Ergebnis |
| --- | --- |
| Blood `0.0.29` (`#60aab0c7`), `--frozen check`, Test ohne Verdict-Cache und Lint | 82/82 bestanden, 0 Lint-Befunde |
| `nbt_sim` gebaut und `oem.json --headless`, C++98-Replay | Beide 19 Ereignisse, 464 Frames und 928 Pakete |
| GCC Release mit `-std=c++98 -Wall -Wextra -Werror -pedantic`, CTest, `--config` | 3/3 Gruppen, darunter 34 TCP- und 12 CLI-Fälle. `dual_auto` und OEM-Sperren aktiv |
| Vergleich Blood und C++98 | 1 631 gemeinsame Wire-/Protobuf-Fälle und 77 Replay-Fälle bestanden |
| Clang 19 ASan + UBSan mit Leak-Prüfung, separat MSan mit instrumentierter libc++ und libc++abi, portabler SIGPIPE-Pfad | Je 3/3 Gruppen sowie Config und Replay bestanden |
| Linux i386 unter QEMU | 1/1 Paritätsgruppe, Config und Replay bestanden |
| ShellCheck, ADB-Mock, Bundle, `sha256sum -c SHA256SUMS` | Bestanden, beide Dateien stimmen überein |
| Git | `docs/research/` unverändert. Keine Build- oder Cache-Dateien im Commit. |

**Nächste Nachweise.** Am stehenden Fahrzeug über iDrive `NEXT` und mit OBDLink CX lesend `HU_NBT` prüfen. Keine Codierung oder Installation. Am Laptop den [autorisierten USB-Test](../scripts/README.md) mit dem Xiaomi 18 Pro Max durchführen. `nbt_sim` ist offline. Die Zwei-Port-Probe prüft Steuerung und Videokopf. Echte Bild- und Tonausgabe, Mikrofon, Wireless-Handover und BMW-WAL/MOST/A2I sind offen. Kein QNX-SDP verfügbar, die Toolchain verweigert einen Build ohne SDK wie vorgesehen. M4 und M5 bleiben zurückgestellt.
