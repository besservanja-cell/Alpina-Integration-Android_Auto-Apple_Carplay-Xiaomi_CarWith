# `packages/proto_carwith` – Priorität 1

Empfänger-Modul für **Xiaomi CarWith (`com.miui.carlink`)** (Phase A in **Blood**, Meilenstein **M3**).

Siehe detaillierte Spezifikation: [`docs/protocols/XIAOMI_CARWITH.md`](../../docs/protocols/XIAOMI_CARWITH.md).

## Geplante Untermodule
- **M3a – Baidu CarLife:** USB/TCP-Framing, Handshake (1280×480), H.264-Video-Demux, Audio, Input-Rückkanal (belegt durch Screenshot „Über CarLife verbinden“).
- **M3b – ICCOA CarLink:** BLE/BT Discovery → Wi-Fi-Session-Aufbau und gemeinsamer Streaming-Pfad.
