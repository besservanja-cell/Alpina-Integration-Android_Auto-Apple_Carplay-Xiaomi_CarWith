# `idrive_hmi`

[`translate`](controller.blood) übersetzt ein iDrive-4-Ereignis in eine lokale Session-Aktion oder eine Taste für das Telefon. `handle` führt die Session-Aktion synchron aus und reicht Tasten nur in `Streaming` weiter. `poll` liest dazu ein Ereignis aus `core.InputSource`. Der Eingabeadapter unterscheidet kurzen und langen BACK-Druck und priorisiert OEM-Signale vor Navigation.

| Bedienung | Wirkung |
| --- | --- |
| Drehen links / rechts | Vorheriger / nächster Fokus in `Rotary`, links / rechts in `Dpad` |
| Kippen und Drücken | Vier Richtungen und Auswahl |
| BACK kurz / lang | Zurück im Telefon / Projektion anfordern |
| MENU | Sofort zurück zu BMW |
| PDC, Rückwärtsgang, Warnung | BMW hat Vorrang, bis alle Sperren aufgehoben sind und die Projektion erneut angefordert wird |
| MEDIA, TEL, NAV | Medien, Telefon, Navigation (außerhalb `Streaming`: **3× `MEDIA` schnell** = Projektion öffnen) |
| Favoritentasten `1–8` | Konfigurierbarer Shortcut über [`Launcher`](launcher.blood) (Standard **`6`**, lässt z. B. **`8`** für Sportanzeigen unberührt); langes Drücken einer Taste `1–8` während `Streaming` programmiert sie live um |
| Lenkrad | Voriger Titel, nächster Titel, Sprachsteuerung |

## Konfigurierbarer Starter (`launcher.blood`)
- **3× `MEDIA`** innerhalb von `750 ms` (Abstand je Klick) startet/setzt die Projektion fort; `PDC`/`Reverse`/`Warning`/`MENU` setzen den Klickzähler sofort zurück.
- **BMW-Favoritentasten `1–8`** (`FavoriteShort` / `FavoriteLong`): Standardtaste **`6`**. Kurzer oder langer Druck öffnet CarWith; ein langer Druck während `Streaming` legt die gewählte Taste neu fest (wie bei den BMW-Sportanzeigen auf Taste **`8`**). Unbelegte Tasten bleiben unangetastet.

## Verifikation

Im Repository-Stamm führt `blood test` auch die [Zuordnungstests](controller_tests.blood), [HAL-Fakes](hal_tests.blood) und [Modell- und Property-Tests](session_model_tests.blood) aus. `blood test -k "exact exploration"` isoliert die Modellprüfung.

Für jedes Protokoll und beide Transportarten untersucht `verify` die erreichbaren Session-Zustände einschließlich Sperren, Fehlerursachen und Vordergrundwunsch. Unveränderte Zustände zählen beim Deadlock-Test nicht als Ausweg. Die Prüfung verlangt alle sechs Phasen, einen Rückweg nach `Idle` und die sofortige Übersteuerung in beiden Bedienmodi. Zwei Property-Tests erzeugen zusätzlich je 256 Ereignisfolgen.

Ein Schritt beginnt mit dem verarbeiteten Ereignis. Sensorlatenzen, die reale Anzeige und die Telefonkompatibilität sind am Fahrzeug noch zu prüfen.
