#include "alpina/config.hpp"
#include "json.hpp"
#include <set>

namespace alpina {
namespace config {
namespace {

using json::Value;
const size_t MAX_CONFIG = 65536;

bool range(const Value& v, uint64_t lo, uint64_t hi) {
    return v.kind == Value::Unsigned && v.number >= lo && v.number <= hi;
}

bool flag(const Value& v, bool& target) {
    if (v.kind != Value::Boolean) return false;
    target = v.number != 0;
    return true;
}

bool priority_order(const Value& v) {
    if (v.kind != Value::Array || v.items.empty() || v.items.size() > 3 ||
        v.items[0].text != "xiaomi_carwith") return false;
    std::set<std::string> names;
    for (size_t i = 0; i < v.items.size(); ++i) {
        const std::string& name = v.items[i].text;
        if (v.items[i].kind != Value::String || !names.insert(name).second ||
            (name != "xiaomi_carwith" && name != "android_auto" && name != "apple_carplay")) return false;
    }
    return true;
}

bool dual_submodules(const Value& v) {
    if (v.kind != Value::Array || v.items.size() != 2 ||
        v.items[0].kind != Value::String || v.items[1].kind != Value::String) return false;
    const std::string& a = v.items[0].text;
    const std::string& b = v.items[1].text;
    return (a == "baidu_carlife" && b == "iccoa_carlink") ||
           (b == "baidu_carlife" && a == "iccoa_carlink");
}

// A flat option is still accepted for callers of the original public parser.
// Nested options must be in their own section, never in a note or another object.
bool option(RuntimeConfig& cfg, const std::string& section, const std::string& name, const Value& v) {
    if (section.empty() || section == "display") {
        if (name == "width" || name == "height") {
            if (!range(v, 1, 4096)) return false;
            (name == "width" ? cfg.display_width : cfg.display_height) = static_cast<uint16_t>(v.number);
            return true;
        }
        if (name == "target_fps" || name == "fallback_fps") {
            if (!range(v, 1, 240)) return false;
            (name == "target_fps" ? cfg.target_fps : cfg.fallback_fps) = static_cast<uint8_t>(v.number);
            return true;
        }
    }
    if (section.empty() || section == "activation") {
        hmi::LauncherConfig& l = cfg.launcher;
        if (name == "media_triple_press") return flag(v, l.media_triple_press);
        if (name == "favorite_long_also_launches") return flag(v, l.favorite_long_also_launches);
        if (name == "allow_live_rebind_on_long_press") return flag(v, l.allow_live_rebind_on_long_press);
        if (name == "back_long_enabled") return flag(v, l.back_long_enabled);
        if (name == "media_press_interval_ms") {
            if (!range(v, 1, 60000)) return false;
            l.media_press_interval_ms = v.number;
            return true;
        }
        if (name == "favorite_button") {
            if (v.kind != Value::Null && !range(v, hmi::MIN_FAVORITE_BUTTON, hmi::MAX_FAVORITE_BUTTON)) return false;
            l.has_favorite_button = v.kind != Value::Null;
            l.favorite_button = static_cast<uint8_t>(v.number);
            return true;
        }
    }
    if (section.empty() || section == "transport") {
        if (name == "mode") return v.kind == Value::String && v.text == "dual_auto";
        if (name == "usb_carlife_enabled") return flag(v, cfg.usb_carlife_enabled);
        if (name == "wireless_ble_wifi_enabled") return flag(v, cfg.wireless_ble_wifi_enabled);
        if (name == "usb_fallback_enabled") return v.kind == Value::Boolean && v.number == 1;
        if (name == "preferred_wireless_flow")
            return v.kind == Value::String && v.text == "bluetooth_ble_discovery_then_wifi_5ghz";
    }
    if (section.empty() || section == "safety") {
        if (name == "deployer_default_mode") return v.kind == Value::String && v.text == "read_only";
        if (name == "pdc_reverse_camera_always_overrides") return flag(v, cfg.pdc_override_enabled);
        if (name == "menu_key_returns_to_oem_idrive") return flag(v, cfg.menu_override_enabled);
        if (name == "warning_always_overrides") return flag(v, cfg.warning_override_enabled);
        if (name == "require_verified_backup_before_write") return flag(v, cfg.require_backup_before_write);
    }
    if (section == "vehicle") {
        if (name == "year") return range(v, 1, 9999);
        if (name == "model" || name == "controller" || name == "expected_headunit" ||
            name == "expected_map_prefix") return v.kind == Value::String;
        if (name == "internal_wifi_verified" || name == "usb_port_verified" || name == "has_touchscreen")
            return v.kind == Value::Boolean;
    }
    if (section == "protocols") {
        if (name == "priority_order") return priority_order(v);
        if (name != "xiaomi_carwith" && name != "android_auto" && name != "apple_carplay") return false;
        bool enabled = false;
        const Value* field = v.get("enabled");
        if (!field || !flag(*field, enabled) || enabled != (name == "xiaomi_carwith")) return false;
        for (Value::Fields::const_iterator i = v.fields.begin(); i != v.fields.end(); ++i) {
            if (i->first == "enabled" || (i->first == "note" && i->second.kind == Value::String)) continue;
            if (name != "xiaomi_carwith" || i->first != "submodules" || !dual_submodules(i->second)) return false;
        }
        return true;
    }
    return false;
}

bool options(const Value& object, const std::string& section, RuntimeConfig& cfg,
             std::set<std::string>& seen, std::string& error) {
    if (object.kind != Value::Object) {
        error = "expected configuration object";
        return false;
    }
    for (Value::Fields::const_iterator i = object.fields.begin(); i != object.fields.end(); ++i) {
        const std::string& name = i->first;
        const Value& v = i->second;
        if (section.empty() && (name == "vehicle" || name == "protocols" || name == "display" ||
            name == "activation" || name == "transport" || name == "safety")) {
            if (!options(v, name, cfg, seen, error)) return false;
        } else if ((name == "notes" || name == "_comment") && v.kind == Value::String) {
            continue;
        } else if (!seen.insert(name).second || !option(cfg, section, name, v)) {
            error = "unknown, duplicate or invalid option in " + (section.empty() ? "root" : section);
            return false;
        }
    }
    return true;
}

} // namespace

bool parse_runtime_config_text(const std::string& json_text, RuntimeConfig& out_cfg, std::string& out_error) {
    out_error.clear();
    json::Reader reader(json_text);
    Value root;
    if (json_text.size() > MAX_CONFIG || !reader.read(root) || !reader.done()) {
        out_error = "invalid or oversized configuration JSON";
        return false;
    }
    RuntimeConfig cfg;
    std::set<std::string> seen;
    if (!options(root, "", cfg, seen, out_error)) return false;
    if (cfg.fallback_fps > cfg.target_fps) {
        out_error = "fallback frame rate exceeds the target";
        return false;
    }
    if (!cfg.pdc_override_enabled || !cfg.menu_override_enabled || !cfg.warning_override_enabled ||
        !cfg.require_backup_before_write) {
        out_error = "OEM overrides and verified backups are mandatory";
        return false;
    }
    if (!cfg.usb_carlife_enabled || !cfg.wireless_ble_wifi_enabled) {
        out_error = "dual_auto requires both USB and wireless";
        return false;
    }
    out_cfg = cfg;
    return true;
}

bool load_runtime_config(const std::string& path, RuntimeConfig& out_cfg, std::string& out_error) {
    std::string text;
    if (!json::read_file(path, MAX_CONFIG, text)) {
        out_error = "cannot read bounded regular config file";
        return false;
    }
    return parse_runtime_config_text(text, out_cfg, out_error);
}

} // namespace config
} // namespace alpina
