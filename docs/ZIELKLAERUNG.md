# Zielklärung & Nachweis-Status

Stand: 2026-12-31. Die grundlegenden Projektentscheidungen sind getroffen; die konkreten Fahrzeug- und Build-Nachweise bleiben für **Phase B (M7)** offen.

## Festgelegte Entscheidungen

- **Priorität 1:** **Xiaomi 18 Pro Max (China-ROM)** über **Xiaomi CarWith** (`com.miui.carlink`).
  - Beleg: Screenshot [`docs/evidence/xiaomi_carwith_settings.jpg`](evidence/xiaomi_carwith_settings.jpg) zeigt aktiviertes „Verbinden und benachrichtigen“ sowie die Verbindungsoptionen **„Über CarLife verbinden“** (Baidu CarLife) und **„EasyConnection“**.
  - Kein natives Android Auto / Apple CarPlay auf diesem Gerät laut Nutzerangabe und Händlerdatenblatt.
- **Weitere Zielprotokolle:** **Android Auto** (Priorität 2) und **Apple CarPlay** (Priorität 3) ebenfalls im Gesamtumfang vorgesehen.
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
| Zielreihenfolge & Architektur | Prio 1 CarWith/CarLife, danach AA & CarPlay; Phase A in Blood, Phase B QNX 6.5 x86. | **Entschieden** (`docs/PLAN.md`, `docs/ARCHITECTURE.md`) |
| Fahrzeug | Headunit und Softwarestand aus Versionsanzeige oder lesendem Werkstattbefund. Hinweise sind etwa `NEXT` und `HU_NBT`. | **Offen** (vor M7/M9) |
| Xiaomi Softwarestand | Vollständiger **HyperOS-Build**, ROM-Zustand und erster dokumentierter Verbindungstest gegen `nbt_sim`. | **Offen** (für M3-Abnahme / M7) |
| Drahtloser Betrieb | WLAN-Ausstattung des konkreten 2013er NBT prüfen (internes WLAN + Antenne ja/nein; sonst USB-WLAN-Stick). | **Offen** (vor M7/M9) |
| Adapter | Hersteller, Modell und belegte **ENET**-Unterstützung des vorhandenen OBD2-Adapters. | **Offen** (vor M6/M7-Einsatz am Auto) |
| Blood Toolchain | Offizielle Quelle `anomalyco/blood` geklärt (Linux/macOS/Windows/Wasm, **kein** QNX 6.5 x86 Target). Genaue installierte Compiler-Version ab M0 pinnen. | **Geklärt (Version ab M0)** |

## Vorlage für den ersten realen Verbindungstest (M3 – Xiaomi vs. `nbt_sim`)

- **Testaufbau:** Xiaomi 18 Pro Max (China-ROM, Build: …), Empfänger `nbt_sim` (Commit: …), Protokoll (CarLife USB / ICCOA Wireless).
- **Aktion und erwartetes Ergebnis:** Wenn …, dann …
- **Beobachtung und Beleg:** Datum, tatsächliches Ergebnis (Bild/Auflösung, Audio, iDrive-Navigation, Abbruchverhalten), anonymisierte Quelle.
- **Offene Punkte vor Phase B (QNX 6.5 x86):** …

Grundlage ist der [Entscheidungsbaum der Recherche](research/perplexity_alpina_b3_nbt_xiaomi/12_ENTSCHEIDUNGSBAUM_UND_NAECHSTE_PRUEFUNGEN.md). Keine VIN oder persönlichen Gerätekennungen eintragen.
