# Protokollspezifikation: Apple CarPlay – Priorität 3

> **Status:** Spezifikation für Meilenstein **M5** (`packages/proto_carplay`).
> **Relevanz:** Ergänzende Integration für iPhones neben dem Hauptziel Xiaomi CarWith (Prio 1) und Android Auto (Prio 2).

## 1. Protokoll-Architektur (Überblick)

Apple CarPlay trennt Discovery/Steuerung und Medienprojektion:
- **Steuer- und Identifikationsschicht (iAP2):** Aushandlung von Geräteeigenschaften, Display-Geometrie (Ziel: **1280×480**), Eingabegeräten (iDrive-Drehregler/Tasten), Mikrofon und Audio-Rollen.
- **Medien- & Projektionsschicht (AirPlay / CarPlay-Stream):** H.264-Video, Audio-Kanäle (Medien, Navigation, Telefonie/Siri), Latenz- und Timing-Steuerung sowie Eingabe-Rückkanal.

## 2. Transport-Varianten

- **USB:** Zuverlässiger Baseline-Betrieb ohne zusätzliche WLAN-Hardware am NBT.
- **Wireless:**
  - **Bluetooth / BLE** übernimmt Initial-Pairing und Handover.
  - **Wi-Fi (typ. 5 GHz)** transportiert Video, Audio und Steuerung.

## 3. Wichtige Grenzen: Authentifizierung & MFi

- Apple CarPlay verlangt für offizielle Implementierungen **MFi-Authentifizierung** (Hardware-Coprozessor bzw. lizenzierte Zertifikatskette).
- **Klare Projektregel:** Dieses Repository enthält und extrahiert **keine** proprietären Schlüssel, geleakten Zertifikate oder Umgehungen von Apple-Schutzmechanismen.
- In **Phase A (M5)** werden daher in Blood ausschließlich die **sauberen Architektur-Schnittstellen, Session-/Framing-Mocks und Integrationstests** gegen `nbt_sim` umgesetzt.
- In **Phase B (M7/M8)** wird im Rahmen der Referenzanalyse von `valinet/nbt-aacp` dokumentiert, welche Voraussetzungen für einen legitimen, stabilen Betrieb auf Original-NBT gelten (z. B. USB vs. Wireless-Bridge-Board und Audio-/Mikrofonpfad).

## 4. iDrive-4-Integration

- CarPlay unterstützt von Haus aus Drehregler-Fokusnavigation (Knob-Support) – passend zum BMW iDrive 4 Controller ohne Touchscreen.
- Unveränderbare Sicherheitsregel bleibt auch hier: **`MENU`** führt sofort ins BMW-iDrive zurück, **`PDC` / Rückwärtsgang** übersteuert die Projektion unverzüglich.
