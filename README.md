# Alpina Integration: Android Auto, Apple CarPlay & Xiaomi CarWith

Projekt zur nativen Integration von **Xiaomi CarWith** (Priorität 1), **Android Auto** und **Apple CarPlay** auf dem originalen **BMW NBT / iDrive 4** (QNX 6.5 auf 32-bit x86) in einem **Alpina B3 (Baujahr 2013)** – unter Verwendung von Originaldisplay (1280×480) und iDrive-Controller, ohne zusätzliche MMI-Box.

## Status

- **Phase A (Blood)** ist für den Fokus **Xiaomi CarWith + Deployer** auf dem Linux-Host geprüft (`53/53` Tests, `0` Lint-Befunde): [Session/HAL](packages/core/README.md), [iDrive-Bedienung](packages/idrive_hmi/README.md) (inkl. 3× `MEDIA` & Favoritentasten `1–8`), [NBT-Simulator](packages/nbt_sim/README.md) (**M2**), [Transport](packages/transport/README.md) & [Xiaomi CarWith](packages/proto_carwith/README.md) (**M3a/M3b** inkl. CarLife-4.0-Protobuf-Codec) sowie [Read-Only Pre-Flight & Deployer-Core](packages/deployer/README.md) (**M6**).
- **Phase B (C++98-Kern, M8-Vorbereitung)** ist unter [`targets/nbt_qnx65_x86/`](targets/nbt_qnx65_x86/README.md) für QNX SDP 6.5.0 (GCC 4.4.2) portiert und mit Parity-Tests (`9/9`, inkl. Protobuf-Codec, JSON-Config-Loader mit Sicherheitsinvarianten, POSIX-TCP-Loopback-Probe und `19/19` `oem.json`-Ereignissen identisch mit Blood) sowie `SHA256SUMS`-Bundling geprüft. **M4** (Android Auto) und **M5** (Apple CarPlay) sind bewusst zurückgestellt, bis Xiaomi CarWith läuft.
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
