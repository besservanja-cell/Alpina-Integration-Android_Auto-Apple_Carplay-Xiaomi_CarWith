# Zielklärung & Nachweis-Status

Stand: 2027-01-01. Die grundlegenden Projektentscheidungen sind getroffen; erste **M7-Hardware-/Software-Nachweise** sind eingegangen. Beide Nutzerfotos wurden wegen persönlicher Daten (Gerätename, fremdes Kennzeichen, fremder Bluetooth-Telefonname) **nicht** ins Repository übernommen – festgehalten sind nur anonymisierte Technikfakten.

## Festgelegte Entscheidungen

- **Priorität 1:** **Xiaomi 18 Pro Max (China-ROM)** über **Xiaomi CarWith** (`com.miui.carlink`).
  - Beleg: Screenshot [`docs/evidence/xiaomi_carwith_settings.jpg`](evidence/xiaomi_carwith_settings.jpg) zeigt aktiviertes „Verbinden und benachrichtigen“ sowie die Verbindungsoptionen **„Über CarLife verbinden“** (Baidu CarLife) und **„EasyConnection“**.
  - Kein natives Android Auto / Apple CarPlay auf diesem Gerät laut Nutzerangabe und Händlerdatenblatt.
- **Weitere Zielprotokolle (zurückgestellt):** **Android Auto** (**M4**) und **Apple CarPlay** (**M5**) sind bewusst zurückgestellt und werden erst ergänzt, nachdem **Xiaomi CarWith** vollständig läuft und erprobt ist.
- **Verbindungswunsch (beide Pfade aktiv):** Da noch unsicher ist, ob der USB-Port im Auto zuverlässig funktioniert und ob internes WLAN verbaut ist, bleiben **beide Transportoptionen** parallel vorbereitet und konfigurierbar:
  - **Wireless:** Bluetooth / BLE für Discovery & Handover → Wi-Fi Direct / 5-GHz-WLAN für Video, Audio und Eingabe (reines Bluetooth reicht physikalisch nicht für Videoprojektion).
  - **USB-Kabel:** Baidu CarLife 4.0 als direkte Baseline und Fallback.
- **Aktivierung am iDrive 4 (beide konfigurierbar):**
  - **3× `MEDIA`-Taste** kurz hintereinander (höchstens `750 ms` zwischen je zwei verschiedenen Zeitpunkten).
  - Die **BMW-Favoritentaste** ist zwischen `1` und `8` konfigurierbar, standardmäßig `6`. Im Vordergrund bindet langes Drücken von `1` bis `7` den Shortcut für die Laufzeit neu. `8` bleibt für Sportanzeigen frei, außer bei ausdrücklicher Konfiguration als Shortcut.
- **Entwicklungsvorgehen (2 Phasen):**
  - **Phase A:** Erst alles sauber in **Blood** (`anomalyco/blood`) auf dem Host entwickeln und gegen `nbt_sim` (1280×480) sowie das reale Xiaomi testen.
  - **Phase B:** Danach Portierung/Umschreibung auf die Zielplattform **BMW NBT / QNX 6.5 x86** („BMW-Sprache“).
- **Sicherheitsrahmen:** Keine MMI-Box, Originaldisplay & iDrive-4-Drehregler bleiben erhalten, `PDC`/Rückfahrkamera, Warnungen und `MENU` übersteuern jederzeit sofort, ENET/OBD2 startet immer read-only mit Backup-/Rollback-Pflicht.

## Status der erforderlichen Nachweise

| Bereich | Zu dokumentieren | Stand |
| --- | --- | --- |
| Xiaomi App-Fähigkeiten | Screenshot von `com.miui.carlink` (CarWith): „Über CarLife verbinden“ und „EasyConnection“ sichtbar. | **Belegt** (`docs/evidence/xiaomi_carwith_settings.jpg`) |
| Zielreihenfolge & Architektur | Prio 1 CarWith/CarLife + ICCOA CarLink + Deployer; M4 (AA) & M5 (CarPlay) zurückgestellt; Phase A in Blood, Phase B QNX 6.5 x86. | **Entschieden** (`docs/PLAN.md`, `docs/ARCHITECTURE.md`) |
| Fahrzeug | Cockpitfoto zeigt Alpina B3 mit 8,8″-Widescreen und klassischer iDrive-4-(NBT)-Optik. **Noch fehlt** die Anzeige `Navigation → Optionen → Version der Navigationsdaten` (`NEXT`) bzw. eine lesende Steuergeräte-Auslesung (`HU_NBT`). | **Teilweise** (`NEXT`/`HU_NBT` vor M9 noch offen) |
| Xiaomi Softwarestand | **Xiaomi HyperOS `4.0.36.0`**, vollständiger Build **`4.0.36.0.XEOCNXM.D02`** (belegt China-ROM `CNXM`, Systemsprache Deutsch). Erster realer Verbindungstest mit der Laptop-Probe steht noch aus. | **Build belegt / Laptop-Test offen** |
| Drahtloser Betrieb | Nutzerangabe: **Antenne ja**, internes NBT-WLAN unklar („WLAN vllt“). **Wichtig:** BimmerCode-Parameter (`WLAN_STATUS`, `WLAN_MODUS`, `WLAN_SIGNAL_STRENGTH`) beweisen laut Primärbeleg weder Chip noch Antenne (`valinet`: selbst ohne Antenne teils schwaches SSID!). Stärkerer Nachweis wäre bei legitim vorhandenem Shell-Zugang der Chip **Marvell `SD8688-B1`** / Interface `uap0` (`/opt/conn/bin/uaputl -i uap0 sys_cfg_radio_ctl` & `sys_cfg_bss_status`). | **Offen (kein Hardwarekauf auf Verdacht)** |
| Adapter | **`OBDLink CX`** (Bluetooth-BLE-OBD2, offiziell von BimmerCode/BimmerLink unterstützt). Gut zum **lesenden** Auslesen von `HU_NBT` und Fehlerspeicher, **kein** Ethernet-IP/ENET-Transport. **Wichtig:** Ein ENET-Kabel allein öffnet keinen gesperrten SSH-Dienst – deshalb vorerst **keinen Adapter auf Verdacht kaufen**. | **Geklärt (für Read-Only-Prüfung ausreichend)** |
| Blood Toolchain | Offizielle Quelle `anomalyco/blood`, gepinnt auf **Blood `0.0.29`** (`#60aab0c7`) in `workspace.blood` (Linux/macOS/Windows/Wasm, **kein** QNX-6.5-x86-Target). | **Belegt** |

## Konkreter Read-Only-Prüfablauf ohne Neukauf (`iDrive` + `OBDLink CX`)

1. **iDrive ohne Adapter:** `Navigation → OPTION → Navigationssystem-Version` öffnen und vollständigen Kartennamen (`NEXT`) sowie `NBT_…`-Version ohne Personen- oder Fahrzeugkennung notieren.
2. **BimmerCode + `OBDLink CX` (nur lesen!):** Verbinden, **nichts codieren**, und die tatsächliche Steuergeräte-Kennung (`HU_NBT`) dokumentieren.
3. **BimmerCode WLAN-Werte nur ablesen:** Falls in deiner CAFD vorhanden, aktuelle Werte von `HU_NBT → 3003` (`WLAN_STATUS`, `WLAN_MODUS`, `WLAN_SIGNAL_STRENGTH`) und `3000` (`ENT_MC_WLAN_STREAM_DMP*`) notieren – **nicht** mit `HU_NBT2`/Evo-Parametern (`WLAN_AP`, `WLAN_CLIENT`, `WLAN_WIFI_DIRECT`) verwechseln und nichts auf Verdacht ändern. (`WIFI_ENABLE`, `API_USB_VIDEO` und `ENT_BTAS_METADATA` sind keine belegten WLAN-Hardwareindikatoren.)
4. **BimmerLink (nur lesen!):** Fehlerspeicher der HU auslesen, **nicht löschen**, und etwaige Fehlertexte festhalten.
5. **Ehrliche Einordnung:** Das Ergebnis korrekt benennen („Codierung vorhanden/deaktiviert“ oder „Fehler gemeldet“) – **nicht** „WLAN-Hardware samt Antenne bestätigt“. Erst bei legitim vorhandenem Shell-Zugang liefern `uap0` / `Marvell SD8688-B1` und `/opt/conn/bin/uaputl -i uap0 sys_cfg_radio_ctl` bzw. `sys_cfg_bss_status` einen echten Hardwarebeleg.

## Erster USB-Test am Laptop

1. Das eigene Xiaomi mit Datenkabel verbinden und ADB bewusst für diesen Laptop erlauben. In CarWith „Über CarLife verbinden“ auswählen. Die [Schritte mit Weiterleitung und Aufräumen](../scripts/README.md) verwenden.
2. Datum, HyperOS-Build, erreichte Phase der Probe und anonymisierte Meldung festhalten. Die Probe erwartet 1280×480 bei 30 oder 60 fps und einen H.264-IDR-Hinweis. Audio, Bedienung und tatsächliche Bildausgabe bleiben separat zu prüfen.
3. Bei geforderter Authentifizierung oder Verschlüsselung abbrechen. Nur einen autorisierten Herstellerweg weiterverfolgen. Weiterleitungen entfernen und die Testfreigabe nach Bedarf widerrufen.
4. Ergebnisse getrennt vom [Offline-Replay](../packages/nbt_sim/README.md) auswerten. Am stehenden Auto bleiben die Prüfungen rein lesend. Ein QNX-Build und ein autorisierter Ausführungsweg sind noch offen.

Grundlage ist der [Entscheidungsbaum der Recherche](research/perplexity_alpina_b3_nbt_xiaomi/12_ENTSCHEIDUNGSBAUM_UND_NAECHSTE_PRUEFUNGEN.md). Keine VIN oder persönlichen Gerätekennungen eintragen.
