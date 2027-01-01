# NBT-Simulator für Linux

`nbt_sim` simuliert das 1280 × 480 Pixel große NBT-Display und den iDrive-4-Controller. Das Testmenü verwendet dieselbe [Session](../core/README.md) und [Eingabeübersetzung](../idrive_hmi/README.md) wie die übrigen Host-Pakete. Protokoll und Transport sind in M2 simuliert. Der Simulator greift weder auf ein Telefon noch auf ein Fahrzeug zu.

## Start

Vorausgesetzt werden Linux x86-64, [Blood 0.0.29 und Clang 16+](../../docs/BLOOD_TOOLCHAIN.md), SDL2 ab 2.0.12, Cairo, Fontconfig und DejaVu Sans. Unter Debian oder Ubuntu installieren die folgenden Befehle die Desktop-Abhängigkeiten und starten das Fenster aus dem Repository-Stamm.

```sh
sudo apt-get install libsdl2-dev libcairo2-dev libfontconfig-dev fonts-dejavu-core
blood pkg fetch
blood run nbt_sim.main
```

Zum separaten Bauen und Starten eignen sich auch `cd packages/nbt_sim`, `blood build` und `./nbt_sim`. Der folgende Ablauf bleibt im Repository-Stamm. Für den letzten Befehl ist kein laufender Desktop erforderlich.

```sh
mkdir -p build
blood build nbt_sim.main -o build/nbt_sim
./build/nbt_sim --help
./build/nbt_sim --replay packages/nbt_sim/examples/oem.json --headless
```

## Erste Fahrt

1. In `Idle` mit `1`, `2` oder `3` Xiaomi CarWith, Android Auto oder Apple CarPlay wählen. `T` wechselt zwischen USB und Bluetooth mit Übergabe an Wi-Fi. Die beiden Felder oben sind auch anklickbar.
2. `B` startet die Gerätesuche. Nach je einer simulierten Sekunde wechseln `Discovering` und `Handshaking` zu `Streaming`. Mit dem Mausrad durch das Testmenü blättern und mit `Enter` einen Eintrag öffnen.
3. `P` und danach `R` drücken. Die BMW-Anzeige übernimmt sofort. Bild- und Audiozähler bleiben stehen. `P` erneut drücken. Der Rückwärtsgang hält die Projektion weiter im Hintergrund. Erst `R` lösen und mit `B` bewusst fortsetzen.
4. Mit `M` zum BMW-Menü wechseln. `B` holt die Projektion zurück. `D` trennt die Sitzung und wechselt zu `Disconnected`. `X` führt zurück nach `Idle`.

| Funktion | Tastatur | Maus |
| --- | --- | --- |
| Drehen | `J` / `K` | Mausrad auf / ab |
| Kippen | Vier Pfeiltasten | Vier Pfeile im Ring |
| Drücken | `Enter` | Mitte des Reglers |
| BACK kurz | Rücktaste kurz drücken | BACK |
| BACK lang | `B` oder Rücktaste mindestens 700 ms halten | LANG |
| MEDIA | `A`, dreimal mit jeweils höchstens 750 ms Abstand zum Starten | – |
| Favoriten | `F1` bis `F8`, ab 700 ms langer Druck. Standard `F6`, Umbelegung bei laufender Projektion mit `F1` bis `F7` | – |
| BMW-Menü | `M` | MENU |
| PDC, Rückwärtsgang, Warnung ein/aus | `P`, `R`, `W` | Drei unabhängige Schalter |
| Trennen, Timeout, Reset | `D`, `F`, `X` | TRENNEN und RESET je nach Zustand |
| Reine 1280 × 480-Anzeige umschalten | `V` | Ein Klick blendet den Controller wieder ein |
| Hilfe | `H`, mit `Esc` schließen | Hilfe oben rechts |
| Beenden und ggf. Aufnahme speichern | `Esc` oder `Q` | Fenster schließen |

Die Fenstergröße ist frei wählbar. Bei einem anderen Seitenverhältnis ergänzt SDL schwarze Ränder. Die Mauskoordinaten bleiben auf die logischen Bildpunkte bezogen.

**Fahrzeugvorrang gilt auch während der Kopplung.** MENU, PDC, Rückwärtsgang und Warnung haben im selben Eingabezyklus Vorrang vor dem Handshake-Abschluss, Navigation und langem BACK. Diese Ereignisse brechen auch gehaltene BACK- und Favoritentasten ab. Ein Reset löscht keine aktiven Fahrzeugsignale.

## Aufzeichnen und nachspielen

```sh
./build/nbt_sim --record build/fahrt.json
./build/nbt_sim --replay build/fahrt.json
./build/nbt_sim --replay build/fahrt.json --headless
blood test
```

- Die Aufnahme liegt bis zum regulären Beenden im Speicher. Das Zielverzeichnis muss existieren. Vorhandene Dateien bleiben unangetastet. Bei Erreichen des Zeit- oder Ereignislimits schließt der Simulator die bisherige Aufnahme ab.
- Das Fenster spielt in Echtzeit ab und bleibt beim letzten Prüfpunkt stehen. `Esc` beendet es. Eingaben verändern die aufgezeichnete Sitzung während des Replays nicht.
- `--headless` prüft die gesamte Sitzung ohne Wartezeit und gibt die Ereignisse aus. Bei einem ungültigen Log oder einem abweichenden Prüfpunkt endet der Prozess mit Fehlerstatus. Das [Beispiel](examples/oem.json) führt in rund 20 Sekunden über MENU, PDC, Rückwärtsgang und Warnung zurück zu `Idle` mit 464 Frames und 928 Paketen.
- Die [Replay-Tests](replay_tests.blood) zeichnen in einem virtuellen Dateisystem auf, laden die Datei erneut und vergleichen Verlauf und Endzustand. Auch bei anderen Zeitschritten bleiben die Zähler reproduzierbar.

### Logformat Version 1

Eine UTF-8-JSON-Datei enthält `version` und das Array `events`. Die Einträge sind nach `ms` (Millisekunden ab Sitzungsstart) sortiert. Bei Gleichstand stehen die OEM-Ereignisse zuerst. Eine Navigation oder ein Start im selben Zeitschritt wie eine Übersteuerung macht das Replay ungültig. `event` bezeichnet die verarbeitete Eingabe oder ein Ereignis der virtuellen Verbindung. `End` muss genau einmal am Schluss stehen. Maximal 24 Stunden, 32 768 Einträge und 16 MiB pro Datei sind zulässig.

Auch `"Media"`, `{"FavoriteShort":{"button":6}}` und `{"FavoriteLong":{"button":7}}` sind zulässige Ereignisse. Unbekannte und doppelte Felder werden abgelehnt. Der [Vergleichstest](../../tests/replay_parity.py) übergibt dieselben Aufzeichnungen an beide CLIs.

Jeder Eintrag enthält den erwarteten Zustand **nach** dem Ereignis. Das Replay berechnet ihn aus der FSM neu und vergleicht ihn mit dem Log.

| Felder | Bedeutung |
| --- | --- |
| `state`, `protocol`, `transport` | Session-Phase und ausgewählte Verbindungsart |
| `pdc`, `reverse`, `warning`, `menu` | Aktive Fahrzeugmeldungen und MENU-Status |
| `video`, `audio` | Projektion besitzt Bild- bzw. Audioausgabe |
| `focus`, `detail` | Menüposition ab 0 und geöffnete Detailansicht |
| `frames`, `packets`, `samples` | Kumulierte Videoframes, synthetische Medienpakete und einzelne PCM-Samples |

Die virtuelle Medienuhr liefert 60 Videomarker pro Sekunde. Zu jedem Marker gehört ein stummer Stereoblock mit 1 600 Samples bei 48 kHz. Der Audio-Sink zählt und verwirft die Samples. Ein Marker und ein Audioblock ergeben zusammen zwei Pakete. SIM-FPS zeigt die mittlere Ausgaberate der aktuellen Streaming-Phase. Fenstergröße, Mausposition und Renderfrequenz gehören nicht zum Log.

### Host-Grenze

Nur `nbt_sim` bindet SDL2, Cairo und Fontconfig über die in [package.blood](package.blood) einzeln freigegebenen Symbole ein. Die Blood-Rechte sind auf Argumente und Desktop-Umgebung (`.Env`), Replay-Dateien (`.Fs`), Konsolenausgabe (`.Stdio`) und monotone Zeit (`.Clock`) begrenzt. Die Tests verwenden `test_caps: []`. Es gibt keine Netzwerkverbindung, keine echte Audioausgabe und keine Fahrzeugsteuerung.
