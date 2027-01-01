# `packages/proto_carplay` – Priorität 3

**M5 bleibt zurückgestellt, bis Xiaomi CarWith funktioniert.** Das Paket enthält bisher einen Platzhalter für den Workspace-Test.

Siehe detaillierte Spezifikation: [`docs/protocols/APPLE_CARPLAY.md`](../../docs/protocols/APPLE_CARPLAY.md).

## Geplante Zuständigkeit
- Saubere Architektur-Schnittstellen für Session-/Control-/Media-Layer (iAP2 & AirPlay/CarPlay).
- Mocks und Integrationstests gegen `packages/nbt_sim`.
- **Grenze:** Keine proprietären Apple-/MFi-Schlüssel oder Umgehungen von Schutzmechanismen im Repository.
