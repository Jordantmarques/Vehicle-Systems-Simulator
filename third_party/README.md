# Third-party code

| Library | Version | License | Files | Source | SHA-256 of `json.hpp` |
|---|---|---|---|---|---|
| nlohmann/json | 3.11.3 | MIT (`nlohmann/LICENSE.MIT`) | `nlohmann/json.hpp` (single header), `nlohmann/LICENSE.MIT` | https://github.com/nlohmann/json/releases/tag/v3.11.3 (`json.hpp` release asset) | `9bea4c8066ef4a1c206b2be5a36302f8926f7fdc6087af5d20b417d0cf103ea6` |

Used by `vss_core` (package, state and replay JSON) and `vss_cli`. Unmodified. Downloaded 2026-12-29 by the
implementation engineer for ENG-001-I1a; no account needed.

## godot-cpp (I2 toolchain, prepared under ENG-001; not used by any target yet)

| Item | Value |
|---|---|
| Library | godot-cpp (GDExtension C++ bindings), MIT (`godot-cpp/LICENSE.md`) |
| Version | tag `10.0.1-stable`, commit `7d69bf214ce5f4bd2a75ce9047f606bdd536e679` (2026-12-10, "gdextension: Sync with upstream commit 6b1d9928daae… (4.8-stable)") |
| Why not `godot-4.8-stable` | godot-cpp has no 4.8 tag or branch: since 4.5 it is versioned independently (v10) and targets Godot 4.3+ through `api_version`. 10.0.1-stable is the release synced to Godot 4.8-stable. |
| Source | `git clone --depth 1 --branch 10.0.1-stable https://github.com/godotengine/godot-cpp.git third_party/godot-cpp` |
| API | `GODOTCPP_API_VERSION=4.8` → `gdextension/extension_api-4-8.json`, SHA-256 `C0BE5E2F1EAF3243E32ACAF7BCE04C591BCAE6A6CAB1246C446DB9C6E3E81AF5`, byte-identical to `--dump-extension-api` from the installed Godot 4.8.stable.official.6b1d9928d |
| Build | `pwsh -File tools/build_godot_cpp.ps1` (CMake 4.5.2 + Ninja 1.13.2 + MSVC 19.44, Release, Python 3.13.17 for the binding generator) → `build/godot-cpp/<target>/bin/libgodot-cpp.windows.<target>.x86_64.lib` for `template_debug` and `template_release` |
| Size | about 42 MB of source (shallow clone, includes its `.git`) |

Whether godot-cpp is vendored as plain files, kept as a git submodule or ignored and fetched by script is a
repository decision for the lead; it is a full upstream clone here.
