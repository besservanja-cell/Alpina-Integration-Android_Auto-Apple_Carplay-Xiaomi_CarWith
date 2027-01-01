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

## 5. Bekannte Open-Source-Referenzen (nur zur Konzeptanalyse)

Bei der Recherche identifizierte Projekte (Lizenzbedingungen vor etwaiger Wiederverwendung immer prüfen; hier dienen sie nur als Protokoll-Orientierung):
- `PiggyBackBayonet/MiAuto` – Car-seitiger ICCOA-CarLink-Empfänger (für Android-Headunits, Konzeptreferenz für Discovery & Session-Aufbau).
- `wangxso/mcarplay` – Nutzt CarWith-Video/-Audio über lokale CarLife-Kanäle (bestätigt die technische Relevanz von CarLife als CarWith-Quelle).
- `OneAboveAll1964/ft-app` – Baidu-CarLife-/experimentelle ICCOA-CarLink-Verbindung.

*(Hinweis: Keines dieser Projekte ist ein fertiger BMW-NBT-QNX-6.5-Empfänger. Die Portierung und iDrive-4-Anpassung ist genau die Eigenleistung dieses Projekts.)*

## 6. Offene Fragen vor Abschluss von M3

- Exakte HyperOS-Buildnummer des Xiaomi 18 Pro Max.
- Konkreter Handshake-/Codec-Parameter-Test (1280×480 @ 30/60 fps) gegen `nbt_sim` am Laptop.
- Prüfung, ob Audio im CarLife-/CarLink-Modus besser über den Datenstream oder über paralleles BT-Audio (HFP/A2DP) auf dem 2013er NBT läuft.
