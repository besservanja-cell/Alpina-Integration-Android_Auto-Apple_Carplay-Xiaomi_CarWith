# Alpina Integration: Android Auto, Apple CarPlay & Xiaomi CarWith

Projekt zur nativen Integration von **Xiaomi CarWith** (Priorität 1), **Android Auto** und **Apple CarPlay** auf dem originalen **BMW NBT / iDrive 4** (QNX 6.5 auf 32-bit x86) in einem **Alpina B3 (Baujahr 2013)** – unter Verwendung von Originaldisplay (1280×480) und iDrive-Controller, ohne zusätzliche MMI-Box.

## Stand und Einstieg

**Xiaomi CarWith hat Vorrang.** Der Linux-Host prüft Sitzungslogik, Paketformate und Fehlerfälle mit synthetischen Daten. Ein erfolgreicher Test mit dem Xiaomi 18 Pro Max oder dem BMW NBT steht noch aus. Android Auto (M4) und Apple CarPlay (M5) bleiben bis dahin zurückgestellt.

- Der [Blood-Simulator](packages/nbt_sim/README.md) zeigt 1280×480 Pixel und verarbeitet iDrive-Eingaben. Das [Beispiel-Replay](packages/nbt_sim/examples/oem.json) prüft 19 Ereignisse mit 464 Bildern und 928 synthetischen Paketen. `nbt_sim` stellt keine Telefonverbindung her.
- [Session](packages/core/README.md) und [Launcher](packages/idrive_hmi/README.md) geben PDC, Rückfahrkamera, Warnung und MENU sofort Vorrang. Dreimal MEDIA mit höchstens 750 ms Abstand oder Favorit 6 startet die Projektion. Taste 8 bleibt standardmäßig den Sportanzeigen vorbehalten.
- [Transport](packages/transport/README.md) und [CarWith](packages/proto_carwith/README.md) modellieren beide Wege von `dual_auto`. CarLife verwendet USB mit TCP-Weiterleitungen. Das drahtlose Verfahren wird mit simuliertem Handover geprüft. Eine automatische Umschaltung am Fahrzeug ist noch offen.
- Der [C++98-Kern](targets/nbt_qnx65_x86/README.md) enthält die **Laptop-Probe** für die CarLife-Kanäle Steuerung und Video. [Ablauf mit autorisiertem ADB](scripts/README.md). BMW-HAL und [Deployer](packages/deployer/README.md) arbeiten bisher mit Testadaptern. Es gibt keine Freigabe für eine Installation am Fahrzeug.

[Alle Prüfkommandos](tests/README.md) und [aktuelle Ergebnisse](docs/HANDOFF.md) sind separat dokumentiert. Für einen ersten Test ohne Fahrzeug nach [Installation von Blood](docs/BLOOD_TOOLCHAIN.md) und den [Linux-Bibliotheken](packages/nbt_sim/README.md) genügen diese Befehle im Repository-Stamm.

```sh
mkdir -p build
blood --frozen build nbt_sim.main -o build/nbt_sim
./build/nbt_sim --replay packages/nbt_sim/examples/oem.json --headless
```

## Wichtige Dokumente

- [Masterplan (M0–M9)](./docs/PLAN.md) – Verbindlicher Umsetzungsplan für Codex (Phase A in Blood → Phase B QNX 6.5 x86).
- [Architektur](./docs/ARCHITECTURE.md) – 2-Phasen-Design, Bluetooth-vs.-WLAN/USB-Fakten, Schichtenmodell und Sicherheitsgrenzen.
- [Blood-Toolchain](./docs/BLOOD_TOOLCHAIN.md) – Installation, Workflow und Pre-Alpha-Leitplanken für `anomalyco/blood`.
- [Zielklärung](./docs/ZIELKLAERUNG.md) – Getroffene Entscheidungen und noch offene Hardware-/Telefon-Nachweise.
- Protokolle und Quellen
  - [Xiaomi CarWith / CarLife / ICCOA CarLink (Prio 1)](./docs/protocols/XIAOMI_CARWITH.md)
  - [Android Auto / AAP (Prio 2)](./docs/protocols/ANDROID_AUTO.md)
  - [Apple CarPlay (Prio 3)](./docs/protocols/APPLE_CARPLAY.md)
- [AGENTS.md](./AGENTS.md) – Verbindliche Arbeitsregeln, Struktur und Konventionen für KI-Agenten.
- [docs/HANDOFF.md](./docs/HANDOFF.md) – Übergabe-Log zwischen Antigravity und OpenAI Codex.
- [Perplexity-Recherche (Einstieg)](./docs/research/perplexity_alpina_b3_nbt_xiaomi/00_START_HIER.md) – Unveränderte Wissensbasis (inkl. `JayJay3071/nbt-android-auto` und `valinet/nbt-aacp`).
