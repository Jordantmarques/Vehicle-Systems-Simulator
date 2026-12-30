// Recorder / replay (hooks for V-07 a-d, V-12 d): record IN-TAP-HOLD with H every tick, replay headless and through
// TimeControl at synthetic frame rates and playback rates; refusal on package hash / layout mismatch.
#include <cstdio>
#include <filesystem>
#include <limits>
#include <fstream>
#include <random>
#include <sstream>

#include "test_util.hpp"
#include "vss/replay.hpp"
#include "vss/timecontrol.hpp"
#include "vss_test.hpp"

using namespace vss;

static std::string out_path(const char* name) { return std::string(VSS_BINARY_TESTS_DIR) + "/" + name; }

static std::string record_tap_hold(const char* name, std::vector<std::uint64_t>* hashes = nullptr,
                                   std::vector<EventRecord>* events = nullptr) {
    Sim sim;
    vss_test::load_fixture(sim);
    Recorder rec;
    const std::string path = out_path(name);
    std::string err;
    if (!rec.open(sim, path, 1, &err)) throw std::runtime_error(err);
    vss_test::submit_tap_hold(sim);
    for (std::int64_t i = 0; i < sim.ticks_for(10.0); ++i) {
        sim.advance(1);
        if (hashes) hashes->push_back(sim.state_hash());
    }
    rec.close();
    if (events) *events = sim.event_log().to_vector();
    return path;
}

TEST("V-07 a, b, c: headless replay reproduces H at every tick, events and theta") {
    std::vector<std::uint64_t> H;
    std::vector<EventRecord> E;
    const auto path = record_tap_hold("tap_hold.replay.jsonl", &H, &E);
    Sim sim;
    vss_test::load_fixture(sim);
    const auto r = replay_headless(sim, path);
    CHECK(r.errors.empty());
    CHECK(r.check.hashes_checked == 10000);
    CHECK_MSG(r.check.mismatches == 0, "%s", r.check.first_mismatch.c_str());
    const auto& e2 = sim.event_log();
    bool same = e2.size() == E.size();
    for (size_t i = 0; same && i < E.size(); ++i)
        same = e2[i].tick == E[i].tick && e2[i].tick_frac == E[i].tick_frac && e2[i].cyl == E[i].cyl && e2[i].kind == E[i].kind &&
               e2[i].angle == E[i].angle;
    CHECK(same);
    CHECK(sim.state_hash() == H.back());
}

TEST("V-07 a: replay through TimeControl at 30/60/144 fps, uncapped, jittered, at rates 1 and 0.1") {
    const auto path = record_tap_hold("tap_hold2.replay.jsonl");
    ReplayFile f;
    std::string err;
    CHECK(read_replay(path, f, &err));
    struct Mode { double fps; bool jitter; bool uncapped; double rate; };
    const Mode modes[] = {{30, false, false, 1}, {60, false, false, 1}, {144, false, false, 1}, {0, false, true, 1},
                          {0, true, false, 1},   {60, false, false, 0.1}, {0, true, false, 0.1}};
    for (const auto& m : modes) {
        Sim sim;
        vss_test::load_fixture(sim);
        const auto e = prepare_replay(sim, f);
        CHECK(e.empty());
        ReplayVerifier v(sim, f);
        sim.add_observer(&v);
        ManualClock clk;
        TimeControl tc(sim, clk);
        tc.set_rate(m.rate);
        std::mt19937_64 rng(12345);
        std::uniform_real_distribution<double> jit(0.005, 0.050);
        double t = 0;
        // Uncapped: frames of 0.2 ms. Ticks run past end_tick in the last frame carry no recorded hash.
        while (sim.tick() < f.end_tick) {
            const double fdt = m.jitter ? jit(rng) : m.uncapped ? 0.0002 : 1.0 / m.fps;
            t += fdt;
            clk.set(t);
            tc.frame();
        }
        sim.remove_observer(&v);
        CHECK_MSG(v.check().hashes_checked == 10000 && v.check().mismatches == 0, "fps %g jitter %d rate %g: checked %lld, %s", m.fps,
                  m.jitter, m.rate, (long long)v.check().hashes_checked, v.check().first_mismatch.c_str());
    }
}

TEST("V-07 d / V-12 d: header fields; refusal on package hash and hash_layout mismatch") {
    const auto path = record_tap_hold("tap_hold3.replay.jsonl");
    ReplayFile f;
    std::string err;
    CHECK(read_replay(path, f, &err));
    for (const char* k : {"core_build_id", "package_id", "package_version", "package_hash", "dt", "n_sub", "initial_state_id",
                          "initial_state_hash", "seed", "hash_layout"})
        CHECK_MSG(f.header.contains(k), "header lacks %s", k);
    CHECK(f.header["hash_layout"] == 1);
    Sim sim;
    vss_test::load_fixture(sim);
    {
        ReplayFile g = f;
        g.header["package_hash"] = "0000";
        const auto e = prepare_replay(sim, g);
        CHECK(!e.empty());
        CHECK(!e.empty() && e.front().find("0000") != std::string::npos && e.front().find(sim.package().hash) != std::string::npos);
    }
    {
        ReplayFile g = f;
        g.header["hash_layout"] = 2;
        const auto e = prepare_replay(sim, g);
        CHECK(!e.empty() && e.front().find("replay has 2") != std::string::npos && e.front().find("uses 1") != std::string::npos);
    }
    {
        ReplayFile g = f;
        g.header["package_version"] = "1.0.0";
        CHECK(!prepare_replay(sim, g).empty());
    }
}

TEST("V-07 c: wrapped cycle phase only jumps 720 -> 0 across wraps") {
    Sim sim;
    vss_test::load_fixture(sim);
    vss_test::submit_tap_hold(sim);
    double last = sim.state().crank.theta.cycle_phase();
    bool ok = true;
    int wraps = 0;
    for (int i = 0; i < 10000; ++i) {
        sim.advance(1);
        const double ph = sim.state().crank.theta.cycle_phase();
        if (ph < last) {
            ++wraps;
            ok = ok && (last - ph) > kFourPi * 0.8;  // a wrap, not a backward jump
        }
        last = ph;
    }
    CHECK(ok);
    CHECK(wraps > 10);
}

TEST("R6 M1: reviewer scenario, analog -0.0 at tick 10, records and replays with 0 mismatches") {
    const std::string path = out_path("neg_zero.replay.jsonl");
    {
        Sim sim;
        vss_test::load_fixture(sim);
        Recorder rec;
        std::string err;
        CHECK(rec.open(sim, path, 1, &err));
        vss_test::submit(sim, 10, Channel::AcceleratorAnalog, -0.0);
        vss_test::submit(sim, 20, Channel::AcceleratorAnalog, 0.4);
        vss_test::submit(sim, 30, Channel::AcceleratorAnalog, -0.0);
        sim.advance(300);
        rec.close();
    }
    std::ifstream in(path);
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK(text.find("\"value\":-0") == std::string::npos);  // recorded as 0, never -0
    Sim sim;
    vss_test::load_fixture(sim);
    const auto r = replay_headless(sim, path);
    CHECK(r.ok());
    CHECK(r.check.hashes_checked == 300);
    CHECK_MSG(r.check.mismatches == 0, "%s", r.check.first_mismatch.c_str());
}

TEST("R6 M2: core major version mismatch refused naming both; different build id warns") {
    const auto path = record_tap_hold("tap_hold4.replay.jsonl");
    ReplayFile f;
    std::string err;
    CHECK(read_replay(path, f, &err));
    CHECK(f.header.value("core_version", "") == core_version());
    Sim sim;
    vss_test::load_fixture(sim);
    {
        ReplayFile g = f;
        g.header["core_version"] = "7.0.0";
        const auto e = prepare_replay(sim, g);
        bool named = false;
        for (const auto& m : e) named = named || (m.find("7.0.0") != std::string::npos && m.find(core_version()) != std::string::npos);
        CHECK(named);
    }
    {
        ReplayFile g = f;
        g.header.erase("core_version");
        g.header["core_build_id"] = "vss_core 9.1.0 (other)";
        CHECK(!prepare_replay(sim, g).empty());  // version taken from the build id of an older header
    }
    {
        ReplayFile g = f;
        g.header["core_build_id"] = std::string("vss_core ") + core_version() + " (some other compiler)";
        std::vector<std::string> warn;
        CHECK(prepare_replay(sim, g, &warn).empty());
        CHECK(warn.size() == 1 && warn[0].find("core_build_id differs") != std::string::npos);
    }
}

TEST("R6 L1: a replay that runs ticks but checks no hash fails") {
    const std::string path = out_path("no_hash.replay.jsonl");
    {
        Sim sim;
        vss_test::load_fixture(sim);
        Recorder rec;
        CHECK(rec.open(sim, path, 100));
        sim.advance(50);  // fewer ticks than hash_every: no hash record
        rec.close();
    }
    Sim sim;
    vss_test::load_fixture(sim);
    const auto r = replay_headless(sim, path);
    CHECK(r.check.hashes_checked == 0);
    CHECK(!r.ok());
    CHECK(!r.errors.empty() && r.errors.back().find("checked no hash") != std::string::npos);
}

TEST("R6 L4: header carries n_sub_source, lambda_max, test_switches; hash records carry hash_layout") {
    const std::string path = out_path("l4.replay.jsonl");
    {
        Sim sim;
        vss_test::load_fixture(sim);
        CHECK(sim.set_n_sub(1));
        sim.set_test_switches({"--no-limiter"});
        Recorder rec;
        CHECK(rec.open(sim, path, 10));
        sim.advance(20);
        rec.close();
    }
    std::ifstream in(path);
    std::string first, second, line;
    std::getline(in, first);
    while (std::getline(in, line))
        if (line.find("\"hash\"") != std::string::npos) {
            second = line;
            break;
        }
    const auto h = nlohmann::json::parse(first);
    CHECK(h["n_sub"] == 1 && h["n_sub_source"] == "override");
    CHECK(h.contains("lambda_max") && h["lambda_max"] == 5.0);  // I1b: 1/tau of the test speed source
    CHECK(h["test_switches"].size() == 1 && h["test_switches"][0] == "--no-limiter");
    CHECK(nlohmann::json::parse(second)["hash_layout"] == 1);
    Sim sim;
    vss_test::load_fixture(sim);
    const auto r = replay_headless(sim, path);
    CHECK(r.ok() && r.check.hashes_checked == 2);
    CHECK(sim.n_sub() == 1 && std::string(sim.n_sub_source()) == "override");
    CHECK(sim.test_switches().size() == 1);
}

TEST("R6 L6: set_dt refuses dt <= 0 and non-finite values") {
    Sim sim;
    vss_test::load_fixture(sim);
    CHECK(!sim.set_dt(0.0));
    CHECK(!sim.set_dt(-0.001));
    CHECK(!sim.set_dt(std::numeric_limits<double>::infinity()));
    CHECK(!sim.set_dt(std::numeric_limits<double>::quiet_NaN()));
    CHECK(sim.dt() == 0.001);
    CHECK(sim.set_dt(0.0005) && sim.dt() == 0.0005);
}

VSS_TEST_MAIN
