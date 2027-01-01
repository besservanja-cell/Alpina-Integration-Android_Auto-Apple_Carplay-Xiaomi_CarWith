#ifndef ALPINA_CONFIG_HPP
#define ALPINA_CONFIG_HPP

#include <stdint.h>
#include <string>
#include "alpina/idrive_hmi.hpp"

namespace alpina {
namespace config {

struct RuntimeConfig {
    uint16_t display_width;
    uint16_t display_height;
    uint8_t target_fps;
    uint8_t fallback_fps;
    hmi::LauncherConfig launcher;
    bool usb_carlife_enabled;
    bool wireless_ble_wifi_enabled;
    bool pdc_override_enabled;
    bool menu_override_enabled;
    bool warning_override_enabled;
    bool require_backup_before_write;

    RuntimeConfig()
        : display_width(1280),
          display_height(480),
          target_fps(60),
          fallback_fps(30),
          usb_carlife_enabled(true),
          wireless_ble_wifi_enabled(true),
          pdc_override_enabled(true),
          menu_override_enabled(true),
          warning_override_enabled(true),
          require_backup_before_write(true) {}
};

/// Parse a bounded JSON vehicle config (e.g. `config/alpina_b3_nbt.example.json`)
/// and strictly enforce safety invariants (PDC/MENU overrides, valid favorite button 1..8).
bool load_runtime_config(const std::string& path, RuntimeConfig& out_cfg, std::string& out_error);
bool parse_runtime_config_text(const std::string& json_text, RuntimeConfig& out_cfg, std::string& out_error);

} // namespace config
} // namespace alpina

#endif // ALPINA_CONFIG_HPP
