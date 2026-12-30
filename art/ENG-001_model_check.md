# ENG-001-M2 | Model check: BlendSwap "Nissan Skyline R34 GT-R"

Owner: technical_artist (session vss-build). Date: 2026-12-29. Status: inspection only. Nothing converted for the app. The source file in art/source/ was not modified (SHA-256 checked before and after copying).

## Source and license

| Item | Value |
|---|---|
| File | `art/source/Nissan Skyline R34 GT-R/newSKYLINE.blend`, 57,780,636 bytes, SHA-256 `742bf077fc0df42b43852d31cc480433d8d28de2263ac7b49e54f32f08782aee` |
| License file | `art/source/Nissan Skyline R34 GT-R/92438 - LICENSE.html`: "Blend #92438: Nissan Skyline R34 GT-R. Released under **Creative Commons Attribution 3.0**". Requirement stated there: "You must mention the author of this blend in your copies and derivative works." |
| Author | **tikiteyboo** (from the BlendSwap page https://www.blendswap.com/blend/21982, read 2026-12-29). The license file does not name the author. #92438 is the ID inside the downloaded license file; 21982 is the ID in the current page URL. Same title, same description text, upload date 2018-09-03 on both, so I treat them as the same blend. **Confirm**: the user can check the author name on the page they downloaded from. |
| License discrepancy | The web page shows "CC-BY 4.0"; the file shipped with the download says CC BY 3.0. Per the lead, we follow the file: **CC BY 3.0** (https://creativecommons.org/licenses/by/3.0/). Both allow modification and redistribution with attribution. CC BY 3.0 also asks that adaptations be identified as such (credit line below says "modified"). |
| Made with | Blender 2.79, Cycles (license file) |

## Opening in Blender 5.3.1 (2.79 → 5.3)

- Opened headless (`blender -b`) without errors. One versioning warning: `Region type 4 missing in space type "Info" - removing region` (UI layout only, harmless).
- Scene units: **none** (unit system NONE, scale 1.0). Axes: length along **Y, front at −Y**, width along X, height along Z. Ground = tyre bottoms at Z = −1.2993.
- Materials are Cycles node materials and load as node trees. In EEVEE (5.3) the paint, rubber, lights and wheels render plausibly. The glass is transparent and **there is no interior or floor pan**, so the windows show black or the studio floor through the car (visible in the renders). In the app the glass needs an interior or a dark backing.
- The file's own render setup (Cycles, a tunnel environment, a large backdrop dome and arrays of light panels: `Plane.003`, `Plane.013`, `Plane.014`, image `TunnelV2_4.png`) was excluded from measurement and replaced by a neutral studio for the review renders.
- Twelve helper objects are hidden in the source file (shrinkwrap targets, a sphere and planes); they were not counted.

## Originality evidence (game-rip check)

- **Low risk, confirmed by the file.** Live modifier stacks on almost every part (Mirror, Subdivision Surface at viewport level 1–4 / render 2–4, Solidify, Shrinkwrap, Array + Curve for rubber trims and wiper blades), curve objects used as seam guides, and a packed blueprint reference image. Ripped game meshes arrive triangulated with modifiers applied; this file is a hand-built subdivision model.
- The packed reference images are **third-party material** and must never be redistributed: `SkylineR34.png` (a line-drawing blueprint of a **NISMO S-tune V·spec II**, origin unknown, 1703×1680), `gtr-front-s2.jpg` (a photo, 800×600, origin unknown), `GT-R-logo-...-seeklogo.com.png` (a logo from a logo website), `Nissan-logo-2013-1440x900.png` (Nissan's 2013 logo, wrong era for a 2000 car), `TunnelV2_4.png` (environment texture, origin unknown).

## Real dimensions vs data/BNR34.reference.json

Scale is unknown (no units). Two scale choices: matched to overall length (s_L = 4.600 m / 9.4997 = 0.48423 m per unit) and matched to wheelbase (s_WB = 2.665 m / 5.4894 = 0.48548 m per unit). Measured on the evaluated mesh (modifiers applied) with backdrop objects excluded.

| Quantity | Model [units] | at s_L [m] | at s_WB [m] | Reference [m] | Error at s_L |
|---|---|---|---|---|---|
| Length (bumper to diffuser) | 9.4997 (Y −4.7123 … +4.7874) | 4.600 | 4.612 | 4.600 | 0 (by construction) |
| Width, body (rear quarters) | 3.8033 | 1.842 | 1.846 | 1.780 (N1; N2 says 1.785) | **+3.5 %** |
| Width incl. mirrors | 4.0968 | 1.984 | 1.989 | — | — |
| Height (tyre bottom to roof) | 2.6942 | 1.305 | 1.308 | 1.360 | **−4.1 %** (lowered stance) |
| Wheelbase (tyre centres) | 5.4894 (front −2.7654 avg, rear +2.7240) | 2.658 | 2.665 | 2.665 | −0.26 % |
| Track front (tyre centre planes) | 3.0107 | 1.458 | 1.462 | 1.480 | −1.5 % |
| Track rear | 3.0107 | 1.458 | 1.462 | 1.490 | −2.2 % |
| Tyre outer diameter | 1.4158 | 0.686 | 0.687 | 0.653 (245/40ZR18: 457.2 + 2 × 98.0 mm, derived) | **+5.0 %** |
| Rim (alloy) outer diameter | 1.2244 | 0.593 | 0.594 | 0.457 bead seat (18 in) + flange | **too large** (≈ 23 in look); sidewall 46 mm vs 98 mm |
| Front overhang | 1.9469 | 0.943 | 0.945 | not in reference data | — |
| Rear overhang | 2.0634 | 0.999 | 1.002 | not in reference data | — |

- **Asymmetry**: the wheels are offset sideways. Left wheel origins at X = −1.4789, right at +1.4982 (0.0193 units ≈ 9 mm off centre). The body is symmetric (Mirror modifier at X = 0).
- Verdict: length and wheelbase match within 0.3 %. Body is 3.5 % too wide and 4 % too low, tracks 1.5–2.2 % narrow, and the wheels are oversized aftermarket-style rims with thin tyres. Fixable by non-uniform scaling of the body (width, height) and new wheels at the 245/40ZR18 size; the tracks then follow the wheel placement.

## Variant check (2000 BNR34 V·spec II, road car)

- The reference blueprint packed in the file is a **NISMO S-tune V·spec II**, and the model follows it: NISMO-style front bumper with side ducts and canards, side skirts, rear bumper and diffuser, and five/six-spoke aftermarket-style wheels with GT-R centre caps. Visible in the renders.
- So the body kit and wheels are **not the stock V·spec II**. The core shell (roof, glass, doors, bonnet, boot, lights, rear wing shape) is the R34 GT-R shape and is usable. For a stock V·spec II we would rework or replace: front bumper, side skirts, rear bumper/diffuser, wheels. The stock V·spec II's carbon bonnet with NACA duct and rear diffuser are part of the road car; whether this bonnet has the duct needs a closer look (the top render shows two small marks, no clear duct).

## Separable parts and pivots

| Part | Present | Separate object | Pivot / origin | Notes |
|---|---|---|---|---|
| Doors | yes | **one object `Doors` for both sides** (Mirror) | world origin | Must split left/right and place hinge pivots. Door windows (`DoorWindows`) and handles (`DoorHandles`) also one object each for both sides. No door shut lines check yet. |
| Bonnet | yes | `Bonnet` | world origin | Needs a hinge pivot at the rear edge. |
| Boot lid | yes | `Boot` | world origin | Needs a hinge pivot. Rear wing `Spoiler` separate. |
| Wheels | yes | per corner: alloy, tyre, brake disc, caliper (`Alloy.GTR*`, `Plane.008–011`, `BrakeDisc*`, `Cube.002–005`) | **at the axle centre** (Z = −0.5914) | Good for spinning; scale 0.1882 on each, left side rotated 180° about Z. Wheels need replacing (size, design). |
| Glass | yes | `Windscreen`, `Rear.Window`, `Backwindows`, `DoorWindows`, `Headlight.Glass` | — | Transparent; nothing behind it. |
| Interior | **no** | — | — | No seats, dashboard, steering wheel, floor. |
| Engine bay | **no** | — | — | Under the bonnet is empty. Only a flat `Intercooler` panel behind the front bumper. We build the bay and RB26DETT ourselves (as planned). |
| Underbody | **no** | — | — | Only the diffuser, exhaust can and tips. |
| Lights | yes | headlights (plastic, framing, reflectors, glass), tail lights, indicators | — | Usable. |

## Badges and trademarks to remove (de-badge list)

| Object / material | Where | Action |
|---|---|---|
| `NissanBadge` (material `Logo.Metal.001` using `Nissan-logo-2013` image) | boot lid centre | delete object and image |
| `GTR_Logo` | front grille | delete |
| `GTR_Logo.001` | boot lid right | delete |
| `SKYLINE` (curve-deformed lettering) | rear panel | delete |
| `GTR.AlloyLogo` material (seeklogo GT-R image) | all four wheel centre caps | replace with a plain cap (wheels are being replaced anyway) |
| Packed images `SkylineR34.png`, `gtr-front-s2.jpg`, `GT-R-logo…seeklogo.com.png`, `Nissan-logo-2013…png`, `TunnelV2_4.png` | packed in the .blend | strip from every file we commit or export |

## Polycount

- Base meshes (before modifiers, mirrored halves counted once): **797,550 triangles**.
- Evaluated at viewport subdivision levels: **2,525,329 triangles** (render levels are higher, up to 4). 68 visible mesh objects, 36 materials.
- The heaviest parts are the front bumper (418k), front wings (377k), headlight plastic (225k) and glass (164k), rear diffuser (145k), each wheel 86k + disc 76k.
- Far too heavy for the 60 fps budget as is. Plan: apply modifiers at a chosen level, decimate, and make LODs (hero LOD about 150–300k triangles for the whole car, lower for the orbit view). To be confirmed with the product designer's view requirements.

## Problems found

1. Body kit and wheels are NISMO S-tune / aftermarket, not stock V·spec II (above).
2. Width +3.5 %, height −4.1 %, tyres +5 %, rims oversized, wheels 9 mm off centre.
3. Doors are one object for both sides; doors, bonnet and boot have no hinge pivots.
4. No interior, engine bay or underbody; transparent glass shows through the car.
5. Scene has no units; scale must be set (proposal: wheelbase-matched, then fix width and height).
6. Trademarked badges and third-party images packed in the file.
7. Very high polycount.

## Review renders (neutral studio, EEVEE, 1600×900, same rig for every view)

- `art/review/ENG-001_r34_blendswap_threequarter_front.png`
- `art/review/ENG-001_r34_blendswap_side.png`
- `art/review/ENG-001_r34_blendswap_threequarter_rear.png`
- `art/review/ENG-001_r34_blendswap_top.png`

The renders show the model as downloaded, **badges included**, for internal review only; they are not for publication.

## What I actually ran

- `blender -b --python inspect_car.py -- <copy of newSKYLINE.blend> <out> r34 0 "Plane.003,Plane.013,Plane.014"` (inventory JSON, bounding boxes, triangles, image users, renders), and a second script for object origins and to extract the packed images for identification. Scripts and outputs are in my scratchpad, not in the project.
- Not done: visual inspection at close range in an interactive viewport, door shut-line check, normals and UV check, Cycles render, any conversion or export.

## Recommendation

Usable as the **body shell base**, with work: set scale, correct width and height, split and pivot the doors, bonnet and boot, de-badge, strip images, replace the wheels with stock-size 18-inch wheels, rework the NISMO bumpers and skirts toward the stock V·spec II, add a dark interior blocker, build the engine bay, and decimate to a real-time budget. Each of these changes alters the look and needs user approval (AGENTS.md "User design approval").
