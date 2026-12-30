// ENG-001 validation tool (validation_engineer, 2026-12-30). Not production code.
// V-14 a and d (API half), V-14 i: after a refused load, the previously loaded package stays loaded with the same id
// and package hash (ADR-001 §2 "On failure the previous package (if any) and its state stay loaded").
// For each previous package (the test package `prescribed` and BNR34) and each negative package, a fresh Sim loads
// the previous package, then the negative one; the second load must fail and loaded(), id and hash must be unchanged.
// Output: JSON on stdout. Exit 0 if every check passed, 1 otherwise.
// Build (VS 2022 x64 developer shell), from the repo root, against the frozen snapshot S = build/vr1b4-src (rev 1: build/vr1b3-src):
//   cl /nologo /std:c++20 /O2 /Ob2 /DNDEBUG /EHsc /MD /fp:precise /utf-8 /DVSS_TEST_COMPONENTS=1
//      /I S/core/include /I S/third_party validation/scripts/I1b/pkgkeep.cpp S/bld/on/core/vss_core.lib
//      /Fe:validation/runs/ENG-001-I1b-2/tools/pkgkeep.exe /Fo:validation/runs/ENG-001-I1b-2/tools/
// Sim objects are never destroyed and the process ends with std::_Exit (same precaution as the I1a hashcov tool).
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "vss/sim.hpp"

using nlohmann::json;

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: pkgkeep <core/tests/packages dir> <BNR34 package dir>\n");
        return 2;
    }
    const std::string tp = argv[1], bnr = argv[2];
    const std::vector<std::string> prev = {tp + "/prescribed", bnr};
    const std::vector<std::string> neg = {"no_speed_source", "two_speed_sources", "declared_mismatch", "fault_writer",
                                          "dyno_without_mv"};
    json out = {{"core_build_id", vss::core_build_id()}, {"cases", json::array()}};
    bool all = true;
    for (const auto& p : prev) {
        for (const auto& n : neg) {
            vss::Sim& s = *new vss::Sim;
            const auto r1 = s.load(p);
            const std::string id1 = s.package().id, h1 = s.package().hash;
            const auto r2 = s.load(tp + "/" + n);
            const bool ok = r1.ok && !r2.ok && s.loaded() && s.package().id == id1 && s.package().hash == h1;
            all = all && ok;
            out["cases"].push_back({{"previous", p}, {"previous_id", id1}, {"previous_hash", h1},
                                    {"previous_load_ok", r1.ok}, {"negative", n}, {"refused", !r2.ok},
                                    {"errors", r2.errors}, {"loaded_after", s.loaded()},
                                    {"id_after", s.package().id}, {"hash_unchanged", s.package().hash == h1},
                                    {"pass", ok}});
        }
    }
    out["pass"] = all;
    std::printf("%s\n", out.dump(2).c_str());
    std::fflush(stdout);
    std::_Exit(all ? 0 : 1);
}
