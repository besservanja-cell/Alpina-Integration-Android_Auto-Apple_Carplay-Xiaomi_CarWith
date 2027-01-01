# Protokollspezifikation: Xiaomi CarWith (`com.miui.carlink`) – Priorität 1

> **Status:** Spezifikation für Meilenstein **M3** (`packages/proto_carwith`).
> **Beleglage:** Screenshot des Nutzergeräts (Xiaomi 18 Pro Max, China-ROM): [`docs/evidence/xiaomi_carwith_settings.jpg`](../evidence/xiaomi_carwith_settings.jpg).

## 1. Was durch den Screenshot direkt belegt ist

Im Einstellungsbildschirm von **CarWith** (`com.miui.carlink`) sind auf dem Gerät des Nutzers ausdrücklich sichtbar:
- **„Verbinden und benachrichtigen“** (aktiviert) – Grundschalter für Fahrzeugverbindung und Benachrichtigungen.
- **„Über CarLife verbinden“** – Direkter Hinweis auf **Baidu CarLife** als unterstützten Verbindungsweg neben nativem CarWith.
- **„EasyConnection“** – Weiterer unterstützter Spiegelungs-/Verbindungspfad (optionaler Zweig, nicht Prio 1).
- **„Unterstützte Modelle“** – Fahrzeugliste auf Telefonseite.

Nicht belegt (noch offen in [`docs/ZIELKLAERUNG.md`](../ZIELKLAERUNG.md)):
- Vollständige **HyperOS-Buildnummer** des Geräts.
- Ob ein lokaler Empfänger erfolgreich mit genau diesem Build verbunden wurde (ein Menüpunkt allein ist kein Verbindungstest).

## 2. Zwei Protokollpfade sauber trennen

| Pfad | Modul im Plan | Transport | Rolle |
| --- | --- | --- | --- |
| **Baidu CarLife** | M3a (`proto_carwith` – CarLife-Submodul) | USB / TCP (evtl. lokal/Wi-Fi) | Einstiegspfad mit klarer Sichtbarkeit im Screenshot („Über CarLife verbinden“). Gut für ersten reproduzierbaren Host-Test gegen `nbt_sim`. |
| **ICCOA CarLink** | M3b (`proto_carwith` – ICCOA-Submodul) | **BLE/BT Discovery → Wi-Fi Direct / AP** | Natives kabelloses Protokoll von Xiaomi CarWith (sowie OPPO Car+ / vivo Jovi InCar). |

> **Wichtig:** Android Auto, Baidu CarLife, EasyConnection und ICCOA CarLink sind **unterschiedliche Protokolle** und dürfen im Code und in der Dokumentation nicht vermischt werden (vgl. `docs/research/perplexity_alpina_b3_nbt_xiaomi/04_XIAOMI_CHINA_ROM_DER_ENTSCHEIDENDE_PUNKT.md`).

## 3. Transport-Ablauf (Bluetooth vs. WLAN vs. USB)

- **USB (M3a Baseline):**
  1. Kabelverbindung zum Host (`nbt_sim`) bzw. später zum NBT-USB-Port.
  2. Handshake über USB-Datenkanal / TCP-Forwarding.
  3. CarLife-Kanalaufbau: Control, Video (H.264), Media-Audio, TTS/Nav-Audio, Mic, Input-Rückkanal.
- **Wireless (M3b):**
  1. **Bluetooth / BLE** übernimmt ausschließlich Discovery, Pairing und den sicheren Handover (WLAN-Parameter / Session-ID).
  2. **Wi-Fi Direct / 5-GHz-WLAN-AP** übernimmt den eigentlichen Datenstrom (Video, Audio, Input) – reines Bluetooth reicht physikalisch nicht für flüssiges Videostreaming.
  3. Bei fehlendem oder abgebrochenem WLAN-Handover erfolgt ein sauberer Abbruch/Fallback nach `Idle` mit lesbarer Fehlermeldung.

## 4. iDrive-4-Bedienkonzept (Drehregler statt Touchscreen!)

Das Original-NBT im Alpina B3 (2013) besitzt **keinen Touchscreen**. Da CarWith/CarLife primär auf Touch-Displays ausgelegt ist, muss `packages/idrive_hmi` die Eingaben sauber übersetzen:
- **Drehen (links/rechts):** Fokus-/Element-Navigation oder D-Pad-Steuerung (bzw. Cursor-Modus als Fallback).
- **Drücken:** Auswahl / Tap auf aktives Fokus-Element.
- **Kippen (4-Wege):** Richtungsnavigation / Wechsel zwischen App-Leiste, Karte und Medien.
- **`BACK` kurz:** Zurück innerhalb von CarWith; **`BACK` lang:** Wechsel in die Projektion (je nach finaler Tastenbelegung).
- **`MENU`:** Sofortige Rückkehr ins Original-BMW-iDrive.
- **`PDC` / Rückwärtsgang:** Zwingender sofortiger Vorrang der Fahrzeuganzeige (unveränderbare Sicherheitsregel).

## 5. Bekannte Open-Source-Referenzen & direkt im Quellcode belegte Details

### Baidu CarLife 4.0 (`wangxso/mcarplay`: `tools/carlife_probe.py`, `CarLifeProtocol.kt`, `CarWithVideoNegotiation.kt`)
- **Ports:** `7240` (Cmd), `8240` (Video H.264), `9240` (Media), `9241` (TTS), `9242` (Voice), `9340` (Touch), `9440` (Data).
- **Framing (Big-Endian):**
  - Control/Touch (8 Byte, `>HHI`): `[0..2] u16 len (max 65535)`, `[2..4] u16 reserved (0)`, `[4..8] u32 msg_type`.
  - Media/Video (12 Byte, `>III`): **`[0..4] u32 len (max 2,000,000)`**, **`[4..8] u32 timestamp_ms`**, **`[8..12] u32 msg_type`**.
- **ADB-Start-Activity (Xiaomi CarWith):** `com.miui.carlink/.castfwk.usb.CarlifeAdbActivity`.
- **Exakte Message-IDs (Hex):**
  - Control: `0x18001` `HU_PROTOCOL_VERSION` (Init-Body `\x08\x04\x10\x01`), `0x10002` `MD_PROTOCOL_MATCH`, `0x18003` `HU_INFO`, `0x10004` `MD_INFO`, `0x10051` `MD_FEATURE_REQUEST`, `0x18052` `HU_FEATURE_RESPONSE` (bei exakter Geometrie inkl. `DISABLE_RESOLUTION_OPTION=1`), `0x18007` `VIDEO_ENCODER_INIT` (Protobuf Felder `1=width, 2=height, 3=fps`), `0x10008` `VIDEO_ENCODER_INIT_DONE`, `0x18009` `VIDEO_ENCODER_START`, `0x1800A` `VIDEO_ENCODER_PAUSE`, `0x18025` `HU_GO_TO_FOREGROUND`, `0x18026` `HU_GO_TO_BACKGROUND`, `0x18027` `HU_STATISTICS`, `0x18048/0x10049/0x1804A/0x1004B/0x1804C` Auth, `0x1006A/0x1806B/0x1006C/0x1806D/0x1006E` AES-Setup (hier nicht rekonstruiert).
  - Media/Audio: `0x20001` `VIDEO_FRAME`, `0x20002` `VIDEO_HEARTBEAT`, `0x30001` `MEDIA_INIT`, `0x30006` `MEDIA_DATA`, `0x40001` `NAVI_TTS_INIT`, `0x40003` `NAVI_TTS_DATA`, `0x50003` `VR_AUDIO_DATA`.
  - Input: `0x68002` (`425986`) `TOUCH_DOWN`, `0x68003` (`425987`) `TOUCH_UP`, `0x68004` (`425988`) `TOUCH_MOVE`, `0x68008` `TOUCH_CAR_HARD_KEY_CODE`.
- **Native CarLife-HardKey-Codes (iDrive 4):** `6` Knob CW (`NextFocus`), `7` Knob CCW (`PreviousFocus`), `14` Back, `15` Seek-, `16` Seek+, `20` OK (`Select`), `21–24` Left/Right/Up/Down, `31` Media, `33` VR/Voice (`34`/`35` als Platzhalter).

### ICCOA CarLink (`113324561/iccoa-carplay-sink/docs/iccoa-protocol-notes.md`)
- Statische Analyse zeigt: **ICCOA CarLink basiert auf Miracast / Wi-Fi Display (WFD) über Wi-Fi Direct (P2P)** – keine mDNS-Discovery, sondern WFD Information Element (IE) in P2P-Probe-Frames.
- RTSP M1–M7 mit `Transport: RTP/AVP/%s;unicast;client_port=...;server_port=...`, **UIBC** für Touch/Key-Rückkanal und ICCOA-/OSC-Erweiterungsparametern (`iccoa_support_fusion`, `iccoa_support_hevc`, `iccoaFusionResolutions`, `osc_display_mode`, `osc_rotates_with_content`, `osc_audio_encrypt*`, `wfd_car_display_mode`, `wfd_videosize_capability`).
- Hinweis zu `PiggyBackBayonet/MiAuto`: Proprietäres `icar-sdk.dex` fehlt im Repo und unterstützt kein 32-bit-x86 → **Baidu CarLife 4.0** bleibt der primäre offene Pfad für `HU_NBT` (QNX 6.5 x86).

### `OneAboveAll1964/ft-app` & Android AOA 1.0/2.0
- `ft-app` (`docs/wireless-connection.md`): RFCOMM-Bootstrap `0x00100001..0x00108009`, Wi-Fi-Direct UDP `7999` / `8999`.
- **Android AOA:** Control-Requests `51` (Version), `52` (Strings `0..5`), `53` (Start); VID `0x18D1`, PIDs `0x2D00–0x2D05`.
- Linux-USB-Vortest: [`scripts/carwith_adb_forward.sh`](../../scripts/carwith_adb_forward.sh) (`adb forward` für `7240 8240 9240 9241 9242 9340 9440`).

## 6. Offene Fragen vor Abschluss von M3

- **Belegt:** HyperOS-Build **`4.0.36.0.XEOCNXM.D02`** (China-ROM `CNXM`, Systemsprache Deutsch), CarLife-4.0-Header/IDs/Key-Codes (oben).
- **Offen:** Konkreter Handshake-/Codec-Test (1280×480 @ 30/60 fps) mit dem echten Xiaomi 18 Pro Max gegen den Laptop (`scripts/carwith_adb_forward.sh`), P2P-Gruppenrollen & IE-Details von ICCOA CarLink auf Xiaomi HyperOS, sowie Mikrofon-Uplink.
