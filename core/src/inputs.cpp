#include "vss/inputs.hpp"

#include <algorithm>

namespace vss {

static const char* const kNames[] = {"in.key_w",     "in.accelerator_analog", "in.ignition",     "in.dyno_mode",
                                     "in.dyno_setpoint", "release_all",       "focus_lost",      "focus_regained",
                                     "device_disconnected"};

const char* channel_name(Channel c) { return kNames[static_cast<int>(c)]; }

bool parse_channel(const std::string& name, Channel& out) {
    for (int i = 0; i < static_cast<int>(sizeof(kNames) / sizeof(kNames[0])); ++i) {
        if (name == kNames[i]) {
            out = static_cast<Channel>(i);
            return true;
        }
    }
    return false;
}

PedalTickResult pedals_apply_tick(PedalState& s, int& ignition, const std::vector<InputCommand>& cmds, double dt) {
    PedalTickResult r;
    const double r_up = dt / kKeyRampUpTime;
    const double r_dn = dt / kKeyRampDownTime;

    // Index of the first release in this tick, if any (C2.8 §3.2): release_all, and focus_lost and device_disconnected
    // as implied release_all. A further release in the same tick is a no-op.
    auto is_release = [](Channel c) {
        return c == Channel::ReleaseAll || c == Channel::FocusLost || c == Channel::DeviceDisconnected;
    };
    std::ptrdiff_t rel = -1;
    for (size_t i = 0; i < cmds.size() && rel < 0; ++i)
        if (is_release(cmds[i].channel)) rel = static_cast<std::ptrdiff_t>(i);

    auto key_command = [&](bool v, bool release_tick, bool& pressed_this_tick) {
        const bool edge = v && !s.key_raw;
        s.key_raw = v ? 1 : 0;
        if (edge) {
            s.key_latched = 0;  // a new key-down edge re-arms the key
            s.key_down = 1;
            s.deferred_release = 0;
            pressed_this_tick = true;
            return;
        }
        if (!v && s.key_down && !s.key_latched) {
            // Edge latch: a press and release in the same tick keep the press for that tick.
            // In a release tick the press only takes effect next tick, so its release is deferred too.
            // 1 = release applies at the start of the next tick; 2 = the press applies next tick and the
            // release the tick after (press re-armed and released inside a release tick).
            if (release_tick) s.deferred_release = 2;
            else if (pressed_this_tick) s.deferred_release = 1;
            else s.key_down = 0;
        }
    };

    if (rel >= 0) {
        // Release tick: p = 0 for the whole tick; ramp bypassed and reset; every source latched off.
        r.release_tick = true;
        for (std::ptrdiff_t i = 0; i < rel; ++i) {  // discarded, but the raw key and ignition are still tracked
            const auto& c = cmds[static_cast<size_t>(i)];
            if (c.channel == Channel::KeyW) s.key_raw = c.value != 0.0 ? 1 : 0;
            if (c.channel == Channel::Ignition) ignition = static_cast<int>(c.value);
        }
        s.ramp = 0.0;
        s.key_down = 0;
        s.deferred_release = 0;
        s.key_latched = 1;
        s.analog_latched = 1;
        s.analog_applied = 0.0;
        s.analog_carry = 0.0;
        bool pressed = false;
        for (size_t i = static_cast<size_t>(rel) + 1; i < cmds.size(); ++i) {
            const auto& c = cmds[i];
            switch (c.channel) {
                case Channel::KeyW: key_command(c.value != 0.0, true, pressed); break;  // edge re-arms, effect next tick
                case Channel::AcceleratorAnalog:
                    if (s.analog_latched) {
                        if (c.value < kAnalogRearmBelow) {
                            s.analog_latched = 0;
                            s.analog_carry = c.value;  // applies from the next tick
                        }
                    } else {
                        s.analog_carry = c.value;  // last value, not the peak, in a release tick
                    }
                    break;
                case Channel::Ignition: ignition = static_cast<int>(c.value); break;
                default: break;
            }
        }
        r.p = 0.0;
        return r;
    }

    // Normal tick. A release deferred by the edge latch applies now.
    if (s.deferred_release == 1) {
        s.deferred_release = 0;
        s.key_down = 0;
    } else if (s.deferred_release == 2) {
        s.deferred_release = 1;
    }
    bool pressed = false;
    bool got_analog = false;
    double peak = 0.0, last = 0.0;
    for (const auto& c : cmds) {
        switch (c.channel) {
            case Channel::KeyW: key_command(c.value != 0.0, false, pressed); break;
            case Channel::AcceleratorAnalog: {
                bool accept = true;
                if (s.analog_latched) {
                    if (c.value < kAnalogRearmBelow) s.analog_latched = 0;  // the re-arming value is itself applied
                    else accept = false;
                }
                if (accept) {
                    peak = got_analog ? std::max(peak, c.value) : c.value;
                    last = c.value;
                    got_analog = true;
                }
                break;
            }
            case Channel::Ignition: ignition = static_cast<int>(c.value); break;
            default: break;
        }
    }
    if (got_analog) {
        s.analog_applied = peak;   // peak hold within the tick
        s.analog_carry = last;     // last value applies from the next tick
    } else {
        s.analog_applied = s.analog_latched ? 0.0 : s.analog_carry;
    }
    if (s.key_latched) s.key_down = 0;
    s.ramp = s.key_down ? std::min(1.0, s.ramp + r_up) : std::max(0.0, s.ramp - r_dn);
    r.p = std::max(s.analog_applied, s.ramp);
    return r;
}

}  // namespace vss
