# `targets/nbt_qnx65_x86` – Phase B Zielplattform

Zielverzeichnis für die spätere Portierung auf das reale **BMW NBT / iDrive 4 (QNX 6.5 auf 32-bit x86)** im Alpina B3 (2013) – Meilensteine **M7–M9** in [`docs/PLAN.md`](../../docs/PLAN.md).

## Geplante Inhalte (erst nach Phase A)
- QNX-6.5-x86-Cross-Compile-Konfiguration (C/C++).
- Portierte Protokoll-Cores und Zustandsmaschinen (mit Parity-Tests gegen die Blood-Referenz aus `packages/`).
- NBT-HAL: QNX Screen / Hardware-Video-Decoding, `io-audio` & Mikrofon, BMW HMI & iDrive-4-Controller (`PDC`/Rückfahrkamera-Vorrang), USB / WLAN / BT.
- Verpackungs- und Manifest-Definition (SHA-256) für den sicheren Deployer (`packages/deployer`).

## Referenzprojekte für Phase B
- `valinet/nbt-aacp`
- `JayJay3071/nbt-android-auto`
