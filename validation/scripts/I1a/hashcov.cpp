// ENG-001 validation tool (validation_engineer, 2026-12-29). Not production code.
// V-04 d(ii): hook 11 field coverage. For each hashed field of the current hash_layout, reset FX-PRESCRIBED (and
// again after 1,000 ticks of IN-TAP-HOLD), perturb that one field through Sim::perturb_hashed_field(i), and check
// that state_hash() changes. Also checks that every perturbed hash differs from every other one.
// V-12 b (second half): after a refused load (dup_writer), the previously loaded package stays loaded.
// Output: JSON on stdout. Exit 0 if every check passed, 1 otherwise.
// NOTE: Sim objects are heap-allocated and never destroyed, and the process ends with std::_Exit. Destroying a Sim
// after reset() crashed (0xC0000005) when this file was compiled with cl outside the project CMake build; the
// cause was not found. Reported to the lead; it does not affect the values computed before exit.
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "vss/sim.hpp"

using nlohmann::json;

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: hashcov <core/tests/packages dir>\n");
        return 2;
    }
    const std::string pk = argv[1];
    json out;
    bool all = true;

    auto prep = [&](vss::Sim& s, int ticks) {
        auto r = s.load(pk + "/prescribed");
        if (!r.ok) throw std::runtime_error("load failed");
        s.set_dt(0.001);
        std::string e;
        if (!s.reset("prescribed", &e)) throw std::runtime_error(e);
        if (ticks > 0) {
            s.submit({0, vss::Channel::AcceleratorAnalog, 0.0});
            s.submit({500, vss::Channel::AcceleratorAnalog, 1.0});
            s.submit({600, vss::Channel::AcceleratorAnalog, 0.0});
            s.submit({700, vss::Channel::KeyW, 1.0});
            s.advance(ticks);
        }
    };

    for (int ticks : {0, 1000, 650}) {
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
        const bool ok = changed == static_cast<int>(names.size()) && distinct == static_cast<int>(names.size());
        all = all && ok;
        out["coverage"].push_back({{"after_ticks", ticks}, {"fields", names.size()}, {"changed", changed},
                                   {"distinct", distinct}, {"pass", ok}, {"rows", rows}});
    }

    {
        vss::Sim& s = *new vss::Sim;
        auto r1 = s.load(pk + "/prescribed");
        const std::string id1 = s.package().id, h1 = s.package().hash;
        auto r2 = s.load(pk + "/dup_writer");
        json errs = r2.errors;
        const bool ok = r1.ok && !r2.ok && s.loaded() && s.package().id == id1 && s.package().hash == h1;
        all = all && ok;
        out["v12b_previous_kept"] = {{"first_load_ok", r1.ok}, {"dup_writer_refused", !r2.ok}, {"errors", errs},
                                     {"package_after", s.package().id}, {"hash_unchanged", s.package().hash == h1},
                                     {"pass", ok}};
    }
    out["pass"] = all;
    std::printf("%s\n", out.dump(2).c_str());
    std::fflush(stdout);
    std::_Exit(all ? 0 : 1);
}
