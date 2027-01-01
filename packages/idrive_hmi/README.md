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
| Favoritentasten `1–8` | Standardmäßig startet `6`. `8` bleibt für BMW-Sportanzeigen frei, außer wenn ausdrücklich konfiguriert. |
| Lenkrad | Voriger Titel, nächster Titel, Sprachsteuerung |

## Konfigurierbarer Starter

Der [Launcher](launcher.blood) erkennt in `Idle` und `Backgrounded` drei aufeinanderfolgende MEDIA-Ereignisse im Abstand von jeweils 1 bis 750 ms. Gleiche Zeitstempel zählen einmal. Bei Zeitrücklauf, Überlauf oder Überschreiten des Intervalls beginnt die Folge neu. Andere Tasten und OEM-Signale löschen die Folge. Während `Streaming` wird MEDIA zur Medientaste des Telefons.

`FavoriteShort` und `FavoriteLong` akzeptieren `1–8`, `null` in der Konfiguration deaktiviert die aktuelle Zuordnung. Während `Streaming` belegt langes Drücken von `1–7` die Taste live neu, sofern erlaubt. Die Belegung gilt im Speicher. Die BMW-Favoriten werden nicht programmiert. Ein späterer Fahrzeugadapter muss ungenutzte Tasten wie `8` dem BMW-System überlassen.

`Launcher.poll_batch` liest pro Durchlauf höchstens 64 Ereignisse. PDC, Rückfahrkamera, Warnung oder MENU unterdrücken gleichzeitig empfangene Tasten. Bei voller Warteschlange kehrt die Anzeige vorsorglich zu BMW zurück. Sensormeldungen bleiben wirksam, alte Tasten werden bis zur ersten leeren Abfrage verworfen.

## Verifikation

Im Repository-Stamm führt `blood test` auch die [Zuordnungstests](controller_tests.blood), [HAL-Fakes](hal_tests.blood) und [Modell- und Property-Tests](session_model_tests.blood) aus. `blood test -k "exact exploration"` isoliert die Modellprüfung.

Für jedes Protokoll und beide Transportarten untersucht `verify` die erreichbaren Session-Zustände einschließlich Sperren, Fehlerursachen und Vordergrundwunsch. Unveränderte Zustände zählen beim Deadlock-Test nicht als Ausweg. Die Prüfung verlangt alle sechs Phasen, einen Rückweg nach `Idle` und die sofortige Übersteuerung in beiden Bedienmodi. Zwei Property-Tests erzeugen zusätzlich je 256 Ereignisfolgen.

Ein Schritt beginnt mit dem verarbeiteten Ereignis. Sensorlatenzen, die reale Anzeige und die Telefonkompatibilität sind am Fahrzeug noch zu prüfen.
