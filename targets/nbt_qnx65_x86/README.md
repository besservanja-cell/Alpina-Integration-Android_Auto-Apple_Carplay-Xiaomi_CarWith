# C++98-Kern für das BMW NBT

Das Ziel ist QNX SDP 6.5.0 auf 32-Bit-x86 mit GCC 4.4.2. Verifiziert sind Host-Builds einschließlich eines emulierten Linux-i386-Laufs. Der echte QNX-Build und die Fahrzeuganbindung stehen noch aus. Ein lokales Paket darf nicht als Fahrzeugsoftware installiert werden.

## Host-Build und Tests unter Linux

Im Repository-Stamm mit CMake, einem C++98-Compiler und Python 3.8+ für die zusätzlichen Loopback-Tests ausführen.

```sh
cmake -S targets/nbt_qnx65_x86 -B build/nbt_qnx65_x86 -DCMAKE_BUILD_TYPE=Release
cmake --build build/nbt_qnx65_x86 -j
ctest --test-dir build/nbt_qnx65_x86 --output-on-failure
./build/nbt_qnx65_x86/alpina_carwith_nbt --config config/alpina_b3_nbt.example.json
./build/nbt_qnx65_x86/alpina_carwith_nbt --replay packages/nbt_sim/examples/oem.json
```

CMake fordert `-std=c++98 -Wall -Wextra -Werror -pedantic`. [Weitere Tests](../../tests/README.md) vergleichen beide CLIs. [USB-Test und lokales Bundle](../../scripts/README.md) sind separate Schritte.

## Was die CLI prüft

- `--config` prüft eine reguläre UTF-8-JSON-Datei bis 64 KiB. Der [Parser](src/json.cpp) begrenzt Tiefe, Elemente und Ganzzahlen, erkennt doppelte Namen nach dem Decodieren und lehnt unbekannte Optionen ab. Die [Beispielkonfiguration](../../config/alpina_b3_nbt.example.json) verlangt `dual_auto` mit beiden Transporten, OEM-Vorrang und verifizierte Backups. Favoriten sind `1–8` oder `null`. Die Prüfung ändert weder Replay noch Probe.
- `--replay` berechnet alle Prüfpunkte des [v1-Formats](../../packages/nbt_sim/README.md) mit der [Session](src/core.cpp) und dem [Launcher](src/idrive_hmi.cpp) neu. Dazu gehören Zeitgeber, OEM-Meldungen, Medienzähler, der Dreifachdruck auf MEDIA und die Favoriten.
- `--probe-carlife [IPv4] [--cmd-port P] [--video-port P] [--timeout-ms MS]` verwendet standardmäßig `127.0.0.1`, `7240`, `8240` und ein Gesamtbudget von 5000 ms. Die [Probe](src/carlife_client.cpp) erwartet gültige CarLife-Nachrichten bis zum ersten IDR-Hinweis. [Socket-Code](src/probe_socket.cpp) behandelt nichtblockierendes Verbinden, teilweise Übertragung, EINTR, SIGPIPE und EOF. [Wire](src/carwith.cpp) und [Protobuf](src/carlife_pb.cpp) begrenzen fremde Daten. Die Probe decodiert kein Bild, bedient weder Audio noch Eingaben und bricht bei erkannten Schutzanforderungen ab.

## BMW-HAL und Hardwaregrenzen

[HAL-Schnittstellen](include/alpina/qnx_hal.hpp) und [Stub](src/qnx_hal_stub.cpp) simulieren die Freigabe. Bei unbekanntem, ungültigem oder aktivem Kamera-Status bleibt BMW sichtbar. Erst eine Meldung „inaktiv“ und eine neue Anzeigeauswahl erlauben Projektion. Das Modell verwendet die Z-Werte 64 für Projektion, 256 für iDrive und 300 hinter dem OEM-Popup. Der Audio-Stub akzeptiert nur bei freigegebenem Bild und aktiver A2I-Quelle `0xF3` ausgerichtetes Stereo-PCM mit 44,1 kHz und 16 Bit.

`wal::WalListener`, MOST, BMW-Audiomanager, tatsächliche A2I-Kanäle, Decodierung, Mikrofon und Fahrzeugtransporte sind nicht angebunden. Die Konstanten orientieren sich an `valinet/nbt-aacp` und `JayJay3071/nbt-android-auto`. Für das konkrete Fahrzeug fehlen die [M7-Nachweise](../../docs/ZIELKLAERUNG.md).

## Vorgesehener Cross-Build

Nur in einer lizenzierten SDP-Umgebung mit gesetztem `QNX_HOST` und `QNX_TARGET`. Die [Toolchain](cmake/toolchain-qnx65-x86.cmake) verwendet `qcc -V4.4.2,gcc_ntox86_cpp -lang-c++` und die x86-Archivwerkzeuge. CMake prüft den 32-Bit-Zieltyp und bindet `socket` für QNX ein.

```sh
cmake -S targets/nbt_qnx65_x86 -B build/qnx65-cross \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/targets/nbt_qnx65_x86/cmake/toolchain-qnx65-x86.cmake" \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/qnx65-cross
```
