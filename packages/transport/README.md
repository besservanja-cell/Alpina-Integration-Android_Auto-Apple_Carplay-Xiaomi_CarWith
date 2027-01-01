# `packages/transport`

Abstrakte Mehrkanal-Transport-Schicht für Phase A (**Blood**, Meilenstein **M3a**).

## Umgesetzte Module
- **`link.blood`:**
  - `TransportError` inkl. `to_core() -> core.ConnectionError`.
  - `Mode` (`Usb`, `ForwardedTcp`), `Route` (`Usb`, `Tcp(u8)` 1-basiert), `Chunk`, `ReadResult` (`Pending`, `Data(Chunk)`, `Eof`).
  - `service Link` (`open`, `read`, `write`, `close`).
  - `layer ForwardedTcp(ports: Vec<u16>)`: localhost TCP-Weiterleitung (z. B. USB/ADB-Port-Forwarding) mit Validierung (keine doppelten/null Ports, passende Spuranzahl), nicht-blockierendem Round-Robin-Lesen, vollständigem Senden bei Short-Writes, sauberem Rollback bei Teilfehlern und automatischem Socket-Cleanup über `defer`.
  - `layer MemoryLink` + `service MemoryControl`: deterministischer In-Memory-Mock für reine Protokolltests ohne Sockets.
- **`frame.blood`:**
  - Bounds-geprüfte Big-/Little-Endian-Lesehilfen und `Vec<u8>`-Schreibhilfen.
  - Begrenztes Puffer-Anhängen (`append_bounded` → `FrameTooLarge`), `drain_front` und `slice_checked`.

## Capabilities
- `caps: [.Net]` (nur für `ForwardedTcp`), `test_caps: []`.
- Tests für `ForwardedTcp` laufen deterministisch gegen `std.sim.NetEnv`.

## Noch offen (ab M3b)
- Wireless Discovery / Handover (BLE/BT → Wi-Fi Direct / AP) sowie echte Host-USB-Adapter (AOA / iAP2 / CarLife-USB).
