# Architektur – Alpina B3 (2013) NBT Smartphone-Integration

> **Status:** Zielarchitektur & Entwicklungsplan (Phase A in **Blood**, Phase B Portierung auf **QNX 6.5 x86**).
> Grundlage sind die unveränderten Recherche-Dateien unter `docs/research/perplexity_alpina_b3_nbt_xiaomi/` sowie der vom Nutzer bereitgestellte Screenshot [`docs/evidence/xiaomi_carwith_settings.jpg`](evidence/xiaomi_carwith_settings.jpg).

## 1. Zielbild und Stand der beiden Phasen

Das Diagramm zeigt den geplanten Endzustand. Auf dem Host bleiben Simulator, Transporttests und TCP-Probe getrennt. [Prüfanleitung](../tests/README.md).

Das Projekt verfolgt bewusst einen **Host-First-Ansatz in zwei klar getrennten Phasen**, um Protokolle und Zustandsmaschinen frühzeitig sicher und reproduzierbar zu verifizieren, bevor irgendeine Software auf die reale BMW-Headunit gelangt.

```text
┌─────────────────────────────────────────────────────────────────────────┐
│ Phase A: Host-First in Blood (Linux / Desktop / Simulator)              │
│                                                                         │
│  [Xiaomi 18 Pro Max] ──┐                                                │
│  [Android Phone]     ──┼──► Transport ──► Protocol Core ──► core / HMI  │
│  [iPhone]            ──┘    (USB /        (CarWith/CarLife,  (State-    │
│                              BLE+Wi-Fi)    AA, CarPlay)       Machine)  │
│                                                                  │      │
│                                                                  ▼      │
│                                                    [nbt_sim 1280×480]   │
│                                                    + blood test /       │
│                                                      pkg/verify         │
└─────────────────────────────────────────────────────────────────────────┘
                                     │
                    Nach erfolgreichem Phase-A-Nachweis
                                     ▼
┌─────────────────────────────────────────────────────────────────────────┐
│ Phase B: Portierung auf BMW NBT / iDrive 4 (QNX 6.5 auf 32-bit x86)     │
│                                                                         │
│  Verifizierte State-Machines & Protokoll-Cores ──► C/C++ Runtime        │
│                                                    + QNX 6.5 HAL        │
│                                                    (QNX Screen,         │
│                                                     io-audio, BMW HMI,  │
│                                                     USB/WLAN/BT-Stack)  │
│  Referenz: valinet/nbt-aacp & JayJay3071/nbt-android-auto               │
└─────────────────────────────────────────────────────────────────────────┘
```

### Warum zwei Phasen?
- **Blood** (`anomalyco/blood`, aktuell early pre-alpha) bietet schnelle inkrementelle Checks (`blood check`), *Typed Effects* (sauber austauschbare HAL-Services für Tests), Property-Testing und Model Checking (`pkg/verify`). Es adressiert derzeit Linux, macOS, Windows und WebAssembly – besitzt aber **noch kein Target für QNX 6.5 (32-bit x86)**.
- In **Phase A** prüfen wir die Session mit `pkg/verify`. `nbt_sim` verwendet lokale Zeitgeber und simulierte Medien. Die Protokolltests verwenden separate HAL-Fakes. Für das echte Xiaomi 18 Pro Max gibt es eine eigenständige C++98-Probe am Laptop.
- In **Phase B („BMW-Sprache“)** werden die stabilen Protokoll-Module und Zustandsmaschinen auf die reale NBT-Plattform (**C/C++ für QNX 6.5 x86**) portiert und in die BMW-Systemschichten (Display, Audio, Mikrofon, iDrive-Controller, ENET-SSH-Installer) eingebunden – unter Nutzung der Erkenntnisse aus `valinet/nbt-aacp` und `JayJay3071/nbt-android-auto`.

## 2. Transport-Layer: Bluetooth vs. WLAN vs. USB (technische Fakten)

> **Wichtige Klarstellung zum Nutzerwunsch „per Bluetooth“:** Reines Bluetooth reicht physikalisch **nicht** für flüssige Videoprojektion (60 fps).

| Transport | Nutzdatenrate (typisch) | Geeignet für | Rolle in dieser Architektur |
| --- | --- | --- | --- |
| **Bluetooth / BLE** | ~2–3 Mbit/s (BT Classic) bzw. niedriger (BLE) | Discovery, Pairing, Verbindungs-Handover, ggf. HFP/A2DP-Steuerung | **Initialisierung & Handover** beim kabellosen Aufbau |
| **Wi-Fi Direct / 5-GHz-AP** | Deutlich > 20 Mbit/s | H.264/H.265-Videostream (8–20+ Mbit/s), Audio, Eingabe-Rückkanal | **Eigentlicher Streaming-Transport** bei drahtloser Nutzung |
| **USB (Datenkabel)** | Stabil, geringe Latenz, Stromversorgung inklusive | Video, Audio, Mikrofon, Input ohne Funk-Zusatzhardware | **Zuverlässige Baseline** auf jedem Original-NBT |

- Bei **allen drei Zielprotokollen** (Xiaomi CarWith/ICCOA CarLink, Android Auto Wireless, Apple CarPlay Wireless) läuft die drahtlose Verbindung nach demselben Industriestandard ab:
  **Bluetooth/BLE Discovery → automatischer Wechsel auf Wi-Fi Direct / 5-GHz-WLAN-AP** für Video, Audio und Bedien-Events.
- **Konsequenz für den Alpina B3 (2013):**
  - Per **USB** ist laut den Referenzprojekten keine zusätzliche Funkhardware erforderlich.
  - Für **Wireless** muss am konkreten Fahrzeug geprüft werden, ob das verbaute Original-NBT internes WLAN samt passendem Antennenanschluss besitzt oder ob ein kompakter USB-WLAN-Stick erforderlich ist (vgl. `docs/research/perplexity_alpina_b3_nbt_xiaomi/02_WIE_DIE_INTEGRATION_FUNKTIONIERT.md` und `05_DEIN_OBD_ADAPTER_UND_ANBIETERANFRAGE.md`).

## 3. Schichtenarchitektur (Hexagonal / Typed Effects in Blood)

Alle Protokoll-Module sind strikt von der konkreten Zielplattform entkoppelt. In Blood werden Hardware- und OS-Abhängigkeiten als explizite Services (*Typed Effects*) deklariert, sodass Tests und der Simulator vollständige Fakes einsetzen können.

```text
                ┌──────────────────────────────────────┐
                │            nbt_sim / QNX HAL         │
                │  Display · AudioOut · MicIn · Clock  │
                │      InputSource · Transport · Log   │
                └───────────────────▲──────────────────┘
                                    │ (Service-/HAL-Grenze)
                ┌───────────────────┴──────────────────┐
                │         core  +  idrive_hmi          │
                │  Gemeinsame Typen · Session-FSM ·    │
                │  PDC-/Rückwärtsgang-Priorität ·      │
                │  iDrive-4-Event-Mapping              │
                └─────▲─────────────▲─────────────▲────┘
                      │             │             │
        ┌─────────────┴──┐   ┌──────┴──────┐   ┌──┴──────────────┐
        │ proto_carwith  │   │ proto_      │   │ proto_carplay   │
        │ (Prio 1)       │   │ android_    │   │ (Prio 3)        │
        │ 1A: CarLife    │   │ auto        │   │ iAP2 + AirPlay  │
        │ 1B: ICCOA      │   │ (Prio 2)    │   │ (MFi-Grenzen    │
        │     CarLink    │   │ AAP         │   │  beachten)      │
        └─────────────┬──┘   └──────┬──────┘   └──┬──────────────┘
                      └─────────────┼─────────────┘
                                    ▼
                        ┌───────────────────────┐
                        │       transport       │
                        │ USB (AOA/ADB/iAP2) ·  │
                        │ BLE/BT Discovery ·    │
                        │ Wi-Fi TCP/UDP         │
                        └───────────────────────┘

Separat (Laptop-/Companion-Werkzeug):
                        ┌───────────────────────┐
                        │       deployer        │
                        │ ENET/OBD2 Pre-Flight  │
                        │ Read-Only-Prüfung ·   │
                        │ Backup & Rollback     │
                        └───────────────────────┘
```

### Modulübersicht

| Paket (`packages/`) | Verantwortung | Priorität |
| --- | --- | --- |
| `core` | Gemeinsame Domänentypen (`VideoFrame`, `AudioPcm`, `InputEvent`, `SessionState`, `ProtocolId`), HAL-Service-Interfaces (`Display`, `AudioOut`, `MicIn`, `InputSource`, `Transport`, `Clock`, `Log`) und zentrale Session-Zustandsmaschine. | Fundament |
| `idrive_hmi` | iDrive 4, Lenkrad, dreimal MEDIA und Favoriten. OEM-Signale verdrängen konkurrierende Tasten im selben Eingabezyklus. | Fundament |
| `transport` | Mehrkanal-TCP auf Loopback, begrenzte Empfangs- und Sendepuffer, BLE- und WLAN-Testadapter. | Fundament |
| `nbt_sim` | Desktop-Simulator mit 1280×480, virtuellem Controller, stummem Audiozähler und reproduzierbaren Replay-Logs. | Fundament |
| `proto_carwith` | CarLife-Kanaldecoder und Protobuf-Handshake. Separates synthetisches ICCOA-Modell für Discovery und Handover. | Prio 1 |
| `proto_android_auto` | Platzhalter für AAP. | Zurückgestellt |
| `proto_carplay` | Platzhalter für einen autorisierten CarPlay-Pfad. | Zurückgestellt |
| `deployer` | Lesende Prüfung und simulierte Schreibvorgänge mit Backup, Freigabe und Rücksicherung. | Begleitend |

### Zuständigkeit für Bild und Ton

Nur die lokale `core.Session` darf `Streaming` freigeben. Ein OEM-Ereignis widerruft einen laufenden Startwunsch. Ein späterer Handshake-Abschluss oder ein Telefonwunsch kann ihn nicht erneuern. Beim Wechsel zu BMW schaltet die HAL zuerst das Bild, dann den Ton um. Danach erst folgen Netzwerkbenachrichtigungen. Ein echter Adapter muss auch bereits eingereihte Bilder verwerfen und Sensorereignisse unabhängig von blockierender Verbindungsarbeit zustellen.

Der [C++98-Kern](../targets/nbt_qnx65_x86/README.md) prüft zusätzlich die Freigabe durch den Kamerastatus und die A2I-Quelle. Der HAL-Stub simuliert diese Meldungen. Für QNX 6.5 fehlen der SDK-Nachweis und die Anbindung an BMW-WAL, MOST, A2I, USB und WLAN.

## 4. Sicherheits- und Nicht-Umgehungs-Leitplanken

1. **Keine Schutzumgehung:** Keine Umgehung von Fahrzeug-Schutzmechanismen, keine extrahierten/geleakten Schlüssel, keine unautorisierten Patches oder geheimen Zugänge.
2. **Sichere Deployer-Architektur:** `deployer` arbeitet standardmäßig **read-only**. Schreibende Vorgänge dürfen erst nach expliziter Nutzerfreigabe, erfolgreichem Headunit-Backup und verifiziertem Rollback-Plan erfolgen.
3. **Fahrzeugsicherheit zuerst:** Die originale BMW-Priorität für **PDC / Rückfahrkamera**, Warnmeldungen und sofortige Rückkehr ins Original-iDrive (`MENU`-Taste) ist als unveränderbare Invariante im `core`/`idrive_hmi`-Design verankert.
4. **Kryptografie & Pre-Alpha-Hinweis (Blood):** Bloods eigene Krypto-/TLS-Bibliotheken sind laut Hersteller early pre-alpha und unaudited (siehe [`docs/BLOOD_TOOLCHAIN.md`](BLOOD_TOOLCHAIN.md)). Für produktive Kryptografie oder Authentifizierung dürfen keine ungeprüften Eigenlösungen verwendet werden.
5. **Keine Secrets / VINs im Repo:** Persönliche Kennungen, VINs, Zertifikate und lokale `.blood/`-Caches werden niemals eingecheckt.

## 5. Verweise

- Masterplan & Meilensteine: [`docs/PLAN.md`](PLAN.md)
- Blood-Toolchain & Konventionen: [`docs/BLOOD_TOOLCHAIN.md`](BLOOD_TOOLCHAIN.md)
- Protokollspezifikationen:
  - [`docs/protocols/XIAOMI_CARWITH.md`](protocols/XIAOMI_CARWITH.md)
  - [`docs/protocols/ANDROID_AUTO.md`](protocols/ANDROID_AUTO.md)
  - [`docs/protocols/APPLE_CARPLAY.md`](protocols/APPLE_CARPLAY.md)
- Zielklärung & offene Nachweise: [`docs/ZIELKLAERUNG.md`](ZIELKLAERUNG.md)
- Recherche-Einstieg: [`docs/research/perplexity_alpina_b3_nbt_xiaomi/00_START_HIER.md`](research/perplexity_alpina_b3_nbt_xiaomi/00_START_HIER.md)
