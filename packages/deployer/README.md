# `packages/deployer`

Laptop-/Companion-Tool für den ENET/OBD2 Pre-Flight-Check und die sichere Paket-Bereitstellung (Phase A in **Blood**, Meilenstein **M6**).

## Umgesetzte Module (M6)
- **`preflight.blood`:** `HeadunitType`, `MapFamily`, `WifiHardware`, `DeployError`, `TargetInfo`, `PreflightPolicy`, `PreflightReport` und `validate_preflight()` (erlaubt ausschließlich `HU_NBT` + `NEXT`, nicht-leere Softwareversion und ausreichenden freien Speicher; prüft WLAN-Hardwarestatus).
- **`manifest.blood`:** `sha256_bytes()` über `std.crypto.sha256`, `is_safe_target_path()` (keine relativen Pfade, kein NUL, kein `..`), `ReleaseManifest.validate()` und `BackupArchive.verify_covers()`.
- **`deploy.blood`:** `DeployMode` (`ReadOnly` als Standard, `DryRun`, `Apply { user_approved }`), `service NbtTarget`, `run_preflight()`, `create_backup()`, `rollback()`, `execute_deploy()` (mit SHA-256-Readback-Prüfung und automatischem Rollback bei Schreibfehler oder Korruption) sowie `layer MockNbtTarget` / `service MockTargetControl`.
- **`deployer_tests.blood`:** 6 Tests gegen `MockNbtTarget` (Pre-Flight-Erfolg/Hard-Abort, Manifest-Integrität, fehlendes/unvollständiges Backup, Approval-Gate, Dry-Run/Apply/Rollback, automatisches Rollback bei Fehler und Readback-Korruption).

## Capabilities
- `caps: []`, `test_caps: []` (reiner Core ohne Netzwerk- oder Dateisystemzugriff in Phase A).

## Sicherheitsprinzipien
- **Standardmäßig strikt read-only:** Identifiziert Headunit-Typ (`HU_NBT` vs. auszuschließende `NBT Evo`, `CIC`, `EntryNav`), Kartenname (`NEXT`), Softwarestand, Speicherplatz und WLAN-Hardware.
- **Backup- und Rollback-Pflicht:** Prüft SHA-256-Manifeste und verweigert jegliche Schreibaktion ohne vollständiges Backup und explizite Nutzerfreigabe (`user_approved: true`).
- **Keine Schutzumgehung:** Keine eingebauten Passwörter, Exploits oder unautorisierten Patches.

## Noch offen (Phase B)
- Autorisierte ENET-/SSH-Transportanbindung an ein echtes `HU_NBT`-Fahrzeug (erst nach Abschluss von **M7** und Nutzerfreigabe am stehenden Fahrzeug in **M9**).
