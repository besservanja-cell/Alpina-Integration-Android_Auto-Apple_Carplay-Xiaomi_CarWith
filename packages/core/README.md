# `packages/core`

Gemeinsamer Domänenkern (Phase A in **Blood**, ab Meilenstein **M1**).

## Zuständigkeit
- Gemeinsame Typen: `VideoFrame`, `AudioPcm`, `InputEvent`, `ProtocolId`, `TransportKind`, `SessionState`, `ConnectionError`.
- Typed-Effects / HAL-Service-Interfaces: `Display`, `AudioOut`, `MicIn`, `InputSource`, `Transport`, `Clock`, `Log`.
- Zentrale Session-Zustandsmaschine (`Idle -> Discovering -> Handshaking -> Streaming -> Backgrounded -> Disconnected`) inklusive deterministischer Reset-/Timeout-Übergänge.

## Geplante Verifikation
- Unit-Tests mit Service-Fakes.
- Model-Checking via Blood `pkg/verify` (Deadlock-Freiheit, sofortige Übersteuerbarkeit durch `MENU` und `PDC`/Rückwärtsgang).
