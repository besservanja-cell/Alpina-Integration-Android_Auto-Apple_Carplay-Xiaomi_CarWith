# `packages/transport`

Abstrakte Mehrkanal-Transport-Schicht für Phase A (**Blood**, Meilensteine **M3a & M3b**).

## Umgesetzte Module
- **`link.blood`:**
  - `TransportError` inkl. `to_core() -> core.ConnectionError`.
  - `Mode` (`Usb`, `ForwardedTcp`, `WifiTcp`), `Route` (`Usb`, `Tcp(u8)` 1-basiert), `Chunk`, `ReadResult` (`Pending`, `Data(Chunk)`, `Eof`).
  - `service Link` (`open`, `read`, `write`, `close`).
  - `layer ForwardedTcp(ports: Vec<u16>)`: localhost TCP-Weiterleitung (z. B. USB/ADB-Port-Forwarding) mit Validierung (keine doppelten/null Ports, passende Spuranzahl), nicht-blockierendem Round-Robin-Lesen, vollständigem Senden bei Short-Writes, sauberem Rollback bei Teilfehlern und automatischem Socket-Cleanup über `defer`.
  - `layer WifiTcp(ports: Vec<u16>)`: Mehrkanal-TCP-Schicht für drahtlose Wi-Fi-Direct-/AP-Sitzungen (erzwingt `Mode.WifiTcp`, gleiche Validierungs- und Socket-Cleanup-Garantien).
  - `layer MemoryLink` + `service MemoryControl`: deterministischer In-Memory-Mock für reine Protokolltests ohne Sockets.
- **`wireless.blood`:**
  - `WirelessError` inkl. `to_core() -> core.ConnectionError`.
  - `WifiBand`, `Ipv4Addr` (inkl. `is_valid_unicast()`), `BleAdvertisement`, `WifiHandover` (inkl. strenger Validierung von Session-ID, SSID-/Passphrase-Längen, IP und disjunkten Ports; **keine echten Secrets im Repo**).
  - `service BleDiscovery` (Discovery/Handover) und `service WifiAp` (AP/Wi-Fi-Direct-Lebenszyklus).
  - `layer MockWireless` + `service MockWirelessControl`: deterministischer Mock mit Queue und Fehler-Injektion für Tests ohne Funkhardware.
- **`frame.blood`:**
  - Bounds-geprüfte Big-/Little-Endian-Lesehilfen und `Vec<u8>`-Schreibhilfen.
  - Begrenztes Puffer-Anhängen (`append_bounded` → `FrameTooLarge`), `drain_front` und `slice_checked`.

## Capabilities
- `caps: [.Net]` (nur für `ForwardedTcp` / `WifiTcp`), `test_caps: []`.
- Tests für `ForwardedTcp` und `WifiTcp` laufen deterministisch gegen `std.sim.NetEnv`.

## Noch offen
- Echte Host-Hardware-Adapter (BLE/Wi-Fi-Direct-Systembindung sowie USB AOA / iAP2 / CarLife-USB).
