# Masterplan – Alpina B3 (2013) NBT Integration

> **Zweck:** Verbindlicher, in Meilensteine gegliederter Umsetzungsplan für **OpenAI Codex (GPT)** als *Implementation Workhorse*.
> **Reihenfolge:** Erst **Phase A** (Host-First-Prototyp & Verifikation in **Blood**), danach **Phase B** (Portierung auf **BMW NBT / QNX 6.5 x86**).

---

## Arbeitsregeln für jede Codex-Session

1. **Ein Meilenstein pro Session:** Immer genau **einen** Meilenstein (oder klar abgegrenzten Teil-Meilenstein wie `M3a`) umsetzen – nicht mehrere ungetestete Baustellen gleichzeitig öffnen.
2. **Vor dem Start:** `git status -sb`, `git pull --rebase origin main` ausführen und [`docs/HANDOFF.md`](HANDOFF.md) lesen.
3. **Blood-Regeln beachten:** Vor dem ersten Blood-Code [`docs/BLOOD_TOOLCHAIN.md`](BLOOD_TOOLCHAIN.md) und die offizielle `skills/blood/SKILL.md` aus `anomalyco/blood` lesen.
4. **Tests & Qualitätsgate:** Vor jedem Commit alle relevanten Checks ausführen (ab M0: `blood check`, `blood test`, `blood lint`; außerdem `git diff --cached --check`).
5. **Keine Änderungen an `docs/research/`.** Keine Secrets, VINs oder `.blood/`-Caches committen.
6. **Abschluss:** Fortschritt und nächsten offenen Schritt in [`docs/HANDOFF.md`](HANDOFF.md) eintragen, sauber auf `main` committen (Conventional Commits) und nach `origin main` pushen. **Kein `git push --force`.**

---

## Stand der Umsetzung

Die folgenden Abschnitte beschreiben die Ziele. M3 hat bisher synthetische Host-Tests und eine [separate TCP-Probe](../scripts/README.md) für den Laptop. Die Ende-zu-Ende-Verbindung mit dem Xiaomi und `nbt_sim` bleibt ein Abnahmekriterium. **M4 und M5 sind bis dahin zurückgestellt.** M6 prüft einen simulierten Zielrechner. Der C++98-Host-Build bereitet M8 vor. Die Hardware- und SDK-Nachweise für M7 sowie die Freigabe für M9 stehen aus. [Testergebnisse und Übergabe](HANDOFF.md).

## Phase A – Blood-Prototyp & Protokoll-Core (Host-First)

### M0 – Blood Workspace & CI/Test-Basis
**Ziel:** Reproduzierbare Blood-Entwicklungsumgebung und leeres, kompilierbares Multi-Package-Workspace.
- **Arbeitspakete:**
  - Blood-Compiler aus `https://github.com/anomalyco/blood` installieren (siehe [`docs/BLOOD_TOOLCHAIN.md`](BLOOD_TOOLCHAIN.md)) und `skills/blood/SKILL.md` lesen.
  - Installierte Blood-Version in `docs/BLOOD_TOOLCHAIN.md` (oder `docs/HANDOFF.md`) festhalten.
  - `workspace.blood` im Repo-Root sowie minimale `package.blood`-Manifeste (mit explizit minimalen `caps`) in allen Paketen unter `packages/` anlegen:
    - `core`, `idrive_hmi`, `transport`, `nbt_sim`, `proto_carwith`, `proto_android_auto`, `proto_carplay`, `deployer`
  - Je einen Minimal-Test pro Paket anlegen, um das Test-Harness zu verifizieren.
- **Akzeptanzkriterien:**
  - `blood check`, `blood test` und `blood lint` laufen auf dem gesamten Workspace fehlerfrei durch.
  - `.blood/` ist durch `.gitignore` ausgeschlossen und nicht im Git-Status sichtbar.
  - Keine Produktivlogik vorgegriffen – nur lauffähiges Skeleton.

### M1 – Core-Domain, HAL-Traits & Zustandsmaschine (`packages/core`, `packages/idrive_hmi`)
**Ziel:** Plattformunabhängiger Kern mit formal geprüfter Session-Zustandsmaschine und iDrive-4-Bedienlogik.
- **Arbeitspakete (`packages/core`):**
  - Domänentypen: `VideoFrame`, `AudioPcm`, `InputEvent`, `ProtocolId` (`XiaomiCarWith`, `AndroidAuto`, `AppleCarPlay`), `TransportKind` (`Usb`, `BluetoothWifi`), `ConnectionError`.
  - Typed-Effects / HAL-Service-Interfaces: `Display`, `AudioOut`, `MicIn`, `InputSource`, `Transport`, `Clock`, `Log`.
  - Zentrale Session-FSM:
    `Idle -> Discovering -> Handshaking -> Streaming -> Backgrounded -> Disconnected`
    (inkl. sauberer Fehler-/Timeout-Übergänge und deterministischem Reset nach `Idle`).
- **Arbeitspakete (`packages/idrive_hmi`):**
  - Event-Mapping für BMW iDrive 4: Drehen (links/rechts), Drücken, 4-Wege-Kippen, `BACK` kurz/lang (lang = in Projektion wechseln), `MENU` (sofortige Rückkehr zu BMW iDrive), optionale Tasten (`MEDIA`, `TEL`, `NAV`, Lenkradtasten).
  - **Unveränderbare Sicherheitsregel:** `PDC` / Rückwärtsgang erzwingt sofortigen Wechsel nach `Backgrounded` / OEM-Vorrang, unabhängig vom aktiven Protokoll.
  - Adapter für Touch-lose Bedienung (Fokus-Navigation / Cursor- oder D-Pad-Übersetzung für Protokolle, die eigentlich Touch erwarten).
- **Akzeptanzkriterien:**
  - Unit-Tests mit Service-Fakes (ohne echte Hardware).
  - Property-Tests & Model-Checking über Blood `pkg/verify` beweisen:
    - Kein Deadlock/unerreichbarer Zustand in der Session-FSM.
    - `PDC`/Rückwärtsgang und `MENU` übersteuern `Streaming` immer in <= 1 Übergangsschritt.
  - `blood check`, `blood test`, `blood lint` grün.

### M2 – Host-Simulator (`packages/nbt_sim`)
**Ziel:** Lauffähige 1280×480-NBT-Simulation auf dem Desktop/Laptop für Entwicklung und spätere reale Handytests.
- **Arbeitspakete:**
  - Fenster/Renderer im Original-NBT-Widescreen-Format (**1280×480**, skalierbar).
  - Virtueller iDrive-Controller über Tastatur/Maus (z. B. Pfeiltasten/Scrollrad = Drehen/Kippen, Enter = Drücken, Backspace/B = `BACK` lang, M = `MENU`, R = `PDC`/Rückwärtsgang simulieren).
  - Live-Status-Overlay (aktiver FSM-Zustand, aktives Protokoll, Transportart, FPS/Paket-Zähler).
  - Audio-Sink (optional Dummy/Desktop-Audio) und deterministisches Replay-Log-Format zum Aufzeichnen und Nachspielen von Protokoll-Sitzungen.
- **Akzeptanzkriterien:**
  - Simulator startet reproduzierbar auf Linux/Desktop.
  - Durchschalten aller FSM-Zustände und des PDC-/MENU-Overrides sichtbar und im Log nachvollziehbar.
  - Replay-Test läuft automatisiert im `blood test`-Durchlauf.

### M3 – Xiaomi CarWith Protokoll-Core (`packages/proto_carwith`, `packages/transport`) – PRIORITÄT 1
**Ziel:** Verbindung zwischen dem **Xiaomi 18 Pro Max (China-ROM)** und `nbt_sim` am Laptop. Grundlage: [`docs/protocols/XIAOMI_CARWITH.md`](protocols/XIAOMI_CARWITH.md) und Screenshot [`docs/evidence/xiaomi_carwith_settings.jpg`](evidence/xiaomi_carwith_settings.jpg).

#### M3a – Baidu CarLife (USB / TCP)
- **Beleg:** Der Screenshot von `com.miui.carlink` zeigt ausdrücklich den Menüpunkt **„Über CarLife verbinden“**.
- **Arbeitspakete:**
  - Transport-Abstraktion für USB/TCP-Framing in `packages/transport`.
  - Baidu-CarLife-Kanal-Parser (Control, Video H.264, Media-Audio, TTS/Nav-Audio, Mic, Touch/Input-Rückkanal).
  - Handshake-Sequenz & Feature-Negotiation (1280×480 Zielauflösung).
  - Übersetzung von iDrive-4-Events (`idrive_hmi`) in CarLife-Touch-/Key-Events.
  - Unit- & Replay-Tests mit synthetischen Paketmitschnitten.

#### M3b – ICCOA CarLink (Wireless: BLE/BT Discovery → Wi-Fi)
- **Arbeitspakete:**
  - BLE/BT-Discovery- & Advertisement-Modell für CarWith / ICCOA CarLink (Handover-Daten: SSID/Passphrase/IP/Port – keine Klartext-Secrets im Repo!).
  - Automatischer Wechsel in den Wi-Fi-Streaming-Kanal (TCP/UDP) über `packages/transport`.
  - Einbindung des gemeinsamen Video-/Audio-/Input-Pipelines aus M3a.
  - Fallback-Logik: Bei fehlendem WLAN-Handover sauberer Rückfall/Fehlermeldung statt Hänger.

- **Akzeptanzkriterien (M3 gesamt):**
  - Synthetische Tests und Replay-Sessions laufen in `blood test` grün.
  - **Realer Feldtest (mit Nutzer):** Dokumentierter Verbindungstest zwischen dem echten Xiaomi 18 Pro Max (China-ROM, Build `4.0.36.0.XEOCNXM.D02`) und `nbt_sim` auf dem Laptop. Erst danach gilt M3 als vollständig abgeschlossen.

### M4 – Android Auto Empfänger (`packages/proto_android_auto`) – PRIORITÄT 2
**Ziel:** Unterstützung klassischer Android-Geräte (und ggf. Xiaomi-Geräte mit funktionsfähigem AA) gegen `nbt_sim`. Grundlage: [`docs/protocols/ANDROID_AUTO.md`](protocols/ANDROID_AUTO.md).
- **Arbeitspakete:**
  - AAP-Framing und Kanal-Multiplexing (Control, Video, Media/Nav/System-Audio, Mic, Input, Sensor).
  - USB-AOA-Handshake-Modell + Wireless Handover (BT/RFCOMM → Wi-Fi).
  - Mapping von `idrive_hmi`-Events auf AAP-Rotary-/Key-/Focus-Events (native Drehregler-Unterstützung!).
  - Hinweis: Keine ungeprüfte Blood-Eigenkrypto für produktive TLS-Verbindungen nutzen (siehe [`docs/BLOOD_TOOLCHAIN.md`](BLOOD_TOOLCHAIN.md)).
- **Akzeptanzkriterien:**
  - Parser-, Multiplexer- und FSM-Tests grün.
  - Optionaler Realgerätetest gegen `nbt_sim` dokumentiert.

### M5 – Apple CarPlay Empfänger (`packages/proto_carplay`) – PRIORITÄT 3
**Ziel:** Sauber abgegrenzte CarPlay-Empfänger-Architektur und ehrliche Dokumentation aller externen Voraussetzungen. Grundlage: [`docs/protocols/APPLE_CARPLAY.md`](protocols/APPLE_CARPLAY.md).
- **Arbeitspakete:**
  - Session-, Control- und Media-Schichtenmodell (iAP2-Discovery/Control, AirPlay/CarPlay-Stream-Schnittstellen).
  - Bluetooth/BLE → Wi-Fi Handover sowie USB-Schnittstelle auf Abstraktionsebene.
  - Klare Dokumentation der Apple-Authentifizierungs-/MFi-Grenzen und Verweis auf die Referenzanalyse in `valinet/nbt-aacp` (keine Umgehung oder Einbettung proprietärer Schlüssel).
- **Akzeptanzkriterien:**
  - Architektur-Interfaces, Framing-Mocks und Integrationstests gegen `nbt_sim` grün.
  - MFi-/Zertifikatsgrenzen transparent im README/Docs ausgewiesen.

### M6 – ENET/OBD2 Pre-Flight & Deployer-Core (`packages/deployer`)
**Ziel:** Sicheres Laptop-/Companion-Tool zur Vorbereitung einer späteren NBT-Installation – zunächst gegen ein Mock-SSH/ENET-Ziel.
- **Arbeitspakete:**
  - Strikter **Read-Only Pre-Flight Check**: Auslesen/Validieren von Headunit-Typ (`HU_NBT` vs. auszuschließende `NBT Evo` / `CIC` / `EntryNav`), Kartenname (`NEXT`), Softwarestand, freiem Speicher und WLAN-Hardwarestatus.
  - Backup- & Manifest-Prüfung (SHA-256-Prüfsummen, Versionsabgleich, Vollständigkeitsprüfung vor jedem Schreibschritt).
  - Rollback-Verifikation & Dry-Run-Modus als Standard.
  - Keine eingebauten Passwörter, Exploits oder Schutzumgehungen.
- **Akzeptanzkriterien:**
  - Komplette Testsuite gegen Mock-NBT-Ziel (erfolgreicher Check, falscher Headunit-Typ → harter Abbruch, fehlendes Backup → harter Abbruch, Rollback-Simulation).

---

## Phase B – Portierung auf BMW NBT (QNX 6.5 x86 – „BMW-Sprache“)

### M7 – Fahrzeug-Verifikation & QNX-6.5-Cross-Toolchain
**Ziel:** Alle offenen Hardware-Fakten schließen und eine saubere Ziel-Build-Umgebung für `targets/nbt_qnx65_x86/` herstellen.
- **Arbeitspakete:**
  - Offene Nachweise aus [`docs/ZIELKLAERUNG.md`](ZIELKLAERUNG.md) schließen:
    - Foto der Karten-/Versionsanzeige (`HU_NBT` / `NEXT`).
    - Exakter HyperOS-Build des Xiaomi 18 Pro Max.
    - Vorhandener OBD2-Adapter (Hersteller/Modell, echte ENET-Tauglichkeit).
    - NBT-WLAN-Ausstattung (interner Antennenanschluss ja/nein).
  - Referenzprojekte (`valinet/nbt-aacp`, `JayJay3071/nbt-android-auto`) gezielt auf Architektur- und QNX-6.5-ABI-Details prüfen.
  - Legitime QNX-6.5-x86-Cross-Compile-Toolchain (C/C++) dokumentieren und einrichten.
- **Akzeptanzkriterien:**
  - Checkliste in `docs/ZIELKLAERUNG.md` vollständig belegt (ohne VIN/PII).
  - Minimal-Binary für QNX 6.5 x86 lässt sich reproduzierbar bauen (noch kein Fahrzeug-Install).

### M8 – Portierung Core & Protokolle nach C/C++ (QNX 6.5 x86) + NBT-HAL
**Ziel:** Übertragung der in Phase A verifizierten Logik auf die echte Zielplattform unter `targets/nbt_qnx65_x86/`.
- **Arbeitspakete:**
  - C/C++-Portierung von Session-FSM (`core`), `idrive_hmi` und den verifizierten Protokoll-Cores (`proto_carwith`, `proto_android_auto`, optional `proto_carplay`).
  - QNX-6.5-HAL-Anbindung:
    - Grafik/Video (QNX Screen / Hardware-Decoding).
    - Audio & Mikrofon (`io-audio`, Echo-Unterdrückung falls unterstützt).
    - BMW HMI & iDrive-4-Controller (inkl. `PDC`/Rückfahrkamera-Vorrang).
    - USB / WLAN / BT-Integration.
  - Wiederverwendung der Phase-A-Replay-Tests gegen die C/C++-Implementierung (Parity-Tests Blood vs. C/C++).
- **Akzeptanzkriterien:**
  - Parity-Tests bestehen für alle portierten Zustandsmaschinen und Protokoll-Parser.
  - Sauberes Packaging-Format mit SHA-256-Manifest für den Deployer (M6).

### M9 – Sichere Inbetriebnahme im Stand & Abnahme
**Ziel:** Kontrollierter Test am stehenden Alpina B3 (2013) mit vollständiger Rückfallmöglichkeit.
- **Arbeitspakete:**
  - Autorisierte Read-Only-Prüfung via ENET (`deployer`), stabile Fahrzeug-Stromversorgung sicherstellen.
  - Vollständiges Backup der zu ergänzenden Dateien/Konfiguration vor jeglicher Änderung.
  - Funktionstest ausschließlich im **Stand** (Zündung an, Fahrzeug gesichert):
    1. Original-iDrive & Rückkehr per `MENU`.
    2. `PDC` / Rückfahrkamera übersteuert Projektion sofort.
    3. Xiaomi CarWith (CarLife USB / ICCOA Wireless falls Hardware passt).
    4. Audio, Mikrofon, Telefonie, iDrive-Drehregler.
    5. Android Auto / Apple CarPlay (je nach Stand).
  - Rollback-Test oder nachgewiesener Wiederherstellungspfad.
- **Akzeptanzkriterien:**
  - Ausgefüllte Prüfmatrix angelehnt an `docs/research/perplexity_alpina_b3_nbt_xiaomi/13_VIDEO_UND_FUNKTIONSNACHWEIS_CHECKLISTE.md` und `14_PRUEFMATRIX_ZUM_AUSFUELLEN.csv`.
  - Keine Beeinträchtigung von Original-Fahrzeugfunktionen.

---

## Risikoübersicht

| Risiko | Auswirkung | Gegenmaßnahme im Plan |
| --- | --- | --- |
| Xiaomi China-ROM spricht nur CarWith/CarLife statt AA | AA-Receiver allein reicht nicht | CarWith/CarLife ist **Priorität 1 (M3)**, getrennt von AA (M4). |
| Reines Bluetooth zu langsam für Video | Keine flüssige Darstellung | Klare Trennung: BT/BLE nur Discovery/Handover, Video über Wi-Fi oder USB. |
| NBT (2013) hat evtl. kein internes WLAN | Kein natives Wireless ohne USB-Stick | Hardwareprüfung vorab (M6/M7), USB als stabile Baseline. |
| Blood ist early pre-alpha, kein QNX-6.5-Target | Kein direktes Blood-Binary auf NBT | 2-Phasen-Architektur: Phase A Blood (Host), Phase B C/C++ (QNX 6.5). |
| Fehlerhafte Headunit-Änderung | Ausfall des iDrive/NBT | Read-Only Pre-Flight, Backup + Rollback-Pflicht (M6/M9), keine Schutzumgehung. |
| MFi / Apple-Authentifizierung | CarPlay nicht ohne Weiteres eigenständig realisierbar | Ehrliche Abgrenzung in M5, Fokus auf offene/verifizierte Bausteine. |
