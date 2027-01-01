# Alpina Integration: Android Auto, Apple CarPlay & Xiaomi CarWith

Projekt zur nativen Integration von **Xiaomi CarWith** (Priorität 1), **Android Auto** und **Apple CarPlay** auf dem originalen **BMW NBT / iDrive 4** (QNX 6.5 auf 32-bit x86) in einem **Alpina B3 (Baujahr 2013)** – unter Verwendung von Originaldisplay (1280×480) und iDrive-Controller, ohne zusätzliche MMI-Box.

## Status

- **Phase A (Fokus Xiaomi CarWith + Deployer)** ist auf dem Linux-Host geprüft: [Session/HAL](packages/core/README.md), [iDrive-Bedienung](packages/idrive_hmi/README.md), [NBT-Simulator](packages/nbt_sim/README.md) (**M2**), [Transport](packages/transport/README.md) & [Xiaomi CarWith](packages/proto_carwith/README.md) (Baidu CarLife **M3a** + ICCOA CarLink Wireless **M3b**) sowie der [Read-Only Pre-Flight & Deployer-Core](packages/deployer/README.md) (**M6**). Der Simulator startet nach der [Installation](docs/BLOOD_TOOLCHAIN.md) mit `blood run nbt_sim.main`.
- **Bewusst zurückgestellt:** **M4** (Android Auto) und **M5** (Apple CarPlay) werden erst ergänzt, nachdem **Xiaomi CarWith** vollständig läuft und erprobt ist. Als Nächstes folgen der reale Laptop-Verbindungstest mit dem **Xiaomi 18 Pro Max (China-ROM)** sowie **Phase B (M7–M8)**: Fahrzeugnachweise & Portierung nach C/C++ für QNX 6.5 x86.
- **2-Phasen-Ansatz:**
  1. **Phase A (`packages/`):** Host-First-Entwicklung, Protokoll-Cores, Simulator (`nbt_sim`) und Read-Only-Deployer in **Blood** (`anomalyco/blood`).
  2. **Phase B (`targets/nbt_qnx65_x86/`):** Portierung der verifizierten Module auf **C/C++ für BMW NBT / QNX 6.5 x86**.
- **Branch-Modell:** Sequenzielle Zusammenarbeit von **Antigravity** und **OpenAI Codex** direkt auf `main` (siehe [AGENTS.md](./AGENTS.md) und [docs/HANDOFF.md](./docs/HANDOFF.md)).

## Wichtige Dokumente

- [Masterplan (M0–M9)](./docs/PLAN.md) – Verbindlicher Umsetzungsplan für Codex (Phase A in Blood → Phase B QNX 6.5 x86).
- [Architektur](./docs/ARCHITECTURE.md) – 2-Phasen-Design, Bluetooth-vs.-WLAN/USB-Fakten, Schichtenmodell und Sicherheitsgrenzen.
- [Blood-Toolchain](./docs/BLOOD_TOOLCHAIN.md) – Installation, Workflow und Pre-Alpha-Leitplanken für `anomalyco/blood`.
- [Zielklärung](./docs/ZIELKLAERUNG.md) – Getroffene Entscheidungen und noch offene Hardware-/Telefon-Nachweise.
- Protokollspezifikationen:
  - [Xiaomi CarWith / CarLife / ICCOA CarLink (Prio 1)](./docs/protocols/XIAOMI_CARWITH.md)
  - [Android Auto / AAP (Prio 2)](./docs/protocols/ANDROID_AUTO.md)
  - [Apple CarPlay (Prio 3)](./docs/protocols/APPLE_CARPLAY.md)
- [AGENTS.md](./AGENTS.md) – Verbindliche Arbeitsregeln, Struktur und Konventionen für KI-Agenten.
- [docs/HANDOFF.md](./docs/HANDOFF.md) – Übergabe-Log zwischen Antigravity und OpenAI Codex.
- [Perplexity-Recherche (Einstieg)](./docs/research/perplexity_alpina_b3_nbt_xiaomi/00_START_HIER.md) – Unveränderte Wissensbasis (inkl. `JayJay3071/nbt-android-auto` und `valinet/nbt-aacp`).
