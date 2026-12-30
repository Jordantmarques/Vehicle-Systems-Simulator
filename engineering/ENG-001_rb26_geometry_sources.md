# ENG-001 — RB26DETT visual geometry: source search (interim)

- Owner: vehicle_engineer (session vss-design). Task: lead request after D5 approval (2026-12-30). Interim note, 2026-12-30.1.
- Purpose: citable sources for the dimensions the D5 blocking estimated (design/ENG-001_engine_visual.md §4). These dimensions are for the **visual model only**. The simulation does not use them, and nothing in data/ changes until the lead rules on this note.
- Allowed sources (lead): public material only, such as Nissan press material, reputable workshop articles and dimensioned photos. No paid or ripped CAD.

| Item | D5 estimate | Candidate value | Source actually read | Quality | Status |
|---|---|---|---|---|---|
| Bore spacing (pitch) | 96 mm | **96.5 mm** | skylinegt-r.wikidot.com/basics (rev 21, 11 Dec 2019): "86mm bore x 73.7mm stroke. 96.5mm bore spacing." | community wiki, low | one read source. A search summary of NamuWiki gave 96.5-96.5-98-96.5-96.5 mm (wider at the centre pair), but the page returned 403 and was **not read**. |
| Rod length | 121.5 mm (data/) | 121.5 mm c-c | same wikidot page: "Rods - 121.5mm center to center." | community wiki | agrees with data/ (already sourced there) |
| Block deck height | 188 mm (r + l + 30) | about 188.5 mm | search summary only (a piston vendor's block-height field); the vendor page returned 403, **not read** | vendor, unread | not citable yet |
| Piston compression height | 30 mm | 30.0–30.25 mm | search summaries only (Wiseco 30.00 mm CH listing; MAHLE sheet 30.25 mm). The MAHLE PDF was fetched but had no extractable text, **not read** | vendor, unread | not citable yet |
| Head height, cam centres | 125 mm; ±48 mm | — | nothing found | — | open |
| Intake side | +X (car right) | **intake on the car's right (driver's side, RHD); exhaust manifolds and turbos on the left** | gtrusablog.com, "Heat shielding for Nissan Skyline" (Sean Morris, 2 Aug 2019), covering R32/R33/R34 GT-R: "On a right hand drive Skyline GT-R, the exhaust manifolds and turbochargers sit on the car's left side, which is the passenger side." and "The intake collector, throttle bodies, fuel rail and much of the intake plumbing sit on the right side, which is the driver's side." | enthusiast article, secondary | **agrees with the D5 blocking**. One read source; a second independent one is needed before Q4 is closed. |

## Findings
- The D5 estimates are close to every candidate: bore spacing within 0.5 mm, deck within 0.5 mm, compression height within 0.25 mm. Nothing read so far would visibly change the concept images.
- Intake side: one read source puts the intake on the car's right and the exhaust and turbos on the left. That is what the D5 images already show, so no image changes. Before Q4 closes, a second independent source is needed, from one of two routes:
  - a dimensioned or captioned engine-bay photo from a reputable article (Speedhunters, GT-R Register, Nissan press kit);
  - the Nissan service manual's engine section, if a public copy exists. A scribd upload is not a licensed public source, so it is not to be used.
- The MAHLE PDF needs a text-based copy or OCR. The scanned copy is in this session's tool-results folder only and has not been read.

## Next
- Search for the intake side in Nissan press photos and captioned articles; if a captioned photo is found, cite it.
- Read a vendor page that states the deck height and compression height as text.
- When a value has two independent read sources, propose it to the lead for data/ (status "sourced", visual-only).
