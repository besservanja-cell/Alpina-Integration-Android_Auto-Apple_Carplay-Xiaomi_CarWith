# `targets/nbt_qnx65_x86` – Phase B Zielplattform (C++98)

Zielverzeichnis für die Portierung auf das reale **BMW NBT / iDrive 4 (QNX SDP 6.5.0 auf 32-bit x86, GCC 4.4.2)** im Alpina B3 (2013) – Meilensteine **M7–M9** in [`docs/PLAN.md`](../../docs/PLAN.md).

## Umgesetzt in M8 (portabler C++98-Kern & Parity-Suite)
Strikter **C++98-Standard** (`-std=c++98 -Wall -Wextra -Werror -pedantic`), 32-bit-sicher, ohne externe Abhängigkeiten – direkt passend für **QNX SDP 6.5.0 (`-V4.4.2,gcc_ntox86_cpp -lang-c++`)** laut `valinet/nbt-aacp`:
- **`include/alpina/core.hpp` & `src/core.cpp`:** 1-zu-1-Portierung von `packages/core` (`SessionState`, `SessionEvent`, `InputEvent`, HAL-Interfaces `IDisplay`/`IAudioOut`/`IMicIn`/`IInputSource`/`IClock`/`ILog`, `Session::next`/`dispatch`/`present`/`play` mit sofortigem `PDC`/`Reverse`/`Warning`/`MENU`-Vorrang).
- **`include/alpina/idrive_hmi.hpp` & `src/idrive_hmi.cpp`:** 1-zu-1-Portierung von `packages/idrive_hmi` (`Rotary`/`Dpad`, `translate`, `handle`, `poll`).
- **`include/alpina/carwith.hpp` & `src/carwith.cpp`:** Gemeinsame iDrive-Pipeline (`InputMode`, auf `0..1279 × 0..479` geklemmter `Cursor`, native CarLife-4.0-HardKey-Codes `6`/`7`/`14`/`15`/`16`/`20–24`/`31`/`33`, `decode_pcm_i16`), exaktes Baidu-CarLife-4.0-Framing (8-Byte `>HHI`, 12-Byte `>III` `len/ts/msg_type`, Hex-IDs `0x18001..0x68008`) sowie ICCOA-CarLink-Wireless (`WifiHandover::validate`, `IccoaDecoder`, `encode_iccoa_input`).
- **`include/alpina/carlife_pb.hpp` & `src/carlife_pb.cpp`:** Strikte C++98-Portierung von `packages/proto_carwith/carlife_pb.blood` (Varint/Field-Codec, `ProtocolVersion`, `VideoFormat`, `TouchPoint`, `CarHardKey`, `DeviceInfo`, `FeatureInt`-Map).
- **`include/alpina/config.hpp` & `src/config.cpp`:** Laufzeit-JSON-Konfigurationsloader (`RuntimeConfig`) für [`config/alpina_b3_nbt.example.json`](../../config/alpina_b3_nbt.example.json); erzwingt Sicherheitsinvarianten (`pdc_reverse_camera_always_overrides == true`, `menu_key_returns_to_oem_idrive == true`, `favorite_button` in `1..8` oder `null`, gültige Display-Maße).
- **`include/alpina/carlife_client.hpp` & `src/carlife_client.cpp`:** POSIX-TCP-CarLife-4.0-Probe (`connect_tcp_timed`, `select()`, behandelt `MD_PROTOCOL_MATCH`, `MD_INFO`, `MD_FEATURE_REQUEST`, `VIDEO_ENCODER_INIT_DONE`, `VIDEO_FRAME`, `VIDEO_HEARTBEAT` und drainiert beide Sockets sauber bei EOF; `QNXNTO` linkt gegen `socket`).
- **`include/alpina/qnx_hal.hpp` & `src/qnx_hal_stub.cpp`:** QNX-6.5-HAL-Adapter-Stubs mit den belegten `HU_NBT`-Konstanten aus `valinet/nbt-aacp`:
  - Video/Fenster: `/lib/libnmsdk.so`, `/lib/libKD.so` (`NvKdLaunch`), `/opt/sys/lib/libwal_nvidia.so` (`CNvVideoBase`/`INvVideo`, `VideoDecode` Methode 6, `WalHmiInterface::setZOrder`, Fenster `1024=EARLYVIDEO` / `1052=VIDEO`, Stream `-28`, Z-Order `64`/`256`/`300`) inkl. **`wal::WalListener`-Kamera-Interlock** (`set_oem_video_active`) gegen beobachtete Headunit-Resets bei unsicheren Stream-Übergängen.
  - Audio: BMW Audiomanager / A2I `input_multich_0` (44,1 kHz, 16-bit, 8ch, gegated auf Quelle `0xF3` Online Entertainment; `input_stereo_1` `0xF6`, TTS-Interrupt `input_stereo_3` `0xB8`).
  - Input/IPC: MOST-`nbt_knob`-Muster, `/fs/ram3/nbt-aa-native/input.fifo`, `700 ms` BackLong-Schwelle, `sensors.PDCStatus` (`1`/`2`), `/fs/ram3/nbt-aa-pdc`, `/fs/ram3/nbt-aa-gear` (`2`=Rückwärts), `/fs/ram3/nbt-aa-hidden` + POSIX-`clock_gettime(CLOCK_MONOTONIC)`.
- **`include/alpina/replay.hpp`, `src/replay.cpp` & `src/main.cpp`:** CLI `alpina_carwith_nbt` (`--version`, `--config <json>`, `--replay <oem.json>`, `--probe-carlife [host] [--cmd-port P] [--video-port P] [--timeout-ms MS]`).
- **`tests/parity_tests.cpp`:** 9 Parity-Tests inkl. CarLife-4.0-Media-Header-Byteprüfung (`>III`), nativer Rotary-Codes, 3× `MEDIA` / Favoritentasten `1–8`, Protobuf-Golden-Vector, JSON-Config-Sicherheitsprüfungen, POSIX-TCP-Loopback-Test (`fork()` + `waitpid()`), Z-Order-Wechsel, Kamera-Stream-Interlock, `0xF3`-Audio-Gating und vollständigem 19-Ereignis-Replay gegen `packages/nbt_sim/examples/oem.json` (identisch mit Blood `nbt_sim`).
- **`cmake/toolchain-qnx65-x86.cmake`:** Cross-Compile-Toolchain-Vorlage für ein legitim installiertes QNX-6.5.0-SDP (`QNX_HOST`, `QNX_TARGET`, `-V4.4.2,gcc_ntox86_cpp -lang-c++`; Laufzeitlibs `-lsocket -lm -lusbdi`; optionale lokale HMI-Libs `/opt/hmi/lib/libAppFramework.A.so` & `libCoreFramework.A.so`, niemals committen).
- **[`scripts/package_nbt_bundle.sh`](../../scripts/package_nbt_bundle.sh):** Erstellt das Deploy-Bundle mit deterministischer `SHA256SUMS`-Datei.

## Bauen & Prüfen (Linux-Host)
```bash
cmake -S targets/nbt_qnx65_x86 -B build/nbt_qnx65_x86 -DCMAKE_BUILD_TYPE=Release
cmake --build build/nbt_qnx65_x86 -j
ctest --test-dir build/nbt_qnx65_x86 --output-on-failure
./build/nbt_qnx65_x86/alpina_carwith_nbt --config config/alpina_b3_nbt.example.json
./build/nbt_qnx65_x86/alpina_carwith_nbt --replay packages/nbt_sim/examples/oem.json
./scripts/package_nbt_bundle.sh build/nbt_qnx65_x86/alpina_carwith_nbt build/nbt_bundle
```

## Noch offen vor dem Einsatz im Fahrzeug (M7–M9)
- Legitimes QNX-6.5-SDP-Cross-Compile (`-DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-qnx65-x86.cmake`).
- Anbindung der `#ifdef __QNXNTO__`-Stellen an `/lib/libnmsdk.so`, `/opt/sys/lib/libwal_nvidia.so`, BMW A2I / `MOST` (`nbt_knob`) und realen USB-/WLAN-Transport.
- Offene Fahrzeugnachweise in [`docs/ZIELKLAERUNG.md`](../../docs/ZIELKLAERUNG.md) (`NEXT`/`HU_NBT`-Bestätigung, internes WLAN, autorisierter Transferweg).

## Referenzprojekte
- `valinet/nbt-aacp` (`docs/DECODER.md`, `docs/FORK-CHANGES.md`)
- `JayJay3071/nbt-android-auto` (baut seit 8. Dezember 2026 auf Valentins Fork auf)
