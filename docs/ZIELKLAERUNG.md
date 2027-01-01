# Zielklärung & Nachweis-Status

Stand: 2027-01-01. Die grundlegenden Projektentscheidungen sind getroffen; erste **M7-Hardware-/Software-Nachweise** sind eingegangen. Beide Nutzerfotos wurden wegen persönlicher Daten (Gerätename, fremdes Kennzeichen, fremder Bluetooth-Telefonname) **nicht** ins Repository übernommen – festgehalten sind nur anonymisierte Technikfakten.

## Festgelegte Entscheidungen

- **Priorität 1:** **Xiaomi 18 Pro Max (China-ROM)** über **Xiaomi CarWith** (`com.miui.carlink`).
  - Beleg: Screenshot [`docs/evidence/xiaomi_carwith_settings.jpg`](evidence/xiaomi_carwith_settings.jpg) zeigt aktiviertes „Verbinden und benachrichtigen“ sowie die Verbindungsoptionen **„Über CarLife verbinden“** (Baidu CarLife) und **„EasyConnection“**.
  - Kein natives Android Auto / Apple CarPlay auf diesem Gerät laut Nutzerangabe und Händlerdatenblatt.
- **Weitere Zielprotokolle (zurückgestellt):** **Android Auto** (**M4**) und **Apple CarPlay** (**M5**) sind bewusst zurückgestellt und werden erst ergänzt, nachdem **Xiaomi CarWith** vollständig läuft und erprobt ist.
- **Verbindungswunsch:** Drahtlos gewünscht („per Bluetooth“). Technisch korrekt umgesetzt als:
  - **Bluetooth / BLE** für Discovery, Pairing & Handover → **Wi-Fi Direct / 5-GHz-WLAN-AP** für Video, Audio und Eingabe (reines Bluetooth reicht physikalisch nicht für Videoprojektion).
  - **USB-Kabel** bleibt als zuverlässige Baseline und Fallback erhalten.
- **Entwicklungsvorgehen (2 Phasen):**
  - **Phase A:** Erst alles sauber in **Blood** (`anomalyco/blood`) auf dem Host entwickeln und gegen `nbt_sim` (1280×480) sowie das reale Xiaomi testen.
  - **Phase B:** Danach Portierung/Umschreibung auf die Zielplattform **BMW NBT / QNX 6.5 x86** („BMW-Sprache“).
- **Sicherheitsrahmen:** Keine MMI-Box, Originaldisplay & iDrive-4-Drehregler bleiben erhalten, `PDC`/Rückfahrkamera und `MENU` übersteuern jederzeit sofort, ENET/OBD2 startet immer read-only mit Backup-/Rollback-Pflicht.

## Status der erforderlichen Nachweise

| Bereich | Zu dokumentieren | Stand |
| --- | --- | --- |
| Xiaomi App-Fähigkeiten | Screenshot von `com.miui.carlink` (CarWith): „Über CarLife verbinden“ und „EasyConnection“ sichtbar. | **Belegt** (`docs/evidence/xiaomi_carwith_settings.jpg`) |
| Zielreihenfolge & Architektur | Prio 1 CarWith/CarLife + ICCOA CarLink + Deployer; M4 (AA) & M5 (CarPlay) zurückgestellt; Phase A in Blood, Phase B QNX 6.5 x86. | **Entschieden** (`docs/PLAN.md`, `docs/ARCHITECTURE.md`) |
| Fahrzeug | Cockpitfoto zeigt Alpina B3 mit 8,8″-Widescreen und klassischer iDrive-4-(NBT)-Optik. **Noch fehlt** die Anzeige `Navigation → Optionen → Version der Navigationsdaten` (`NEXT`) bzw. eine lesende Steuergeräte-Auslesung (`HU_NBT`). | **Teilweise** (`NEXT`/`HU_NBT` vor M9 noch offen) |
| Xiaomi Softwarestand | **Xiaomi HyperOS `4.0.36.0`**, vollständiger Build **`4.0.36.0.XEOCNXM.D02`** (belegt China-ROM `CNXM`, Systemsprache Deutsch). Erster realer Verbindungstest gegen `nbt_sim` / `proto_carwith` steht noch aus. | **Build belegt / Laptop-Test offen** |
| Drahtloser Betrieb | Nutzerangabe: **Antenne ja**, internes NBT-WLAN noch unklar („WLAN vllt“). Muss lesend geprüft werden; USB bleibt bis dahin die verlässliche Baseline (alternativ USB-WLAN-Stick). | **Teilweise offen** (vor M7/M9) |
| Adapter | **`OBDLink CX`** (Bluetooth-BLE-OBD2-Adapter). Gut für Diagnose & Codierung (z. B. `HU_NBT`-Prüfung per BimmerCode/BimmerLink), **aber nicht ENET-fähig** (kein Ethernet-over-OBD). Für Read-Only-Dateisystem-Pre-Flight, Backup & Deploy in M7/M9 wird ein BMW-**ENET-Kabel** (OBD2 → RJ45) benötigt. | **Geklärt (ENET-Kabel fehlt noch)** |
| Blood Toolchain | Offizielle Quelle `anomalyco/blood`, gepinnt auf **Blood `0.0.29`** (`#60aab0c7`) in `workspace.blood` (Linux/macOS/Windows/Wasm, **kein** QNX-6.5-x86-Target). | **Belegt** |

## Vorlage für den ersten realen Verbindungstest (M3 – Xiaomi vs. `nbt_sim`)

- **Testaufbau:** Xiaomi 18 Pro Max (China-ROM, Build: **`4.0.36.0.XEOCNXM.D02`**), Empfänger `nbt_sim` / `proto_carwith` (Commit: …), Protokoll (CarLife USB / ICCOA Wireless).
- **Aktion und erwartetes Ergebnis:** Wenn …, dann …
- **Beobachtung und Beleg:** Datum, tatsächliches Ergebnis (Bild/Auflösung, Audio, iDrive-Navigation, Abbruchverhalten), anonymisierte Quelle.
- **Offene Punkte vor Phase B (QNX 6.5 x86):** `NEXT`/`HU_NBT`-Nachweis, internes WLAN bestätigen, ENET-Kabel (OBD2 → RJ45) beschaffen.

Grundlage ist der [Entscheidungsbaum der Recherche](research/perplexity_alpina_b3_nbt_xiaomi/12_ENTSCHEIDUNGSBAUM_UND_NAECHSTE_PRUEFUNGEN.md). Keine VIN oder persönlichen Gerätekennungen eintragen.
