# Asset credits

Status: draft, updated 2026-12-31 (ENG-001-ART4). The cleaned body was approved by the user on 2026-12-30, and the engine-bay additions (ENG-001-M5, ART3) on 2026-12-30 (project/DECISIONS.md "Engine bay (G-BAY, task M5)"). The body export is `art/export/bnr34_body.glb`. The same text goes in the app's About screen.

## 3D models

### Nissan Skyline R34 GT-R body (base for the vehicle shell)

- Title: "Nissan Skyline R34 GT-R"
- Author: tikiteyboo (confirmed by the user against the download page, 2026-12-29)
- Source: Blend Swap, https://www.blendswap.com/blend/21982 (license file inside the download names it Blend #92438)
- License: Creative Commons Attribution 3.0 Unported (CC BY 3.0), https://creativecommons.org/licenses/by/3.0/, per the license file shipped with the download. (The web page currently shows CC BY 4.0.)
- Changes made (ENG-001-M3, details in `art/ENG-001_model_cleanup.md`): re-scaled to the real car (body width -3.3 %, height +4.4 % relative to a length match), wheels narrowed laterally and re-placed at the reference tracks, de-badged (Nissan, GT-R, SKYLINE, wheel-cap logos), doors / hood / trunk split with hinge pivots, decimated to three LODs, interior stand-in added, materials replaced, packed third-party images removed. The NISMO S-tune bodywork is kept (user approved).
- Further changes (ENG-001-M5 / ART3, 2026-12-30, and ENG-001-ART4, 2026-12-31; details in `art/ENG-001_engine_bay.md`): original engine-bay additions modelled in code: a bay liner (inner fender aprons, suspension towers, wheel tubs, undertray, lower firewall, radiator support, hood-hinge bracket), display-only hood hinge arms, pick proxies (bay volume following the hood underside, body hull) and an engine mount point.
- Credit line (About screen and repository):

  > "Nissan Skyline R34 GT-R" by tikiteyboo (Blend Swap #92438), CC BY 3.0 (https://creativecommons.org/licenses/by/3.0/), modified (scaled, de-badged, split, decimated, interior stand-in and engine bay added).

- Not covered by this license: Nissan, Skyline and GT-R names, logos and badges (trademarks of Nissan Motor Co.). Badges are removed from the model; the names are used only to describe the real car this educational simulator explains.
- Not redistributed: the source .blend stays in `art/source/` (git-ignored). Images packed in it (a blueprint, a photo, two logos, an environment texture) are third-party material of unknown origin and are stripped from anything we commit or export.

## Third-party code

- nlohmann/json 3.11.3 (MIT): see `third_party/README.md`.
- godot-cpp 10.0.1-stable, commit 7d69bf2 (MIT): git submodule at third_party/godot-cpp.
- three.js r147 (MIT), mockup only: design/mockup/vendor/VENDOR.md.
