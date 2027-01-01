# `packages/proto_carwith` – Priorität 1

Empfänger-Modul für **Xiaomi CarWith (`com.miui.carlink`)** in Phase A (**Blood**).
Spezifikation: [`docs/protocols/XIAOMI_CARWITH.md`](../../docs/protocols/XIAOMI_CARWITH.md).

## Umgesetzt in M3a (Baidu CarLife – USB / Forwarded TCP)
- **`carlife_wire.blood`:**
  - 6 logische Kanäle (`Cmd`, `Video`, `MediaAudio`, `TtsAudio`, `Mic`, `Touch`) auf 1-basierten Transportspuren (Ports `7240`, `8240`, `9240`, `9241`, `9242`, `9340` laut `wangxso/mcarplay`; ein 7. Kanal `9440` ist dort ebenfalls gelistet, seine Funktion aber noch nicht belegt).
  - Streng begrenztes Framing (Control 8-Byte-BE-Header max. 64 KiB, Media 12-Byte-BE-Header max. 2 MiB), Streaming-`ChannelDecoder` für beliebige TCP-Splits und zusammengefasste Frames.
  - `FeatureConfig` auf Basis von **`std.SecureMap<str, str>`** (SipHash-1-3) gegen HashDoS bei untrusted Netzwerkdaten.
- **`input_mapper.blood`:**
  - `HardKey`-Modus (direkte Übersetzung aller `idrive_hmi.Key`-Events) und `VirtualCursor`-Modus (strict auf `0..1279 × 0..479` geklemmter Cursor für touch-lose iDrive-4-Bedienung).
- **`carlife_pb.blood` & `carlife_pb_tests.blood`:**
  - Abhängigkeitsfreier Protobuf-Wire-Encoder/-Decoder für Baidu CarLife 4.0 (LEB128-Varint mit Overflow-/Truncated-Prüfung, `ProtocolVersion`, `VideoFormat`, `TouchPoint`, `CarHardKey`, `DeviceInfo` mit Feldern `4`/`14`/`20`, `PbFeatureMap` auf Basis von `std.SecureMap<str, u32>`).
  - Golden-Vector-Test (`[0x08, 0x04, 0x10, 0x01]` für `4.1`), Round-Trips, `DISABLE_RESOLUTION_OPTION=1` sowie Zurückweisung fehlerhafter Varints/Auflösungen.
- **`carlife_session.blood`:**
  - `CarLifeReceiver`: 1280×480-Handshake, H.264-Video- und LE-i16-PCM-Audio-Weiterleitung an `core.Session`, Input-Rückkanal auf Spur 6.
  - Sofortiges `GoToBackground` + `VideoEncoderPause` bei `PDC`/`Reverse`/`Warning`/`MENU`; sicheres Landen in `Backgrounded`, falls ein OEM-Override schon während des Handshakes eintrifft; `GoToForeground` + `VideoEncoderStart` erst nach erneutem `BackLong`.

## Umgesetzt in M3b (ICCOA CarLink – BLE/BT Discovery → Wi-Fi)
- **`iccoa_wire.blood`:**
  - 12-Byte-BE-Framing (`magic=0x4943`, `version=1`, `flags`, `msg_type`, `reserved=0`, `payload_len`), Streaming-`IccoaDecoder` für Splits & coalesced Frames.
  - `IccoaCapabilities` auf Basis von **`std.SecureMap<str, str>`** (SipHash-1-3) gegen HashDoS.
  - Auth-Session-ID-, Media-Zeitstempel- und Input-Helfer (`encode_iccoa_input` teilt `CarLifeInput` aus `input_mapper.blood`).
- **`iccoa_session.blood`:**
  - `IccoaReceiver`: BLE/BT-Discovery (`BleDiscovery`), strikte Validierung der `WifiHandover`-Parameter, `WifiAp`-Aktivierung und Wechsel in `transport.Link` (`Mode.WifiTcp`, Spur 1).
  - Nutzt die gemeinsamen Video-/Audio-/Input-Pipeline-Typen aus M3a (`VideoConfig`, `AudioConfig`, `decode_pcm_i16`, `InputMode`, `Cursor`, `map_key`).
  - Sofortiges `SessionPause` bei `PDC`/`Reverse`/`Warning`/`MENU` (auch während Discovery/Handover/Handshake); `SessionResume` erst nach erneutem `BackLong`.
  - Sauberer Fallback nach `Idle` mit lesbarer Fehlermeldung (ohne Klartext-Passphrase) bei Discovery-Timeout, Handshake-Timeout, Abbruch, ungültigem Handover oder fehlendem WLAN.

> **Hinweis zu `PiggyBackBayonet/MiAuto`:** Im Repository fehlt das proprietäre `app/libs/icar-sdk.dex` (nur Compile-Stubs), und 32-bit-x86-Headunits können das SDK nicht ausführen. Deshalb bleibt **Baidu CarLife** der primäre offene Pfad für `HU_NBT` (QNX 6.5 x86).

## Capabilities
- `caps: [.Net]`, `test_caps: [.Net]` (Capability-Obergrenze für die Abhängigkeit `transport`; die Protokolllogik selbst nutzt nur `transport.Link`, `transport.BleDiscovery` und `transport.WifiAp` ohne direktes `std.sys.Net`).

## Noch offen
- Reiner Labortest / Feldtest am Laptop mit dem echten **Xiaomi 18 Pro Max (China-ROM)** (Build-Nummer in `docs/ZIELKLAERUNG.md` nachtragen).
- Reale Bluetooth-/WLAN-Host-Anbindung für den Wireless-Test.
