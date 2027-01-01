# Transport auf dem Host

[Link](link.blood) abstrahiert Mehrkanal-Verbindungen. USB/ADB und der drahtlose Prüfaufbau verwenden die gleiche TCP-Implementierung. Das Paket hat `caps: []`. Die Tests verwenden `test_caps: [.Net]` für die Verdrahtung mit `std.sim.NetEnv`. Erst der ausführende Host stellt `std.sys.Net` bereit.

## Verbindungsvertrag

- `ForwardedTcp` und `WifiTcp` verbinden ausschließlich lokal vorgegebene Loopback-Ports. Erlaubt sind 1 bis 8 verschiedene Ports größer null mit genau einer Spur je Port. Die Verbindungsfrist beträgt 100 ms je Spur. Teilfehler, `close` und das Verlassen des Layers räumen offene Deskriptoren auf.
- `Link.read` liefert maximal 65 536 Byte aus einer Spur, `Pending` oder `Eof`. Das Lesen wechselt zwischen den Spuren. Nach EOF werden Schreibversuche bis zum Schließen und erneuten Öffnen abgelehnt. `MemoryLink` bildet diesen Vertrag für Tests nach und kann abgeschnittene Daten und Fehler einspeisen.
- `Link.write` bewahrt nach kurzen Schreibvorgängen oder `WouldBlock` nur die ausstehenden Bytes zur Übertragung auf. Je Spur sind höchstens 2 000 012 Byte offen. `Link.read` stößt die weitere Übertragung an. `has_pending_write` signalisiert dem Empfänger, dass die Daten noch nicht vollständig gesendet wurden.
- [FrameBuffer](frame.blood) prüft Offsets und Längen vor der Addition. Zum größten erlaubten Frame kommt höchstens ein Lesevorgang hinzu, damit der Anfang des nächsten Frames im selben TCP-Block Platz hat.

[Wireless](wireless.blood) prüft Handover-Daten, SSID, Passphrase, IP, Session-ID und getrennte Ports. `open_wifi` vergleicht die Zieladresse mit dem vorab freigegebenen lokalen Endpunkt. `MockWireless` simuliert Discovery und AP-Lebensdauer. Reale BLE-, Wi-Fi-Direct- und USB-Gerätetreiber fehlen. Die [Laptop-Probe](../../scripts/README.md) nutzt dafür autorisierte ADB-Weiterleitungen auf dem Host.
