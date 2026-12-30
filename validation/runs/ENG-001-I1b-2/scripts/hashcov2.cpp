// ENG-001 validation tool (validation_engineer, 2026-12-30). Not production code.
// V-04 d(ii) for hash layout 2 (BNR34, I1b): for each hashed field of the loaded package's layout, reset FX-IDLE
// (idle_warm) and advance a scripted schedule, perturb that one field through Sim::perturb_hashed_field(i) (hook 11),
// and check that state_hash() changes and that every perturbed hash differs from every other one and from the base.
// States: 0 ticks; 1,000 ticks with a pedal tap, a dyno constant_speed entry and ignition run; 3,000 ticks after
// ignition off. The field names (visit order) are listed for comparison with the contract §1 order.
// Output: JSON on stdout. Exit 0 if every check passed, 1 otherwise.
// Build (VS 2022 x64 developer shell), from the repo root, against the frozen snapshot S = build/vr1b4-src (rev 1: build/vr1b3-src):
//   cl /nologo /std:c++20 /O2 /Ob2 /DNDEBUG /EHsc /MD /fp:precise /utf-8 /DVSS_TEST_COMPONENTS=1
//      /I S/core/include /I S/third_party validation/scripts/I1b/hashcov2.cpp S/bld/on/core/vss_core.lib
//      /Fe:validation/runs/ENG-001-I1b-2/tools/hashcov2.exe /Fo:validation/runs/ENG-001-I1b-2/tools/
// Sim objects are never destroyed and the process ends with std::_Exit (same precaution as the I1a hashcov tool).
#include <cstdio>
#include <cstdlib>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "vss/sim.hpp"

using nlohmann::json;

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: hashcov2 <BNR34 package dir>\n");
        return 2;
    }
    const std::string pk = argv[1];
    json out;
    bool all = true;
    auto prep = [&](vss::Sim& s, int ticks) {
        auto r = s.load(pk);
        if (!r.ok) throw std::runtime_error("load failed");
        s.set_dt(0.001);
        std::string e;
        if (!s.reset("idle_warm", &e)) throw std::runtime_error(e);
        if (ticks > 0) {
            s.submit({100, vss::Channel::AcceleratorAnalog, 1.0});
            s.submit({200, vss::Channel::AcceleratorAnalog, 0.3});
            s.submit({300, vss::Channel::DynoMode, 2.0});
            s.submit({300, vss::Channel::DynoSetpoint, 2500.0});
            s.submit({800, vss::Channel::DynoMode, 1.0});
            s.submit({800, vss::Channel::DynoSetpoint, 50.0});
            s.submit({900, vss::Channel::KeyW, 1.0});
            if (ticks > 1000) {
                s.submit({1000, vss::Channel::DynoMode, 0.0});
                s.submit({1000, vss::Channel::AcceleratorAnalog, 0.0});
                s.submit({1000, vss::Channel::KeyW, 0.0});
                s.submit({1000, vss::Channel::Ignition, 0.0});
            }
            s.advance(ticks);
        }
    };
    out["core_build_id"] = vss::core_build_id();
    for (int ticks : {0, 1000, 3000}) {
        vss::Sim& base = *new vss::Sim;
        prep(base, ticks);
        const auto names = base.hashed_field_names();
        const auto h0 = base.state_hash();
        json rows = json::array();
        std::set<std::uint64_t> seen{h0};
        int changed = 0, distinct = 0;
        for (size_t i = 0; i < names.size(); ++i) {
            vss::Sim& s = *new vss::Sim;
            prep(s, ticks);
            if (s.state_hash() != h0) throw std::runtime_error("non-deterministic baseline");
            s.perturb_hashed_field(i);
            const auto h = s.state_hash();
            const bool ch = h != h0;
            const bool di = seen.insert(h).second;
            changed += ch;
            distinct += di;
            char buf[17];
            std::snprintf(buf, sizeof buf, "%016llx", static_cast<unsigned long long>(h));
            rows.push_back({{"i", i}, {"field", names[i]}, {"hash", buf}, {"changed", ch}, {"distinct", di}});
        }
        const bool ok = !names.empty() && changed == static_cast<int>(names.size()) &&
                        distinct == static_cast<int>(names.size());
        all = all && ok;
        out["coverage"].push_back({{"after_ticks", ticks}, {"fields", names.size()}, {"changed", changed},
                                   {"distinct", distinct}, {"pass", ok}, {"rows", rows}});
    }
    out["pass"] = all;
    std::printf("%s\n", out.dump(2).c_str());
    std::fflush(stdout);
    std::_Exit(all ? 0 : 1);
}
