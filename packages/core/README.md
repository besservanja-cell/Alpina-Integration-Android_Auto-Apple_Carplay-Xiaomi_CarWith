# `core`

Der Host-Kern enthält die [Medien- und Eingabetypen](domain.blood), die [Session](session.blood) und die [sieben HAL-Services](hal.blood). Er benötigt keine Betriebssystemrechte.

## Session steuern

`Session.new(protocol, transport)` startet in `Idle`. Die reine Funktion `next` berechnet den Folgezustand für Replay und Modellprüfung. Der Host verarbeitet Ereignisse sequenziell mit `dispatch` an einer gemeinsamen Session. Beim Verlassen von `Streaming` schaltet sie zuerst die Anzeige auf BMW, dann den Ton und schreibt anschließend den Zustandswechsel ins Log.

| Ereignis | Ausgangslage | Ergebnis |
| --- | --- | --- |
| `Project` | `Idle`, keine Sperre | `Discovering` |
| `Discovered` | `Discovering` | `Handshaking` |
| `HandshakeComplete` | `Handshaking` | `Streaming` bei bestehendem Vordergrundwunsch, sonst `Backgrounded` |
| `Menu`, aktive PDC, Rückwärtsgang oder Warnung | `Streaming` | Im selben Schritt `Backgrounded` |
| `Project` | `Backgrounded`, keine Sperre | `Streaming` |
| `Disconnect` oder `Failed(reason)` | Jede laufende Verbindungsphase | `Disconnected`, erste Fehlerursache bleibt erhalten |
| `Reset` | `Disconnected` | `Idle`, Fehler gelöscht, Sensorsignale bleiben erhalten |

Der Host meldet abgelaufene Fristen als `Failed(.Timeout)`. Die konkreten Fristen legt der jeweilige Verbindungsadapter fest. Unerwartete Fortschrittsmeldungen ändern die Phase nicht.

## OEM-Vorrang

PDC, Rückwärtsgang und Warnung haben getrennte Sperren. Jede aktive Sperre und `Menu` löschen auch während des Verbindungsaufbaus den Vordergrundwunsch. Wiederholte `Project`-Signale in `Discovering` oder `Handshaking` werden ignoriert. Nach dem Handshake erlaubt erst ein neues `Project` in `Backgrounded` bei freigegebenen Sensoren die Rückkehr. `Session.present` und `Session.play` verwerfen Medien außerhalb von `Streaming`. Die HAL muss bei der Umschaltung bereits gepufferte Projektionsbilder verwerfen.

Die [Unit-Tests](session_tests.blood) prüfen den Lebenszyklus und Fehlerpfade. Die [Modellprüfung](../idrive_hmi/session_model_tests.blood) schließt das iDrive-Mapping ein.
