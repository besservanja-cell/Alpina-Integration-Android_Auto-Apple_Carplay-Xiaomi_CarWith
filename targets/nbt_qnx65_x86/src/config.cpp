#include "alpina/config.hpp"

#include <cstdlib>
#include <fstream>
#include <sstream>

namespace alpina {
namespace config {

namespace {

size_t skip_ws(const std::string& text, size_t pos) {
    while (pos < text.size() && (text[pos] == ' ' || text[pos] == '\t' || text[pos] == '\r' || text[pos] == '\n')) {
        ++pos;
    }
    return pos;
}

bool find_value_pos(const std::string& text, const std::string& key, size_t& out_pos) {
    std::string needle = "\"" + key + "\"";
    size_t pos = text.find(needle);
    if (pos == std::string::npos) {
        return false;
    }
    pos = skip_ws(text, pos + needle.size());
    if (pos >= text.size() || text[pos] != ':') {
        return false;
    }
    out_pos = skip_ws(text, pos + 1);
    return out_pos < text.size();
}

bool read_bool(const std::string& text, const std::string& key, bool& out_val) {
    size_t pos = 0;
    if (!find_value_pos(text, key, pos)) {
        return false;
    }
    if (text.compare(pos, 4, "true") == 0) {
        out_val = true;
        return true;
    }
    if (text.compare(pos, 5, "false") == 0) {
        out_val = false;
        return true;
    }
    return false;
}

bool read_uint(const std::string& text, const std::string& key, uint64_t& out_val) {
    size_t pos = 0;
    if (!find_value_pos(text, key, pos)) {
        return false;
    }
    size_t end = pos;
    while (end < text.size() && text[end] >= '0' && text[end] <= '9') {
        ++end;
    }
    if (end == pos) {
        return false;
    }
    char* stop = NULL;
    unsigned long parsed = std::strtoul(text.substr(pos, end - pos).c_str(), &stop, 10);
    if (stop == NULL || *stop != '\0') {
        return false;
    }
    out_val = static_cast<uint64_t>(parsed);
    return true;
}

bool is_null_value(const std::string& text, const std::string& key) {
    size_t pos = 0;
    if (!find_value_pos(text, key, pos)) {
        return false;
    }
    return text.compare(pos, 4, "null") == 0;
}

} // namespace

bool parse_runtime_config_text(const std::string& json_text, RuntimeConfig& out_cfg, std::string& out_error) {
    RuntimeConfig cfg;
    uint64_t num = 0;
    bool flag = false;

    if (read_uint(json_text, "width", num)) {
        if (num == 0 || num > 4096) {
            out_error = "invalid display.width (expected 1..4096)";
            return false;
        }
        cfg.display_width = static_cast<uint16_t>(num);
    }
    if (read_uint(json_text, "height", num)) {
        if (num == 0 || num > 4096) {
            out_error = "invalid display.height (expected 1..4096)";
            return false;
        }
        cfg.display_height = static_cast<uint16_t>(num);
    }
    if (read_uint(json_text, "target_fps", num)) {
        if (num == 0 || num > 240) {
            out_error = "invalid display.target_fps (expected 1..240)";
            return false;
        }
        cfg.target_fps = static_cast<uint8_t>(num);
    }
    if (read_uint(json_text, "fallback_fps", num)) {
        if (num == 0 || num > 240) {
            out_error = "invalid display.fallback_fps (expected 1..240)";
            return false;
        }
        cfg.fallback_fps = static_cast<uint8_t>(num);
    }

    if (read_bool(json_text, "media_triple_press", flag)) cfg.launcher.media_triple_press = flag;
    if (read_uint(json_text, "media_press_interval_ms", num)) cfg.launcher.media_press_interval_ms = num;
    if (read_bool(json_text, "favorite_long_also_launches", flag)) cfg.launcher.favorite_long_also_launches = flag;
    if (read_bool(json_text, "allow_live_rebind_on_long_press", flag)) cfg.launcher.allow_live_rebind_on_long_press = flag;
    if (read_bool(json_text, "back_long_enabled", flag)) cfg.launcher.back_long_enabled = flag;

    if (is_null_value(json_text, "favorite_button")) {
        cfg.launcher.has_favorite_button = false;
        cfg.launcher.favorite_button = 0;
    } else if (read_uint(json_text, "favorite_button", num)) {
        if (num < hmi::MIN_FAVORITE_BUTTON || num > hmi::MAX_FAVORITE_BUTTON) {
            out_error = "invalid activation.favorite_button (expected 1..8 or null)";
            return false;
        }
        cfg.launcher.has_favorite_button = true;
        cfg.launcher.favorite_button = static_cast<uint8_t>(num);
    }

    if (read_bool(json_text, "usb_carlife_enabled", flag)) cfg.usb_carlife_enabled = flag;
    if (read_bool(json_text, "wireless_ble_wifi_enabled", flag)) cfg.wireless_ble_wifi_enabled = flag;
    if (read_bool(json_text, "pdc_reverse_camera_always_overrides", flag)) cfg.pdc_override_enabled = flag;
    if (read_bool(json_text, "menu_key_returns_to_oem_idrive", flag)) cfg.menu_override_enabled = flag;
    if (read_bool(json_text, "require_verified_backup_before_write", flag)) cfg.require_backup_before_write = flag;

    // Non-negotiable vehicle safety invariants.
    if (!cfg.pdc_override_enabled) {
        out_error = "safety violation: pdc_reverse_camera_always_overrides must remain true";
        return false;
    }
    if (!cfg.menu_override_enabled) {
        out_error = "safety violation: menu_key_returns_to_oem_idrive must remain true";
        return false;
    }

    out_cfg = cfg;
    return true;
}

bool load_runtime_config(const std::string& path, RuntimeConfig& out_cfg, std::string& out_error) {
    std::ifstream in(path.c_str());
    if (!in.is_open()) {
        out_error = "cannot open config file: " + path;
        return false;
    }
    std::ostringstream oss;
    oss << in.rdbuf();
    return parse_runtime_config_text(oss.str(), out_cfg, out_error);
}

} // namespace config
} // namespace alpina
