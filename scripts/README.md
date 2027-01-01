# Hilfsskripte für den Laptop

Die folgenden Befehle laufen im Repository-Stamm auf Linux mit Bash. Die [Bauanleitung](../targets/nbt_qnx65_x86/README.md) erzeugt die Host-Binärdatei.

## Autorisierter USB-Test mit dem Xiaomi

Das eigene Telefon per USB-Datenkabel verbinden und ADB für diesen Laptop bestätigen. Bei mehreren Geräten lokal `ANDROID_SERIAL` wählen. Die Kennung gehört weder ins Repository noch in Testberichte. Am Telefon „Über CarLife verbinden“ wählen. Die Skripte übernehmen weder Pairing noch App-Start.

```bash
(
  set -e
  ./scripts/carwith_adb_forward.sh
  trap './scripts/carwith_adb_forward.sh --remove' EXIT
  ./build/nbt_qnx65_x86/alpina_carwith_nbt --probe-carlife 127.0.0.1 --timeout-ms 10000
)
```

**Nur nach erfolgreicher Einrichtung die Probe starten.** Der Block ruft auch bei einem Fehler der Probe `--remove` auf. Bei einer Fehlermeldung zur Bereinigung die Weiterleitungen prüfen. Die Ports `7240 8240 9240 9241 9242 9340 9440` werden jeweils identisch weitergeleitet. Konflikte werden abgelehnt. Ein Fehler beim Einrichten räumt die in diesem Aufruf neu erstellten Zuordnungen wieder auf. `--remove` entfernt alle exakt passenden Zuordnungen für dieses Gerät, einschließlich schon vorher vorhandener. Während des Tests dieselben Ports nicht parallel verwalten.

Die Probe öffnet nur `7240` und `8240`. Eine ADB-Weiterleitung allein bestätigt keinen laufenden CarLife-Dienst. `Probe OK` verlangt zusätzlich einen erfolgreichen [Handshake](../docs/protocols/XIAOMI_CARWITH.md) und ein erstes plausibles IDR-NAL. Bei geforderter Authentifizierung oder Verschlüsselung endet der Versuch. Am Ende bei Bedarf die USB-Debugging-Freigabe wieder entziehen.

## Lokales Prüf-Bundle

```bash
./scripts/package_nbt_bundle.sh build/nbt_qnx65_x86/alpina_carwith_nbt build/nbt_bundle
(cd build/nbt_bundle && sha256sum -c SHA256SUMS)
```

Benötigt werden GNU Coreutils und `cmp`. Das Skript kopiert die angegebene ausführbare Datei und die Beispielkonfiguration in ein temporäres Nachbarverzeichnis. Nach der Prüfsummenprüfung veröffentlicht es das Verzeichnis atomar. Ein identisches Ziel ist zulässig. Bei abweichendem Inhalt ein neues Ziel wählen. Das Skript führt die Binärdatei nicht aus und überträgt nichts ans Fahrzeug. Ein Linux-Binary bleibt auch im Bundle ein Linux-Binary.

Beide Skripte liefern bei Erfolg `0`, bei Ausführungsfehlern `1` und bei falscher Aufrufsyntax `2`. [Skripttests](../tests/script_tests.sh) verwenden ein simuliertes ADB.
