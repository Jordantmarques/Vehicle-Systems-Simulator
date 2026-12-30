# ENG-001-M1 | Free R34 GT-R model candidates

Owner: technical_artist (session vss-build). Date: 2026-12-29. Status: research for user choice. Nothing downloaded.

## What was actually checked

- Sketchfab public API (no login): searches "skyline r34", "skyline gt-r r34", "bnr34", "nissan r34" with downloadable=true; first page (24) of each, about 52 models. Per-model API records for 8 shortlisted models and the model lists of 4 authors.
- BlendSwap: search "skyline", blend page 21982 and its author's profile.
- Poly Pizza: search "skyline". No R34 found.
- CGTrader: two free R34 listings returned empty pages to the fetcher (not inspected); the site's license terms (sections 7, 20–24) were read.
- Not checked: Free3D, Printables, Thingiverse (printables are usually unsuitable meshes), Sketchfab result pages beyond the first 24.
- Not inspected for any candidate: the mesh itself, part separation, scale, interference, UVs. All of this is metadata and author statements only. Each item marked "verify" needs a download and import check.

## Licensing notes (apply to all)

- CC BY 4.0 allows use, modification and redistribution inside our packaged app, including commercially, if we credit the author, link the license and say what we changed. Required credit line, example: `"<title>" by <author> (<url>), licensed CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/). Modified: de-badged, re-scaled, split into parts.`
- CC BY-NC(-SA): usable only while the app is non-commercial; -SA forces our modified model to be released under the same license. Every NC-SA R34 found was rejected for game-rip risk anyway.
- CGTrader "Royalty Free" (the default for its free items): model files may not be redistributed "in the form downloaded", and software must use "commercially reasonable measures" so end users cannot extract the model (21A.1–21A.3). A Godot build ships an extractable .pck unless encrypted. Not recommended.
- No model license covers Nissan's trademarks (badges, "GT-R"/"Skyline" names, emblem shapes). Plan: remove or blank badges on the mesh and textures, and keep the name only as an educational description of the real car.
- Downloads: Sketchfab needs a free Sketchfab account (the user must log in). BlendSwap needs a free BlendSwap account to download (the download link exists without login, but liking and commenting require sign-in and downloads normally require it; the user should expect to log in). I did not and cannot log in.

## Candidates (best first)

### 1. BlendSwap: "Nissan Skyline R34 GT-R" by tikiteyboo (recommended)

- Link: https://www.blendswap.com/blend/21982 (author https://www.blendswap.com/profile/858613)
- License: **correction (ENG-001-M2, 2026-12-29)**: the license file shipped with the download says "Blend #92438 … Creative Commons Attribution 3.0" (CC BY 3.0); the web page shows CC BY 4.0. We follow the file: **CC BY 3.0**. #92438 is the ID in the license file, 21982 the ID in the current page URL; title, description and upload date (2018-09-03) match. Downloaded by the user and checked in art/ENG-001_model_check.md.
- Format: native .blend, Blender 2.7x, Cycles materials, 16.4 MB. Description says modifiers are left unapplied so the model stays editable, and that the rear-diffuser exhaust hole is modelled without Boolean cuts.
- Polycount, textures/PBR: not listed. Cycles node materials will need conversion to Principled BSDF / glTF PBR (verify).
- Doors, hood, engine bay: not stated (verify). Expect no engine; we build the engine and bay ourselves anyway.
- Scale/units: not stated (verify against 4600 × 1780 × 1360 mm, wheelbase 2665 mm, tracks 1480/1490 mm, 245/40ZR18 tires, data/BNR34.reference.json).
- Variant: generic R34 GT-R ("true-likeness of the original R34 GT-R"), tagged nismo. V·spec II specifics (carbon hood, rear diffuser) not confirmed; the description mentions a rear diffuser, which fits V·spec/V·spec II.
- Game-rip risk: LOW. Native .blend with live modifiers and a modelling-method note is typical of hand modelling; ripped game meshes arrive as triangulated, modifier-free meshes. Author has 2 uploads (this car and a bottle crate), both CC BY, no game names; 8 comments, none allege copying. Weakness: thin portfolio, so originality rests on the file's own evidence; open the .blend and confirm modifier stacks, quad topology and no game-style atlas textures before accepting.
- Why first: clearest license, editable source format for splitting doors/hood and making cutaways, lowest rip risk.

### 2. Sketchfab: "Nissan GTR R34 Skyline | GT-R Skyline" by Pooya_dh

- Link: https://sketchfab.com/3d-models/5eed440cfd094c5a8fdc9929eb43ab02 (author https://sketchfab.com/Pooya_dh)
- License: CC Attribution (CC BY 4.0); "Author must be credited. Commercial use is allowed."
- Format: uploaded with the Blender exporter; download as glTF/GLB (34.6 MB GLB) or original files if provided. 412,770 faces / 217,458 vertices, 31 materials, 11 textures max 2048 px, metalness PBR.
- Doors/hood/engine: unknown (verify in the download's object list). 31 materials suggests separate glass, lights, tires and trim.
- Scale/units: unknown (verify).
- Game-rip risk: LOW–MEDIUM. Description "made with blender", Blender tags; the author's other 7 models are original-looking Blender work (Tehran landmarks, Peykan, Mustang 1965, Supra MK4, Ford GT) with no game names. No reference images or process shown.
- Note: highest visual fidelity among low-risk candidates; heavy for the full-car view but fine with LODs.

### 3. Sketchfab: "Nissan Skyline R34 GT-R" by Lexyc16

- Link: https://sketchfab.com/3d-models/ff8fb2251dfa4bb9979e7022c5a6666c
- License: CC BY 4.0.
- Format: Blender 2.83 exporter; 62,484 faces / 35,604 vertices; 15 materials, 6–7 textures; GLB 5.0 MB.
- Game-rip risk: LOW. Author states "i made in blender 2.83" and admits "many problems" in the geometry, which a ripper would not write; tagged noai; author also has a hand-made R32. Beware a re-upload with identical counts by another user (RxARSLON, uid 479cf755…): do not use that copy.
- Quality: lowest of the three; useful as a fallback or a light LOD.

### 4. Sketchfab: "GTR-r34" by ARjun.JS (high detail, higher risk)

- Link: https://sketchfab.com/3d-models/f040d64eefbb41fc9766aef2fd1f0f0a
- License: CC BY 4.0.
- Format: 1,132,122 faces / 584,041 vertices, 41 materials, 3 textures (2048 px), GLB 50 MB. Description names a 2002 V·spec II with Brembo calipers and Nismo LMGT4 wheels; carbon texture reported broken.
- Game-rip risk: MEDIUM. No method stated; the author's only other models are Valorant assets (one called "game ready asset") and Mickey Mouse, i.e. remakes of others' IP. Very high polycount suggests a hand or CAD-style model rather than a game LOD, but origin is unproven. LMGT4 wheels are aftermarket, not V·spec II stock.

### 5. Sketchfab: "Nissan Skyline GTR R34" by BedoyaCamilo (low fidelity)

- Link: https://sketchfab.com/3d-models/537d4f39795a4ed1a5055ee9e16bd1a2
- License: CC BY 4.0. 167,280 faces, 1 material, 3 textures up to 4096 px, GLB 7.9 MB. Tagged blender, lowpoly.
- Game-rip risk: LOW (hobby Blender portfolio: Supra, Willys Jeep, Tiger I; no game names). Single material makes part separation and PBR work harder; stylised.

## Rejected (main reasons)

- Ddiaz Design, OUTPISTON, vecarz, DRIVER-FIRE, bo7860903 ("Top Secret" copy): descriptions state CSR2, Real Racing 3, Asphalt 8 or NFS Unbound as the source, or share identical counts with those (e.g. 227,038 faces appears under three users). Includes the "V-Spec II Nür" (OUTPISTON, CSR2-based). Also CC BY-NC-SA.
- Free Vehicle Archive and VTX NISMO GT500: race car, identical mesh under two users, origin unclear.
- Galaxy Car Showroom (adrianaflak09): description says "Model from Need For Speed Heat".
- memoov / Ara_my45yt "Eddie's Skyline": NFS Underground livery series, identical counts under two users.
- VTDAT23 "V-Spec": 84 textures, author's portfolio modifies other creators' bases, one possibly an Assetto Corsa mod.
- RxARSLON "Nissan GTR R34": same counts as Lexyc16's model (re-upload).
- Toon, low-poly and body-kit models (LePoint_BAT, yokatann, ImperialBlue3D, Pandem, LBWK, Z-Tune): wrong variant or style.
- CGTrader free R34 listings: Royalty Free terms forbid shipping extractable model files; pages not readable to verify the rest.
- BlendSwap Skyline results other than 21982 and Poly Pizza results: not R34.

## Recommendation

(Update 2026-12-29: the user downloaded candidate 1 only; its download says CC BY 3.0, see above and art/ENG-001_model_check.md. The candidate 2 comparison was dropped.) Take candidate 1 (BlendSwap tikiteyboo, CC BY 3.0 per the downloaded license file) as the primary body, with candidate 2 (Pooya_dh, CC BY 4.0) as the higher-detail alternative if 1 fails the import check. Either way: de-badge, re-scale to the reference dimensions, split doors/hood/bonnet/boot if not separate, and build the engine bay and RB26DETT ourselves (no free model supplies a usable engine).

Import check after the user downloads (technical_artist, in art/): source topology and modifiers (rip check), real dimensions against the reference record within ±1 %, wheel centres against wheelbase and tracks, part list, materials to glTF PBR, polycount and an LOD plan, badges removed, provenance record with the credit line.

## Open questions

1. Will the user create free BlendSwap and/or Sketchfab accounts and download candidate 1 (and 2 as backup) into a folder I name? I cannot log in.
2. Is a CC BY credit in the app's About screen and in the repo acceptable? (Required by the license.)
3. Should the repo store the downloaded source files? CC BY allows it, but large binaries may suit Git LFS or a non-committed art/source/ folder.
