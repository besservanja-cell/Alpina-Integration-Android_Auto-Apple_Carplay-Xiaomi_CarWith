# Protokollspezifikation: Android Auto (AAP) – Priorität 2

> **Status:** Spezifikation für Meilenstein **M4** (`packages/proto_android_auto`).
> **Relevanz:** Für klassische Android-Smartphones mit nativem Android Auto (und für etwaige Xiaomi-Builds, falls Android Auto darauf nachweislich funktioniert – beim China-ROM-Gerät des Nutzers laut aktueller Beleglage nicht der Hauptweg).

## 1. Transport-Varianten

- **USB (AOA – Android Open Accessory):**
  - Zuverlässige Baseline ohne zusätzliche Funkhardware auf Original-NBT.
  - Discovery und Wechsel in den Accessory-Modus, danach AAP-Datenkanal über USB-Bulk-Transfers.
- **Wireless (BT/BLE → Wi-Fi):**
  - Bluetooth/RFCOMM dient ausschließlich für Discovery, Initial-Pairing und Übermittlung der WLAN-Verbindungsdaten.
  - Video, Audio und Input laufen über **5-GHz-WLAN** (Wi-Fi AP / Direct).

## 2. Kanal-Multiplexing (AAP-Grundprinzip)

Das Android Auto Protocol multiplext typischerweise mehrere logische Kanäle über eine verschlüsselte Session:
- **Control / Service Discovery:** Versionsaushandlung, unterstützte Auflösungen (Ziel: **1280×480**), Codec, Eingabefähigkeiten.
- **Video:** H.264-Stream (Anpassung an NBT-Displayverhältnis und Hardware-Decoder in Phase B).
- **Audio:** Getrennte Streams für Medien, Navigation/Ansagen und Systemtöne.
- **Microphone:** Sprachassistent und Telefonie.
- **Input:** Native Unterstützung für **Rotary-/Drehregler-Events** und Lenkradtasten (deutlich direkter als bei rein Touch-orientierten Protokollen).
- **Sensor / Status:** Nachtmodus, Fahrstatus/Gang (für `PDC`/Rückwärtsgang und Bedienbeschränkungen).

## 3. Sicherheits- & Krypto-Hinweis

- AAP nutzt in realen Sitzungen eine TLS-Sicherung zwischen Telefon und Headunit.
- In **Phase A (Blood)** dürfen Bloods eigene `std.crypto`/`pkg/tls`-Bibliotheken **nicht** als produktionssicher eingestuft werden (siehe [`docs/BLOOD_TOOLCHAIN.md`](../BLOOD_TOOLCHAIN.md)).
- Für reale Fahrzeugtests in **Phase B** sind auditierte Systembibliotheken (z. B. im C/C++-QNX-Zielstack) heranzuziehen.

## 4. Referenzen für Original-NBT (Phase B)

- `valinet/nbt-aacp` – Weiterentwickelter Fork für Original-NBT (QNX 6.5 x86): native Video-/Audio-/iDrive- und Kombiinstrument-Integration.
- `JayJay3071/nbt-android-auto` – Ursprüngliches öffentliches NBT-Projekt (baut laut Projektbeschreibung inzwischen auf `valinet/nbt-aacp` auf).

*(Wichtig: Bei der Analyse dieser Projekte in M7 stets den genauen Commit/Release dokumentieren und Anleitungen verschiedener Forks nicht vermischen.)*
