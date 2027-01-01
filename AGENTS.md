# AGENTS.md

Gemeinsame Arbeitsgrundlage für die sequenzielle Zusammenarbeit an diesem Repository zwischen **Antigravity** und **OpenAI Codex** (sowie menschlichen Entwicklern).

## 1. Projektüberblick

- **Repository:** `Alpina-Integration-Android_Auto-Apple_Carplay-Xiaomi_CarWith`
- **Ziel-Fahrzeug / Plattform:** Alpina B3 (Baujahr 2013) mit **Original BMW NBT / iDrive 4** (QNX 6.5 auf 32-bit x86), Werksdisplay (1280×480, kein Touchscreen) und iDrive-Drehcontroller – ohne zusätzliche MMI-Box.
- **Ziel-Integrationen (Priorität):**
  1. **Xiaomi CarWith (`com.miui.carlink`)** – **Priorität 1** für das Xiaomi 18 Pro Max (China-ROM); Pfade: Baidu CarLife (USB/TCP, durch Screenshot belegt) und ICCOA CarLink (BLE/BT Discovery → Wi-Fi).
  2. **Android Auto (AAP)** – Priorität 2.
  3. **Apple CarPlay** – Priorität 3 (MFi-/Authentifizierungsgrenzen beachten).
- **2-Phasen-Strategie & Programmiersprache:**
  - **Phase A (Host-First in Blood):** Entwicklung und Verifikation aller Protokoll-Cores, Zustandsmaschinen, des Host-Simulators (`nbt_sim`) und des Read-Only-Deployers in **Blood** ([`anomalyco/blood`](https://github.com/anomalyco/blood), `.blood`-Dateien, `workspace.blood` / `package.blood`).
  - **Phase B (Portierung auf BMW NBT):** Übertragung der verifizierten Logik auf C/C++ für **QNX 6.5 (32-bit x86)** unter `targets/nbt_qnx65_x86/`, da Blood (early pre-alpha) kein QNX-6.5-Target besitzt.
- **Transport-Grundsatz:** Bluetooth/BLE dient nur für Discovery, Pairing und Handover. Flüssige Videoprojektion benötigt physikalisch **WLAN (Wi-Fi Direct / 5-GHz-AP)** oder **USB**.

## 2. Vorhandene Recherche, Belege & Planung

- **Recherche (unverändert lassen!):** `docs/research/perplexity_alpina_b3_nbt_xiaomi/` (17 Dateien, Stand 31.12.2026)
  - Einstieg: `00_START_HIER.md` und `07_KI_UEBERGABE_START_HIER.md`
  - Referenzprojekte: `JayJay3071/nbt-android-auto`, `valinet/nbt-aacp` (QNX 6.5 / x86 auf Original-NBT)
- **Nutzerbeleg:** `docs/evidence/xiaomi_carwith_settings.jpg` (belegt `com.miui.carlink` mit „Über CarLife verbinden“ und „EasyConnection“).
- **Verbindliche Planungs- und Architektur-Doku:**
  - `docs/PLAN.md` – Masterplan (Meilensteine **M0–M9**) für **OpenAI Codex**
  - `docs/ARCHITECTURE.md` – 2-Phasen-Architektur, Transport-Fakten & Sicherheitsgrenzen
  - `docs/BLOOD_TOOLCHAIN.md` – Blood-Installation, Workflow (`blood check`, `blood test`, `blood lint`) und Pre-Alpha-Leitplanken
  - `docs/protocols/` – Spezifikationen für CarWith, Android Auto und Apple CarPlay
  - `docs/ZIELKLAERUNG.md` – Bereits getroffene Entscheidungen und offene Fahrzeug-/Telefon-Nachweise

> **Regel für alle KIs:** Bereits belegte Fakten aus der Recherche nicht unnötig neu zusammentragen und keine unbestätigten Kompatibilitätsversprechen machen.

## 3. Projektstruktur

Die Projektstruktur und der Masterplan sind festgelegt. Produktivcode startet ab Meilenstein **M0** gemäß `docs/PLAN.md` (Phase A in **Blood**, danach Phase B Portierung auf **QNX 6.5 x86**).

```text
.
├── AGENTS.md                 # Gemeinsame Regeln & Konventionen für Antigravity & OpenAI Codex
├── README.md                 # Projektbeschreibung, Stand & Einstieg
├── .gitignore                # Ignoriert u. a. Secrets, OS-Dateien, Builds & .blood/-Caches
├── docs/
│   ├── HANDOFF.md            # Sequenzielles Übergabe-Log zwischen Antigravity und Codex
│   ├── PLAN.md               # Detaillierter Masterplan (M0–M9)
│   ├── ARCHITECTURE.md       # Systemarchitektur & 2-Phasen-Strategie (Blood → QNX 6.5 x86)
│   ├── BLOOD_TOOLCHAIN.md    # Blood-Installation, Workflow & Pre-Alpha-Leitplanken
│   ├── ZIELKLAERUNG.md       # Getroffene Entscheidungen & offene Hardware-/Testnachweise
│   ├── evidence/             # Anonymisierte Nutzerbelege (z. B. CarWith-Screenshot)
│   ├── protocols/            # Spezifikationen (XIAOMI_CARWITH, ANDROID_AUTO, APPLE_CARPLAY)
│   └── research/             # Unveränderte Recherche-Pakete (z. B. Perplexity)
├── packages/                 # Phase A: Blood Multi-Package-Workspace (ab M0)
│   ├── core/                 # Domänentypen, HAL-Services & Session-FSM
│   ├── idrive_hmi/           # iDrive-4-Event-Mapping & PDC/MENU-Override
│   ├── transport/            # USB (AOA/ADB/iAP2) & BLE/BT → Wi-Fi Abstraktion
│   ├── proto_carwith/        # Prio 1: Baidu CarLife (M3a) & ICCOA CarLink (M3b)
│   ├── proto_android_auto/   # Prio 2: Android Auto Protocol (AAP)
│   ├── proto_carplay/        # Prio 3: Apple CarPlay (MFi-Grenzen dokumentiert)
│   ├── nbt_sim/              # Host-Simulator (1280×480, virtuelles iDrive-Rädchen)
│   └── deployer/             # ENET/OBD2 Read-Only Pre-Flight, Backup & Rollback
├── targets/
│   └── nbt_qnx65_x86/        # Phase B: Portierung auf BMW NBT (C/C++, QNX 6.5 x86)
├── config/                   # Beispielkonfigurationen (keine Secrets/VINs!)
├── scripts/                  # Build-, Test- und Hilfsskripte
└── tests/                    # Paketübergreifende Integrations-, Replay- & Parity-Tests
```

## 4. Konventionen

- **Sprache:**
  - Dokumentation (`README.md`, `docs/`, `AGENTS.md`, `HANDOFF.md`): Deutsch.
  - Code-Kommentare, Bezeichner und Commit-Messages: bevorzugt Englisch (einheitlich halten).
- **Blood-Spezifika:**
  - Manifeste: `workspace.blood` (Root) und `packages/*/package.blood` mit explizit minimalen `caps`.
  - Quelldateien: `.blood`.
  - **Niemals `.blood/`-Build-Caches oder `*.blood.cache` committen.**
  - Vor Blood-Code immer die offizielle `skills/blood/SKILL.md` aus `anomalyco/blood` prüfen.
  - `std.SecureMap` für untrusted Netzwerk-/Protokolldaten nutzen; Blood-Krypto/TLS nicht als produktionssicher annehmen.
- **Commits:** Kurz, präzise, im Format *Conventional Commits* (`feat:`, `fix:`, `docs:`, `refactor:`, `test:`, `chore:`).
- **Sicherheit & Secrets:**
  - Niemals API-Keys, Tokens, Zertifikate, private Schlüssel oder fahrzeugspezifische Zugangsdaten/VINs committen.
  - Keine Umgehung von Schutzmechanismen, keine unautorisierten Patches oder automatischen Eingriffe am Fahrzeug ohne ausdrückliche Freigabe.
  - `PDC`/Rückfahrkamera und `MENU` müssen jede Projektion jederzeit sofort übersteuern können.
- **Änderungsumfang:**
  - Pro Session gezielt **einen Meilenstein** (oder Teil-Meilenstein) gemäß `docs/PLAN.md` umsetzen.
  - Bestehende Dokumentation und Recherche-Dateien unter `docs/research/` nicht verändern (nur ergänzen).

## 5. Zusammenarbeit auf `main` (Antigravity & OpenAI Codex)

Da Antigravity und OpenAI Codex **nicht gleichzeitig**, sondern **sequenziell** genutzt werden, arbeiten beide direkt auf dem Branch **`main`**:

1. **Vor Beginn einer Session:** Mit `git status -sb` den Branch `main` und den Arbeitsstand prüfen. Fremde Änderungen erhalten. Dann `git pull --rebase origin main` ausführen und `docs/HANDOFF.md` lesen.
2. **Während der Arbeit:** Direkt auf `main` entwickeln, keine Force-Pushes (`git push --force` ist tabu).
3. **Am Ende einer Session:**
   - Alle zutreffenden Tests/Checks ausführen (ab M0: `blood check`, `blood test`, `blood lint`).
   - Übergabe in `docs/HANDOFF.md` aktualisieren (*Wer hat gearbeitet? Was wurde geändert? Was ist der nächste offene Meilenstein?*).
   - Mit `git diff --cached --check` den Commit prüfen, dann committen und mit `git push origin main` veröffentlichen.
