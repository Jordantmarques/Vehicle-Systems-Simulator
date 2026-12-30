// Recorder and replay (ADR-001 §7.1, contract C2.11 §3.3): JSON lines.
//   line 1: header {format:"vss.replay", format_version, core_version, core_build_id, package_id, package_version,
//                   package_hash, hash_layout, dt, n_sub, n_sub_source, lambda_max, test_switches, initial_state_id,
//                   initial_state_hash, seed, start_tick}
//   body:   {"tick":k,"channel":"...","value":v} for every command, in submission order
//           {"tick":k,"hash_layout":1,"hash":"<16 hex>"} = H(k) after tick k, when (k + 1) % hash_every == 0
//   last:   {"end_tick":N} = ticks completed when recording stopped
// Compatibility (ADR-001 §7.2, R6 M2): refused on a different hash_layout, replay format major, core major version,
// package id, package major version or package hash, naming both values; a different core_build_id is a warning.
#pragma once
#include <cstdint>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "vss/sim.hpp"

namespace vss {

inline constexpr const char* kReplayFormatVersion = "0.2.0";
const char* core_version();  // MAJOR.MINOR.PATCH of vss_core

class Recorder : public TickObserver {
public:
    // Starts recording from the sim's current state. Registers itself as an observer.
    bool open(Sim& sim, const std::string& path, int hash_every = 100, std::string* error = nullptr);
    void close();  // writes the end_tick line and unregisters
    ~Recorder() override { close(); }

    void on_commands(std::int64_t tick, const std::vector<InputCommand>& cmds) override;
    void on_tick_end(std::int64_t tick) override;

private:
    Sim* sim_ = nullptr;
    std::ofstream out_;
    int hash_every_ = 100;
};

struct ReplayFile {
    nlohmann::json header;
    std::vector<InputCommand> commands;            // in recorded order
    std::map<std::int64_t, std::uint64_t> hashes;  // tick -> H(tick)
    std::int64_t end_tick = -1;
    std::int64_t start_tick() const { return header.value("start_tick", std::int64_t{0}); }
};

bool read_replay(const std::string& path, ReplayFile& out, std::string* error);

// Refusals (returned) and warnings (appended to *warnings) for this header against the loaded package and build.
std::vector<std::string> replay_compatibility(const Sim& sim, const nlohmann::json& header,
                                              std::vector<std::string>* warnings = nullptr);

// Prepares the sim for a replay: checks compatibility, applies dt, seed, n_sub and test switches from the header,
// resets to the initial state, checks the initial state hash and submits every command. Returns refusals.
std::vector<std::string> prepare_replay(Sim& sim, const ReplayFile& f, std::vector<std::string>* warnings = nullptr);

struct ReplayCheck {
    std::int64_t hashes_checked = 0;
    std::int64_t mismatches = 0;
    std::string first_mismatch;
};

// Observer that compares H(k) against the recorded hashes while ticks run (any driver: headless or TimeControl).
class ReplayVerifier : public TickObserver {
public:
    ReplayVerifier(Sim& sim, const ReplayFile& f) : sim_(sim), f_(f) {}
    void on_tick_end(std::int64_t tick) override;
    const ReplayCheck& check() const { return c_; }

private:
    Sim& sim_;
    const ReplayFile& f_;
    ReplayCheck c_;
};

struct ReplayResult {
    std::vector<std::string> errors;    // refusals and failures; empty on success
    std::vector<std::string> warnings;  // e.g. a different core_build_id
    ReplayCheck check;
    std::int64_t ticks = 0;
    bool ok() const { return errors.empty() && check.mismatches == 0; }
};

// Fails a replay that ran ticks but checked no hash (R6 L1). Appends to r.errors.
void require_hashes(ReplayResult& r);

// Headless replay: prepare, run to end_tick, verify.
ReplayResult replay_headless(Sim& sim, const std::string& path);

}  // namespace vss
