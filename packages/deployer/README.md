# `packages/deployer`

Laptop-/Companion-Tool für den ENET/OBD2 Pre-Flight-Check und die sichere Paket-Bereitstellung (Phase A in **Blood**, Meilenstein **M6**).

## Sicherheitsprinzipien
- **Standardmäßig strikt read-only:** Identifiziert Headunit-Typ (`HU_NBT` vs. auszuschließende `NBT Evo`, `CIC`, `EntryNav`), Kartenname (`NEXT`), Softwarestand, Speicherplatz und WLAN-Hardware.
- **Backup- und Rollback-Pflicht:** Prüft SHA-256-Manifeste und verweigert jegliche Schreibaktion ohne vollständiges Backup und explizite Nutzerfreigabe.
- **Keine Schutzumgehung:** Keine eingebauten Passwörter, Exploits oder unautorisierten Patches.
- In Phase A erfolgt die Verifikation vollständig gegen ein Mock-SSH/ENET-Ziel.
