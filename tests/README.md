# Prüfungen auf dem Linux-Host

Alle Befehle laufen im Repository-Stamm. Voraussetzung sind [Blood 0.0.29](../docs/BLOOD_TOOLCHAIN.md) mit `verify` aus `package.lock`, die [SDL2-Bibliotheken](../packages/nbt_sim/README.md), ein C++98-Compiler, CMake ab 3.20 für die folgenden Aufrufe, Python 3.8+, Bash, GNU Coreutils, `cmp` und ShellCheck. Es wird kein Fahrzeug, Telefon oder Desktop benötigt.

```bash
set -eu
mkdir -p build
blood --frozen check
BLOOD_NO_VERDICT_CACHE=1 blood --frozen test
blood --frozen lint
blood --frozen build nbt_sim.main -o build/nbt_sim
./build/nbt_sim --replay packages/nbt_sim/examples/oem.json --headless

target=targets/nbt_qnx65_x86
host=build/nbt_qnx65_x86
cmake -S "$target" -B "$host" -DCMAKE_BUILD_TYPE=Release
cmake --build "$host" -j4
ctest --test-dir "$host" --output-on-failure
"$host/alpina_carwith_nbt" --config config/alpina_b3_nbt.example.json
"$host/alpina_carwith_nbt" --replay packages/nbt_sim/examples/oem.json
python3 tests/replay_parity.py build/nbt_sim "$host/alpina_carwith_nbt"
python3 tests/codec_parity.py "$host/alpina_codec_cases"
shellcheck scripts/*.sh tests/script_tests.sh
./tests/script_tests.sh
```

| Prüfung | Aussage |
| --- | --- |
| Blood-Tests | Die Pakete enthalten Unit- und Property-Tests, Modellprüfung, HAL-Fakes und simulierte Netzwerkfehler. Das Abschalten des Ergebniscaches erzwingt eine erneute Ausführung. |
| CTest | `alpina_parity_tests` prüft u. a. OEM-Sperren, HAL und unabhängige Golden-Vektoren. `alpina_socket_tests` prüft Signale, partielle Übertragung, Zeitlimits und Deskriptoren. Bei verfügbarem Python prüft [`alpina_probe_loopback`](probe_loopback.py) den Prozess über zwei temporäre lokale TCP-Ports. |
| [Replay-Vergleich](replay_parity.py) | Beide CLIs müssen dieselbe Aufzeichnung akzeptieren oder mit Fehlerstatus ablehnen. Auch die erwarteten Zustände im JSON werden gezielt verfälscht. |
| [Codec-Vergleich](codec_parity.py) | Aus sechs CarLife-Spuren, acht Protobuf-Nachrichten und einem synthetischen ICCOA-Frame entstehen durch Kürzung und Bitänderungen gemeinsame Testfälle. Das C++98-Testprogramm liefert Status und erneut codierte Werte. Eine temporäre Kopie der Blood-Quellen prüft dieselben Bytes mit dem [Testadapter](codec_cases.blood.in). Keine zusätzlichen Paketberechtigungen. |
| [Skriptprüfung](script_tests.sh) | Simuliertes ADB, Abbruch bei Konflikten, Aufräumen, Pfade mit Leerzeichen, Symlinks und Prüfsummen. Das [lokale Bundle](../scripts/README.md) separat mit dem Release-Binary prüfen. |

## Zusätzliche Speicherprüfungen

```bash
cmake -S targets/nbt_qnx65_x86 -B build/asan -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_CXX_FLAGS="-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all"
cmake --build build/asan -j4
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir build/asan --output-on-failure
BLOOD_NO_VERDICT_CACHE=1 blood --frozen test --asan
BLOOD_NO_VERDICT_CACHE=1 blood --frozen test --ubsan
BLOOD_NO_VERDICT_CACHE=1 blood --frozen test --release --guard
```

MemorySanitizer benötigt einen eigenen Build mit `-fsanitize=memory` und ebenfalls instrumentierter C++-Standardbibliothek. Für den portablen SIGPIPE-Pfad lässt sich ein weiterer Host-Build mit `-DALPINA_PORTABLE_SIGPIPE` in `CMAKE_CXX_FLAGS` erzwingen. Die [QNX-Toolchain](../targets/nbt_qnx65_x86/README.md) erfordert das passende lizenzierte SDP.
