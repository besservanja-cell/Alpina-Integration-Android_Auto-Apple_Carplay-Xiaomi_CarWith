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

## 5. Bekannte Open-Source-Referenzen & belegte Primärdetails

Bei der Recherche identifizierte Projekte (Lizenzbedingungen vor etwaiger Wiederverwendung immer prüfen; hier dienen sie nur als Protokoll-Orientierung):
- `wangxso/mcarplay` – Android-App (Smartphone-Seite), empfängt CarWith über lokale CarLife-Kanäle und reicht sie an Wireless-CarPlay weiter. **Kein** fertiger Linux- oder QNX-Empfänger; Mikrofon/Anruf-Uplink ausdrücklich nicht enthalten.
  - **(a) Belegte lokale CarLife-TCP-Ports:** `7240` (Cmd, 8-Byte-Kommandoframe), `8240` (Video H.264, 1280×720-Test belegt), `9240` (Media-Audio), `9241` (TTS-Audio), `9242` (Voice-Kanal), `9340` (Touch/Input-Test belegt), `9440` (7. Kanal, Funktion nicht belegt).
- `PiggyBackBayonet/MiAuto` – Car-seitige Android-Hülle für ICCOA CarLink. **Wichtig:** Das eigentliche `app/libs/icar-sdk.dex` fehlt im Repository (nur Compile-Stubs), und **32-bit-x86-Headunits** können das SDK nicht ausführen. Daher ist **Baidu CarLife** der primäre offene Pfad für `HU_NBT` (QNX 6.5 x86).
- `OneAboveAll1964/ft-app` – Smartphone-Seite von Baidu CarLife (ICCOA experimentell). `docs/wireless-connection.md` dokumentiert folgenden RFCOMM-Bootstrap (FT-Interpretation, nicht normativ):
  - `0x00100001` `MD_WIRELESS_INFO_REQUEST` (Telefon → HU)
  - `0x00108002` `HU_WIRELESS_INFO` (HU → Telefon)
  - `0x00100004` `MD_TARGET_INFO_REQUEST` (Telefon → HU)
  - `0x00108005` `HU_TARGET_INFO` (HU → Telefon)
  - `0x00100006` `HU_IP_REQUEST` (HU → Telefon)
  - `0x00100007` `MD_WIFI_IP` (Telefon → HU)
  - `0x00108009` `HU_STATUS` (HU → Telefon)
  - Nach Wi-Fi-Direct: Discovery auf UDP `7999`, Hello an Group Owner auf UDP `8999`.
- **Android AOA 1.0/2.0 (Transportstandard belegt, CarWith-Auswahlstrings nicht):**
  - Control-Requests: `51` (Protokollversion, LE u16), `52` (Strings `0..5`, NUL-terminiertes UTF-8), `53` (Start Accessory).
  - Google-VID `0x18D1`, PIDs `0x2D00` (Accessory), `0x2D01` (Accessory + ADB), `0x2D02–0x2D05` (AOA 2.0 + Audio).
  - Für Linux-USB-Vortests steht [`scripts/carwith_adb_forward.sh`](../../scripts/carwith_adb_forward.sh) (`adb forward` für `7240 8240 9240 9241 9242 9340 9440`) bereit – dies ist ein Transport-Test, keine fertige Projektion.

*(Hinweis: Keines dieser Projekte ist ein fertiger BMW-NBT-QNX-6.5-Empfänger. Die Portierung und iDrive-4-Anpassung ist genau die Eigenleistung dieses Projekts.)*

## 6. Offene Fragen vor Abschluss von M3

- **Belegt:** HyperOS-Build **`4.0.36.0.XEOCNXM.D02`** (China-ROM `CNXM`, Systemsprache Deutsch).
- **Nicht belegt:** Vollständige Bytebelegung/Endianness/Magic des 8-Byte-CarLife-Headers auf HyperOS 4, aktuelle `.proto`-Definitionen inkl. Xiaomi-Erweiterungen, Mikrofon-Uplink, konkrete AOA-Strings für CarWith sowie ICCOA-GATT-UUIDs / Advertisement-Bytes / Pairing-Formate (wegen fehlendem `icar-sdk.dex` in `MiAuto`).
- Konkreter Handshake-/Codec-Parameter-Test (1280×480 @ 30/60 fps) gegen `nbt_sim` am Laptop via `scripts/carwith_adb_forward.sh`.
- Prüfung, ob Audio im CarLife-/CarLink-Modus besser über den Datenstream oder über paralleles BT-Audio (HFP/A2DP) auf dem 2013er NBT läuft.
