# `packages/proto_android_auto` – Priorität 2

Empfänger-Modul für **Android Auto Protocol (AAP)** (Phase A in **Blood**, Meilenstein **M4**).

Siehe detaillierte Spezifikation: [`docs/protocols/ANDROID_AUTO.md`](../../docs/protocols/ANDROID_AUTO.md).

## Zuständigkeit
- AAP-Framing und Kanal-Multiplexing (Control, Video, Media/Nav/System-Audio, Mic, Input, Sensor).
- USB-AOA-Handshake-Modell und Wireless Handover (BT/RFCOMM → Wi-Fi).
- Nutzung von nativen Rotary-/Drehregler-Events über `packages/idrive_hmi`.
