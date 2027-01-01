# `tests/`

Platzhalter für paketübergreifende Integrations-, Replay- und Parity-Tests (ab Meilenstein **M0/M2**).

- **Paketinterne Unit-Tests & `pkg/verify`-Modelle:** liegen direkt bei den jeweiligen Paketen unter `packages/<name>/`.
- **Replay-Fixtures (anonymisiert, ohne persönliche Daten/VINs):** synthetische oder bereinigte Protokoll-Aufzeichnungen für CarLife, ICCOA CarLink, AAP und CarPlay.
- **Phase-B Parity-Tests (M8):** Vergleichstests zwischen den Blood-Referenzimplementierungen und der C/C++-Portierung für `targets/nbt_qnx65_x86/`.
