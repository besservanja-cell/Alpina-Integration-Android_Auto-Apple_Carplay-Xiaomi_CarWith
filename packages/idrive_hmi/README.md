# `idrive_hmi`

[`translate`](controller.blood) übersetzt ein iDrive-4-Ereignis in eine lokale Session-Aktion oder eine Taste für das Telefon. `handle` führt die Session-Aktion synchron aus und reicht Tasten nur in `Streaming` weiter. `poll` liest dazu ein Ereignis aus `core.InputSource`. Der Eingabeadapter unterscheidet kurzen und langen BACK-Druck und priorisiert OEM-Signale vor Navigation.

| Bedienung | Wirkung |
| --- | --- |
| Drehen links / rechts | Vorheriger / nächster Fokus in `Rotary`, links / rechts in `Dpad` |
| Kippen und Drücken | Vier Richtungen und Auswahl |
| BACK kurz / lang | Zurück im Telefon / Projektion anfordern |
| MENU | Sofort zurück zu BMW |
| PDC, Rückwärtsgang, Warnung | BMW hat Vorrang, bis alle Sperren aufgehoben sind und die Projektion erneut angefordert wird |
| MEDIA, TEL, NAV | Medien, Telefon, Navigation |
| Lenkrad | Voriger Titel, nächster Titel, Sprachsteuerung |

## Verifikation

Im Repository-Stamm führt `blood test` auch die [Zuordnungstests](controller_tests.blood), [HAL-Fakes](hal_tests.blood) und [Modell- und Property-Tests](session_model_tests.blood) aus. `blood test -k "exact exploration"` isoliert die Modellprüfung.

Für jedes Protokoll und beide Transportarten untersucht `verify` die erreichbaren Session-Zustände einschließlich Sperren, Fehlerursachen und Vordergrundwunsch. Unveränderte Zustände zählen beim Deadlock-Test nicht als Ausweg. Die Prüfung verlangt alle sechs Phasen, einen Rückweg nach `Idle` und die sofortige Übersteuerung in beiden Bedienmodi. Zwei Property-Tests erzeugen zusätzlich je 256 Ereignisfolgen.

Ein Schritt beginnt mit dem verarbeiteten Ereignis. Sensorlatenzen, die reale Anzeige und die Telefonkompatibilität sind am Fahrzeug noch zu prüfen.
