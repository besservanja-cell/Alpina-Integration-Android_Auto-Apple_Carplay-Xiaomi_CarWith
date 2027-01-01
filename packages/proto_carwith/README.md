# `packages/proto_carwith` – Priorität 1

Empfänger-Modul für **Xiaomi CarWith (`com.miui.carlink`)** in Phase A (**Blood**).
Spezifikation: [`docs/protocols/XIAOMI_CARWITH.md`](../../docs/protocols/XIAOMI_CARWITH.md).

## Umgesetzt in M3a (Baidu CarLife – USB / Forwarded TCP)
- **`carlife_wire.blood`:**
  - 6 logische Kanäle (`Cmd`, `Video`, `MediaAudio`, `TtsAudio`, `Mic`, `Touch`) auf 1-basierten Transportspuren (Standardports `7240–7245`).
  - Streng begrenztes Framing (Control 8-Byte-BE-Header max. 64 KiB, Media 12-Byte-BE-Header max. 2 MiB), Streaming-`ChannelDecoder` für beliebige TCP-Splits und zusammengefasste Frames.
  - `FeatureConfig` auf Basis von **`std.SecureMap<str, str>`** (SipHash-1-3) gegen HashDoS bei untrusted Netzwerkdaten.
- **`input_mapper.blood`:**
  - `HardKey`-Modus (direkte Übersetzung aller `idrive_hmi.Key`-Events) und `VirtualCursor`-Modus (strict auf `0..1279 × 0..479` geklemmter Cursor für touch-lose iDrive-4-Bedienung).
- **`carlife_session.blood`:**
  - `CarLifeReceiver`: 1280×480-Handshake, H.264-Video- und LE-i16-PCM-Audio-Weiterleitung an `core.Session`, Input-Rückkanal auf Spur 6.
  - Sofortiges `GoToBackground` + `VideoEncoderPause` bei `PDC`/`Reverse`/`Warning`/`MENU`; sicheres Landen in `Backgrounded`, falls ein OEM-Override schon während des Handshakes eintrifft; `GoToForeground` + `VideoEncoderStart` erst nach erneutem `BackLong`.

## Capabilities
- `caps: [.Net]`, `test_caps: [.Net]` (Capability-Obergrenze für die Abhängigkeit `transport`; die Protokolllogik in `carlife_wire.blood`, `input_mapper.blood` und `carlife_session.blood` nutzt selbst nur den `transport.Link`-Service und kein direktes `std.sys.Net`).

## Noch offen
- Reiner Labortest / Feldtest am Laptop mit dem echten **Xiaomi 18 Pro Max (China-ROM)** (Build-Nummer in `docs/ZIELKLAERUNG.md` nachtragen).
- **M3b – ICCOA CarLink:** BLE/BT Discovery → Wi-Fi Direct / AP Session-Aufbau.
