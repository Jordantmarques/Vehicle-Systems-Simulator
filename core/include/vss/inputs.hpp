// Input channels and events (contract C2.7 §3.2, ADR-001 §6) and the per-tick pedal algorithm.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace vss {

enum class Channel : std::uint8_t {
    KeyW = 0,            // in.key_w (bool as 0/1), raw key state from the adapter
    AcceleratorAnalog,   // in.accelerator_analog, 0..1, applied directly (no ramp)
    Ignition,            // in.ignition: 0 off, 1 start, 2 run
    DynoMode,            // in.dyno_mode (no consumer in I1a)
    DynoSetpoint,        // in.dyno_setpoint (no consumer in I1a)
    ReleaseAll,          // release_all
    FocusLost,           // implied release_all at its stamped tick (C2.8); a duplicate release in the tick is a no-op
    FocusRegained,       // recorded event, no effect by itself
    DeviceDisconnected,  // implied release_all at its stamped tick (C2.8)
};

const char* channel_name(Channel c);
bool parse_channel(const std::string& name, Channel& out);

struct InputCommand {
    std::int64_t tick = 0;  // index of the tick in which it applies
    Channel channel = Channel::KeyW;
    double value = 0.0;
};

// Pedal state carried from one tick to the next. Every field is hashed (C2.7 §1, field group 11).
struct PedalState {
    std::uint8_t key_raw = 0;           // raw in.key_w, tracked at all times (key-down edge detection)
    std::uint8_t key_down = 0;          // logical key state driving the ramp
    double ramp = 0.0;                  // key ramp value 0..1
    std::uint8_t deferred_release = 0;  // edge latch: release deferred to the next tick
    double analog_applied = 0.0;        // analog value applied in the last tick
    double analog_carry = 0.0;          // analog value that applies from the next tick (last value received)
    std::uint8_t analog_latched = 0;    // re-arm state: 1 = latched off until a value < 0.05 arrives
    std::uint8_t key_latched = 0;       // release latch: 1 = key latched off until a new key-down edge
};

inline constexpr double kKeyRampUpTime = 0.15;    // s, 0 -> 1
inline constexpr double kKeyRampDownTime = 0.10;  // s, 1 -> 0
inline constexpr double kAnalogRearmBelow = 0.05;

struct PedalTickResult {
    double p = 0.0;  // driver.accelerator for this tick
    bool release_tick = false;
};

// Applies the commands stamped for one tick (in submission order) and advances the ramp once.
// `ignition` is updated from in.ignition commands. Channels without a pedal meaning are ignored here.
PedalTickResult pedals_apply_tick(PedalState& s, int& ignition, const std::vector<InputCommand>& cmds, double dt);

}  // namespace vss
