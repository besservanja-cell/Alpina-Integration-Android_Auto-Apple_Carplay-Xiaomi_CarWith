#include <cstddef>
#include <cstring>
#include <iostream>
#include <string>
#include "alpina/carlife_client.hpp"
#include "alpina/config.hpp"
#include "alpina/replay.hpp"

namespace {

bool positive_decimal(const char* text, uint32_t limit, uint32_t& result) {
    result = 0;
    for (const char* c = text; *c; ++c) {
        if (*c < '0' || *c > '9') return false;
        const uint32_t digit = static_cast<uint32_t>(*c - '0');
        if (result > (limit - digit) / 10) return false;
        result = result * 10 + digit;
    }
    return result != 0;
}

bool parse_probe(int argc, char** argv, alpina::carlife_client::CarLifeProbeConfig& cfg) {
    bool host = false, cmd = false, video = false, timeout = false;
    for (int i = 2; i < argc; ++i) {
        const std::string arg(argv[i]);
        if (arg.empty()) return false;
        if (arg[0] != '-') {
            if (host) return false;
            cfg.host = arg;
            host = true;
            continue;
        }
        if (++i == argc) return false;
        uint32_t value = 0;
        if (arg == "--cmd-port" && !cmd && positive_decimal(argv[i], 65535, value)) {
            cmd = true;
            cfg.cmd_port = static_cast<uint16_t>(value);
        } else if (arg == "--video-port" && !video && positive_decimal(argv[i], 65535, value)) {
            video = true;
            cfg.video_port = static_cast<uint16_t>(value);
        } else if (arg == "--timeout-ms" && !timeout &&
                   positive_decimal(argv[i], alpina::carlife_client::MAX_PROBE_TIMEOUT_MS, value)) {
            timeout = true;
            cfg.timeout_ms = value;
        } else return false;
    }
    return cfg.cmd_port != cfg.video_port;
}

} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::strcmp(argv[1], "--version") == 0) {
        std::cout << "alpina_carwith_nbt 0.2.0 (HU_NBT / QNX 6.5.0 x86 C++98 / Xiaomi CarWith)\n";
        return 0;
    }
    if (argc == 3 && std::strcmp(argv[1], "--config") == 0) {
        alpina::config::RuntimeConfig cfg;
        std::string err;
        if (!alpina::config::load_runtime_config(argv[2], cfg, err)) {
            std::cerr << "Config FAILED: " << err << "\n";
            return 1;
        }
        std::cout << "Config OK: display=" << cfg.display_width << "x" << cfg.display_height
                  << "@" << static_cast<unsigned int>(cfg.target_fps)
                  << " media3x=" << (cfg.launcher.media_triple_press ? "on" : "off")
                  << " fav=" << (cfg.launcher.has_favorite_button ? static_cast<unsigned int>(cfg.launcher.favorite_button) : 0)
                  << " usb=" << (cfg.usb_carlife_enabled ? "on" : "off")
                  << " wireless=" << (cfg.wireless_ble_wifi_enabled ? "on" : "off")
                  << " pdc_override=on menu_override=on warning_override=on\n";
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
    if (argc >= 2 && std::strcmp(argv[1], "--probe-carlife") == 0) {
        alpina::carlife_client::CarLifeProbeConfig pcfg;
        if (!parse_probe(argc, argv, pcfg)) {
            std::cerr << "Expected one IPv4 host at most, distinct ports 1..65535 and timeout 1..120000 ms.\n";
            return 2;
        }
        alpina::carlife_client::CarLifeProbeReport report;
        std::string err;
        if (!alpina::carlife_client::run_carlife_probe(pcfg, report, err)) {
            std::cerr << "Probe FAILED: " << err << "\n";
            return 1;
        }
        std::cout << "Probe OK: version_matched=" << (report.version_matched ? "yes" : "no")
                  << " md_info=" << (report.md_info_received ? "yes" : "no")
                  << " video_init_done=" << (report.video_init_done ? "yes" : "no")
                  << " video_frames=" << report.video_frames_received
                  << " note=\"" << report.status_note << "\"\n";
        return 0;
    }
    std::cerr << "Usage: alpina_carwith_nbt --version | --config <json> | --replay <oem.json> | --probe-carlife [IPv4] [--cmd-port P] [--video-port P] [--timeout-ms MS]\n";
    return 2;
}
