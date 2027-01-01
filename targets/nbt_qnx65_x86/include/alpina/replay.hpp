#ifndef ALPINA_REPLAY_HPP
#define ALPINA_REPLAY_HPP

#include <cstddef>
#include <string>

namespace alpina {
namespace replay {

/// Parse a bounded JSON v1 replay file (e.g. `packages/nbt_sim/examples/oem.json`),
/// drive `alpina::core::Session` + `alpina::hmi::handle`, and verify parity on every event.
bool verify_oem_replay(const std::string& path, size_t& out_event_count, std::string& out_error);

} // namespace replay
} // namespace alpina

#endif // ALPINA_REPLAY_HPP
