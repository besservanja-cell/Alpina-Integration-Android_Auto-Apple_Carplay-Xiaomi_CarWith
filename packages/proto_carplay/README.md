# `packages/proto_carplay` – Priorität 3

Empfänger-Modul für **Apple CarPlay** (Phase A in **Blood**, Meilenstein **M5**).

Siehe detaillierte Spezifikation: [`docs/protocols/APPLE_CARPLAY.md`](../../docs/protocols/APPLE_CARPLAY.md).

## Zuständigkeit
- Saubere Architektur-Schnittstellen für Session-/Control-/Media-Layer (iAP2 & AirPlay/CarPlay).
- Mocks und Integrationstests gegen `packages/nbt_sim`.
- **Grenze:** Keine proprietären Apple-/MFi-Schlüssel oder Umgehungen von Schutzmechanismen im Repository.
