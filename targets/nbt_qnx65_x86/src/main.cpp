#include <cstddef>
#include <cstring>
#include <iostream>
#include <string>
#include "alpina/replay.hpp"

int main(int argc, char** argv) {
    if (argc == 2 && std::strcmp(argv[1], "--version") == 0) {
        std::cout << "alpina_carwith_nbt 0.1.0 (HU_NBT / QNX 6.5 x86 / Xiaomi CarWith)\n";
        return 0;
    }
    if (argc == 3 && std::strcmp(argv[1], "--replay") == 0) {
        size_t count = 0;
        std::string err;
        if (!alpina::replay::verify_oem_replay(argv[2], count, err)) {
            std::cerr << "Replay FAILED: " << err << "\n";
            return 1;
        }
        std::cout << "C++ Parity Replay OK (" << count << " events)\n";
        return 0;
    }
    std::cerr << "Usage: alpina_carwith_nbt --version | --replay <oem.json>\n";
    return 2;
}
