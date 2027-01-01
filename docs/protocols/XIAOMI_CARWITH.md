# Protokollspezifikation: Xiaomi CarWith (`com.miui.carlink`) – Priorität 1

> Diese Arbeitsgrundlage für **M3** dokumentiert den implementierten Ausschnitt aus öffentlichen Referenzen. Die Interoperabilität mit dem konkreten Xiaomi ist noch offen.
> **Beleglage:** Screenshot des Nutzergeräts (Xiaomi 18 Pro Max, China-ROM): [`docs/evidence/xiaomi_carwith_settings.jpg`](../evidence/xiaomi_carwith_settings.jpg).

## 1. Was durch den Screenshot direkt belegt ist

Im Einstellungsbildschirm von **CarWith** (`com.miui.carlink`) sind auf dem Gerät des Nutzers ausdrücklich sichtbar:
- **„Verbinden und benachrichtigen“** (aktiviert) – Grundschalter für Fahrzeugverbindung und Benachrichtigungen.
- **„Über CarLife verbinden“** – Direkter Hinweis auf **Baidu CarLife** als unterstützten Verbindungsweg neben nativem CarWith.
- **„EasyConnection“** – Weiterer unterstützter Spiegelungs-/Verbindungspfad (optionaler Zweig, nicht Prio 1).
- **„Unterstützte Modelle“** – Fahrzeugliste auf Telefonseite.

Inzwischen ist auch HyperOS `4.0.36.0.XEOCNXM.D02` [belegt](../ZIELKLAERUNG.md). Eine erfolgreiche Verbindung zu diesem Build steht aus.

## 2. Zwei Protokollpfade sauber trennen

| Pfad | Modul im Plan | Transport | Rolle |
| --- | --- | --- | --- |
| **Baidu CarLife** | M3a (`proto_carwith` – CarLife-Submodul) | USB / TCP (evtl. lokal/Wi-Fi) | Einstiegspfad mit klarer Sichtbarkeit im Screenshot („Über CarLife verbinden“). Der erste Laptop-Test verwendet die [TCP-Probe](../../scripts/README.md). |
| **ICCOA CarLink** | M3b (`proto_carwith` – ICCOA-Submodul) | **BLE/BT Discovery → Wi-Fi Direct / AP** | Vorgesehener Funkpfad. Bisher im Labor als synthetischer Protokollablauf modelliert. |

> **Wichtig:** Android Auto, Baidu CarLife, EasyConnection und ICCOA CarLink sind **unterschiedliche Protokolle** und dürfen im Code und in der Dokumentation nicht vermischt werden (vgl. `docs/research/perplexity_alpina_b3_nbt_xiaomi/04_XIAOMI_CHINA_ROM_DER_ENTSCHEIDENDE_PUNKT.md`).

## 3. Transport-Ablauf (Bluetooth vs. WLAN vs. USB)

- **USB (M3a Baseline):**
  1. Kabelverbindung zum Laptop mit autorisierter ADB-Freigabe. Der Host-Simulator `nbt_sim` läuft separat und offline.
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
- **`PDC` / Rückwärtsgang / Warnung** – Zwingender sofortiger Vorrang der Fahrzeuganzeige (unveränderbare Sicherheitsregel).

## 5. Bekannte Open-Source-Referenzen & direkt im Quellcode belegte Details

### Arbeitsprofil für Baidu CarLife 4.0

Verglichen wurden [Header und IDs in mcarplay](https://github.com/wangxso/mcarplay/blob/d51d489e537df080df4a956f61b88b30db6644a3/app/src/main/java/com/mcarplay/app/carlife/CarLifeProtocol.kt), [Status- und Tastencodes in CarLife-Android-Vehicle](https://github.com/674809/carlife/blob/f9522db31a5244b89a2f3f555b2e0ad882b48674/CarLife-Android-Vehicle/src/com/baidu/carlifevehicle/CommonParams.java) und die [Protobuf-Schemata von openlife-rs](https://github.com/kuailezhiyuan/openlife-rs/tree/cc4e82cb9f68118dc757e29fcae018cc4898eb24/crates/openlife-proto/proto). Die Grenzwerte und die strikte Reihenfolge unten sind die Regeln unseres Empfängers. Eine verbindliche Xiaomi-Spezifikation liegt uns nicht vor.

- **Ports:** `7240` (Cmd), `8240` (Video H.264), `9240` (Media), `9241` (TTS), `9242` (Voice), `9340` (Touch), `9440` (Data).
- **Framing (Big-Endian):**
  - Control/Touch (8 Byte, `>HHI`): `[0..2] u16 len (max 65535)`, `[2..4] u16 reserved (0)`, `[4..8] u32 msg_type`.
  - Media/Video (12 Byte, `>III`): **`[0..4] u32 len (max 2,000,000)`**, **`[4..8] u32 timestamp_ms`**, **`[8..12] u32 msg_type`**.
- Die USB-Weiterleitung startet keine Activity. Der Nutzer wählt den Verbindungsweg am Telefon selbst.
- Die Referenzen verwenden folgende Nachrichten-IDs in Hex.
  - Control: `0x18001` `HU_PROTOCOL_VERSION` (Init-Body `\x08\x04\x10\x01`), `0x10002` `MD_PROTOCOL_MATCH`, `0x18003` `HU_INFO`, `0x10004` `MD_INFO`, `0x10051` `MD_FEATURE_REQUEST`, `0x18052` `HU_FEATURE_RESPONSE` (bei exakter Geometrie inkl. `DISABLE_RESOLUTION_OPTION=1`), `0x18007` `VIDEO_ENCODER_INIT` (Protobuf Felder `1=width, 2=height, 3=fps`), `0x10008` `VIDEO_ENCODER_INIT_DONE`, `0x18009` `VIDEO_ENCODER_START`, `0x1800A` `VIDEO_ENCODER_PAUSE`, `0x18025` `HU_GO_TO_FOREGROUND`, `0x18026` `HU_GO_TO_BACKGROUND`, `0x18027` `HU_STATISTICS`, `0x18048/0x10049/0x1804A/0x1004B/0x1804C` Auth, `0x1006A/0x1806B/0x1006C/0x1806D/0x1006E` AES-Setup (hier nicht rekonstruiert).
  - Media/Audio: `0x20001` `VIDEO_FRAME`, `0x20002` `VIDEO_HEARTBEAT`, `0x30001` `MEDIA_INIT`, `0x30006` `MEDIA_DATA`, `0x40001` `NAVI_TTS_INIT`, `0x40003` `NAVI_TTS_DATA`, `0x50003` `VR_AUDIO_DATA` zum Empfänger, `0x58001` für Mikrofon zum Telefon. Die Mikrofonaufnahme ist offen.
  - Input: `0x68002` (`425986`) `TOUCH_DOWN`, `0x68003` (`425987`) `TOUCH_UP`, `0x68004` (`425988`) `TOUCH_MOVE`, `0x68008` `TOUCH_CAR_HARD_KEY_CODE`.
- **Native CarLife-HardKey-Codes (iDrive 4):** `6` Knob CW (`NextFocus`), `7` Knob CCW (`PreviousFocus`), `14` Back, `15` Seek-, `16` Seek+, `20` OK (`Select`), `21–24` Left/Right/Up/Down, `31` Media, `33` VR/Voice, `11` Navigation und `29` Telefon.

### Ablauf und Abbruchbedingungen

1. Die HU sendet `HU_PROTOCOL_VERSION` mit `08 04 10 01`. `MD_PROTOCOL_MATCH` enthält in Feld 1 den Status `1` für Zustimmung oder `2` für Ablehnung. Eine zurückgesendete Versionsnummer gilt als Fehler.
2. Ab bestätigter Version sendet die HU im Sekundenabstand ein Video-Heartbeat. Das Zeitfeld enthält hier Unix-Sekunden. Für die Fristen gilt die monotone Uhr. Nach anonymen HU-Statistiken akzeptiert der Empfänger je einmal `MD_INFO` und `MD_FEATURE_REQUEST` in beliebiger Reihenfolge. Er antwortet mit HU-Informationen und `DISABLE_RESOLUTION_OPTION=1`. Die Protobuf-Decoder prüfen u. a. Feldnummern, Größen, UTF-8, Duplikate und die Anzahl der Features.
3. Erst danach fordert die HU 1280×480 bei 60 fps an. Die Bestätigung darf bei gleicher Geometrie 30 oder 60 fps melden. Erst jetzt ist ein Encoderstart zulässig. Der Blood-Empfänger berücksichtigt vorher den OEM-Vorrang. Ein erneuter Vordergrundwunsch des Telefons reicht nie zur Freigabe.
4. **Schutzanforderungen beenden den Versuch.** Bei erkanntem Authentifizierungs- oder Schlüsselaustausch, AES-Setup oder gefordertem `CONTENT_ENCRYPTION` bleibt die Verbindung gesperrt. Die Probe bietet keine Schlüssel, Entschlüsselung oder Abschwächung der Anforderungen an. Ein solches Ergebnis ist beim realen Gerät möglich.
5. Die C++98-Probe öffnet nur Cmd und Video. Erfolg erfordert nach dem Handshake einen plausiblen Annex-B-Videoblock mit IDR-NAL. Das belegt weder die Decodierbarkeit noch die Ausgabe eines Bildes. Die sechs Spuren des Blood-Empfängers werden separat mit Testdaten geprüft. Der Datenport `9440` wird nur weitergeleitet.

### ICCOA CarLink (`113324561/iccoa-carplay-sink/docs/iccoa-protocol-notes.md`)
Die folgenden Beobachtungen stammen aus der Referenz. Unser synthetisches `IC`-Framing testet die Zustandsmaschine. Für echte Geräte fehlen insbesondere WFD, RTSP, RTP und UIBC.

- Der dort beschriebene Funkpfad nutzt **Miracast / Wi-Fi Display (WFD) über Wi-Fi Direct (P2P)** mit WFD Information Element (IE) in P2P-Probe-Frames.
- RTSP M1–M7 mit `Transport: RTP/AVP/%s;unicast;client_port=...;server_port=...`, **UIBC** für Touch/Key-Rückkanal und ICCOA-/OSC-Erweiterungsparametern (`iccoa_support_fusion`, `iccoa_support_hevc`, `iccoaFusionResolutions`, `osc_display_mode`, `osc_rotates_with_content`, `osc_audio_encrypt*`, `wfd_car_display_mode`, `wfd_videosize_capability`).
- Hinweis zu `PiggyBackBayonet/MiAuto`: Proprietäres `icar-sdk.dex` fehlt im Repo und unterstützt kein 32-bit-x86 → **Baidu CarLife 4.0** bleibt der primäre offene Pfad für `HU_NBT` (QNX 6.5 x86).

### `OneAboveAll1964/ft-app` & Android AOA 1.0/2.0
- `ft-app` (`docs/wireless-connection.md`): RFCOMM-Bootstrap `0x00100001..0x00108009`, Wi-Fi-Direct UDP `7999` / `8999`.
- **Android AOA:** Control-Requests `51` (Version), `52` (Strings `0..5`), `53` (Start); VID `0x18D1`, PIDs `0x2D00–0x2D05`.
- Linux-USB-Vortest: [`scripts/carwith_adb_forward.sh`](../../scripts/carwith_adb_forward.sh) (`adb forward` für `7240 8240 9240 9241 9242 9340 9440`).

## 6. Offene Fragen vor Abschluss von M3

- **Belegt:** HyperOS-Build **`4.0.36.0.XEOCNXM.D02`** (China-ROM `CNXM`, Systemsprache Deutsch), öffentliche Referenzwerte für Header, IDs und Tasten (oben).
- **Offen:** Konkreter Handshake-/Codec-Test (1280×480 @ 30/60 fps) mit dem echten Xiaomi 18 Pro Max gegen den Laptop (`scripts/carwith_adb_forward.sh`), P2P-Gruppenrollen & IE-Details von ICCOA CarLink auf Xiaomi HyperOS, sowie Mikrofon-Uplink.
