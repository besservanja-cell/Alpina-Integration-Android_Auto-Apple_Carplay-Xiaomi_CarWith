# Blood Toolchain & Konventionen

Kurzanleitung für die Entwicklung von **Phase A** mit der Programmiersprache **Blood** ([`anomalyco/blood`](https://github.com/anomalyco/blood)).

> **Status-Hinweis:** Blood ist eine junge Systemsprache in **early pre-alpha** (MIT-Lizenz, schnelle Entwicklung, Breaking Changes vor 1.0 möglich). Diese Datei fasst die wichtigsten Regeln für **OpenAI Codex (GPT)** und menschliche Entwickler zusammen.

## 1. Installation & Pflichtlektüre vor dem ersten Code

- **Offizielle Quelle:** `https://github.com/anomalyco/blood`
- **Installation (Linux / macOS):**
  - Im Checkout von `anomalyco/blood` den offiziellen Installer `tools/install/install.sh` prüfen und `sh tools/install/install.sh --version 0.0.29` ausführen. Das entspricht der in `workspace.blood` festgelegten Version.
  - Voraussetzungen (Linux): `glibc 2.27+`, `Clang 16+` (siehe aktuelle Blood-README).
  - Für den Linux-Workspace ab M2 müssen beim nativen Linken auch SDL2 ab 2.0.12, Cairo und Fontconfig verfügbar sein, einschließlich der Entwicklungsbibliotheken. Auf Debian/Ubuntu installiert `sudo apt-get install libsdl2-dev libcairo2-dev libfontconfig-dev fonts-dejavu-core` auch die Schrift für den [Simulator](../packages/nbt_sim/README.md). Ein Display wird nur für das Fenster benötigt.
  - Danach `export PATH="$HOME/.blood/bin:$PATH"` und `blood --version` prüfen.
- **Pflicht für Coding-Agenten:** Vor dem Schreiben von Blood-Code unbedingt die aktuelle **`skills/blood/SKILL.md`** aus dem `anomalyco/blood`-Repository lesen (inkl. Hinweis auf Sprachregeln, Fallstricke und aktuelle CLI-Flags), da sich Pre-Alpha-APIs zwischen Releases ändern können.

## 2. Projekt- & Workspace-Struktur

Blood strukturiert Multi-Package-Projekte über Manifeste:

```text
.
├── workspace.blood                 # Wurzel-Manifest (ab M0)
└── packages/
    ├── core/
    │   └── package.blood           # Paket-Manifest mit expliziten caps
    ├── idrive_hmi/
    │   └── package.blood
    ├── transport/
    │   └── package.blood
    ├── nbt_sim/
    │   └── package.blood
    ├── proto_carwith/
    │   └── package.blood
    ├── proto_android_auto/
    │   └── package.blood
    ├── proto_carplay/
    │   └── package.blood
    └── deployer/
        └── package.blood
```

- Quellcode-Dateien nutzen die Endung **`.blood`**.
- Jedes Package deklariert **explizite, minimale `caps`** (Capabilities) – kein blindes Vollprivileg.

## 3. Empfohlener Entwickler-Workflow (Inner Loop)

Alle Befehle im Repository-Stamm ausführen, damit alle acht Pakete erfasst werden. Nach dem ersten Checkout die in `package.lock` festgeschriebene Testabhängigkeit `verify` laden und prüfen. Mit gefülltem Cache funktioniert der folgende Ablauf auch ab dem zweiten Befehl offline.

```sh
blood pkg fetch
blood --frozen check
blood --frozen test
blood --frozen lint
mkdir -p build
blood --frozen build nbt_sim.main -o build/nbt_sim
./build/nbt_sim --replay packages/nbt_sim/examples/oem.json --headless
```

Für einen vollständigen Testlauf ohne gespeicherte Prüfergebnisse `BLOOD_NO_VERDICT_CACHE=1 blood test` nutzen. Zustandsbehaftete HAL-Fakes und der Simulator benötigen für einige Tests native Ausführung. `BLOOD_TEST_VM=1 blood test` kombiniert die VM mit Clang für diese Fälle.

1. **Vor neuem Code suchen (keine Doppel-Implementierung):**
   - `blood pkg search <keyword>` (lokale/offizielle Pakete prüfen)
   - `blood map --sig 'std.*<keyword>*'` (vorhandene Stdlib-Funktionen prüfen)
2. **Entwickeln & schnell testen:**
   - Nach jeder Änderung: `blood test` (inkrementell, führt betroffene Tests aus).
   - Für Zustandsmaschinen (insbesondere M1 `core` / `idrive_hmi`): Property-Tests und Model Checking über `pkg/verify`.
3. **Abschluss-Gate vor dem Commit:**
   - `blood check`
   - `blood test`
   - `blood lint`
   - `blood build nbt_sim.main -o build/nbt_sim` im Workspace-Stamm oder `blood build` in `packages/nbt_sim/`

## 4. Wichtige Pre-Alpha-Leitplanken

- **Build-Cache niemals committen:** Der lokale Cache-Ordner **`.blood/`** (sowie `*.blood.cache`) gehört **nicht** ins Git-Repo und ist in `.gitignore` eingetragen. (Hinweis aus Bloods Sicherheitsdoku: fremde `.blood/`-Caches in geklonten Repos nicht blind vertrauen.)
- **Kryptografie & TLS:** Bloods eigene `std.crypto`- und `pkg/tls`-Module sind laut Projektstatus **unaudited / early pre-alpha**. Für produktive Sicherheit/Authentifizierung (z. B. spätere TLS-/Pairing-Kanäle im Fahrzeug) nicht als produktionssicher annehmen oder blind verwenden.
- **Untrusted Network-Inputs:** Die Standard-`Map` / `Set` nutzt unseeded Hashing; für Daten aus untrusted Quellen (Netzwerk-Frames, USB-/BLE-Pakete, JSON-Inputs) **`std.SecureMap`** verwenden.
- **Typed Effects statt versteckter Seiteneffekte:** Alle Hardware- und OS-Zugriffe (`Display`, `AudioOut`, `MicIn`, `Transport`, `Clock`, `Fs`, `Log`) über Blood-Services modellieren, damit Tests und `nbt_sim` sauber austauschbare Fakes liefern können.
- **Zielplattform-Grenze:** Blood compiliert nativ für Linux/macOS/Windows sowie WebAssembly, aber **nicht** für **QNX 6.5 (32-bit x86)**. Die Portierung aufs BMW NBT erfolgt daher erst in **Phase B** unter `targets/nbt_qnx65_x86/` (siehe [`docs/ARCHITECTURE.md`](ARCHITECTURE.md)).
- **Version pinnen & dokumentieren:** Bei einem Versionswechsel `workspace.blood`, `package.lock` und `docs/HANDOFF.md` gemeinsam aktualisieren.
