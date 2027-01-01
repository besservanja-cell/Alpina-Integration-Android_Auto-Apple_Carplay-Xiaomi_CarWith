# Xiaomi CarWith auf dem Host

`HeartbeatClock` liefert Unix-Sekunden für den Video-Heartbeat. Fristen hängen ausschließlich von `core.Clock.monotonic_ms` ab.

Der [Protokollüberblick](../../docs/protocols/XIAOMI_CARWITH.md) nennt die verwendeten Referenzen, IDs und noch fehlenden Nachweise. `dual_auto` hält USB und Wireless konfiguriert. Die Tests wählen jeweils einen Empfänger. Die reale Transportwahl am Fahrzeug steht noch aus.

## M3a · Baidu CarLife

| Baustein | Verhalten |
| --- | --- |
| [Kanaldecoder](carlife_wire.blood) | Sechs TCP-Spuren für Cmd, Video, Media, TTS, Voice/Mic und Touch. Control und Touch haben einen 8-Byte-Header `>HHI` mit reserviertem Nullfeld. Die vier Medienspurtypen verwenden `>III` mit Länge, Zeitstempel und Typ. Höchstens 65 535 bzw. 2 000 000 Nutzbytes. |
| [Protobuf](carlife_pb.blood) | Kanonische Varints, nicht mehr als 128 Felder je Nachricht, unbekannte Felder mit Wire-Typ 0, 1, 2 oder 5 werden begrenzt übersprungen. Geräteangaben in den Feldern 4, 14 und 20. Höchstens 64 eindeutige Features. |
| [Empfänger](carlife_session.blood) | `CarLifeReceiver` verarbeitet die Protobuf-Nutzlasten direkt. Innerhalb von 10 s müssen Version, Geräteinformationen, Features und Encoderbestätigung vorliegen. `DISABLE_RESOLUTION_OPTION=1` und 1280×480 bei 60 oder 30 fps. Erkannte Schutzanforderungen beenden den Versuch. |
| [Medien](carlife_media.blood) | Getrennte 32-Bit-Zeitstempel, Prüfung von Annex-B-Grenzen und IDR nach dem Start oder einer Pause. Media, TTS und VR prüfen PCM-Format, Reihenfolge und Sample-Ausrichtung vor Übergabe an `core.Session`. |
| [Eingaben](input_mapper.blood) | Native Hardkeys oder Cursor zwischen (0, 0) und (1279, 479). Ein virtueller Tastendruck sendet Touch-Down und Touch-Up. |

`poll_and_step` fragt zuerst den [Launcher](../idrive_hmi/README.md) ab. OEM-Ereignisse entziehen Bild und Ton lokal, auch während des Handshakes. Ausstehende Schreibdaten können beim Entzug zum Verbindungsabbruch führen, damit alte Tasten nicht nachträglich gesendet werden. Rückkehr erfordert eine neue lokale Eingabe. Ein Reconnect löscht keine Sensorsperre.

## M3b · Drahtloser Prüfaufbau

[IccoaReceiver](iccoa_session.blood) prüft die Übergabe von BLE/BT an Wi-Fi mit [Testadaptern](../transport/README.md). Die Session-ID ordnet Antworten der laufenden Sitzung zu. Erst nach bestätigten Fähigkeiten startet die Sitzung. Fehler und Zeitüberschreitungen räumen die erworbenen Ressourcen auf. Das [synthetische IC-Format](iccoa_wire.blood) dient den Tests. Ein realer WFD/RTSP/RTP/UIBC-Empfänger und herstellerseitige Authentifizierung fehlen.

## Grenzen und Tests

`caps: []`, `test_caps: [.Net]` für die simulierten Socket-Tests. Beide Empfänger verwenden `std.SecureMap` für fremde Schlüssel. Für eine echte Verbindung muss der Host einen frischen zufälligen `SipKey` bereitstellen. Die Tests verwenden feste synthetische Werte.

`BLOOD_NO_VERDICT_CACHE=1 blood --frozen test` prüft auch Golden-Vektoren, TCP-Splits, Reihenfolge, beschädigte Nutzlasten und OEM-Eingriffe. [Die C++98-Laptop-Probe](../../scripts/README.md) prüft Cmd und Video separat. H.264-Decodierung, Mikrofonaufnahme, echte Funkübertragung und die Verbindung mit dem Xiaomi sind noch offen.
