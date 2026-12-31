# D5 concept render scripts (ENG-001-D5 / D6)

Original project scripts. The engine geometry is blocking built in code from data/BNR34.engine.params.json values plus labelled estimates. The only input file is the project body model art/export/bnr34_body.glb. It derives from "Nissan Skyline R34 GT-R" by tikiteyboo (Blend Swap #92438), CC BY 3.0, modified. The script loads it only for the `in_car` view (line 265), so only that render (D5_01_in_car.png) contains CC BY 3.0 material. It needs the credit line from art/CREDITS.md. The stand, cutaway and schematic renders contain no third-party content.

| File | What it does |
|---|---|
| `rb26_concept.py` | Blender 5.3 script. Builds the RB26DETT blocking, poses it at θ, and renders one view. It prints `ENGINE_TRIS`, `PHIS`, `ANCHORS` (callout anchor points projected to pixels) and `LIFTS`. |
| `compose.py` | Reads `anchors.txt` from a work directory and writes `overlay_built.html` there, with the callout text. Three anchors are placed by hand (line 7), overriding the projected ones: stand `belt`, schematic `port5` and schematic `port3`. |
| `overlay.html` | Template for the label overlay (SVG over the render, palette from ui.md). |

## Reproduce (from the repo root, in Git Bash; outputs go to a work dir outside the repo)

```sh
B="/c/Program Files/Blender Foundation/Blender 5.3/blender.exe"
W=<work dir>
for v in in_car stand cutaway schematic; do
  "$B" -b --factory-startup -P design/concept/src/rb26_concept.py -- $v "$W/v_$v.png" art/export/bnr34_body.glb 700 > "$W/$v.log"
  printf '%s %s\n' $v "$(grep '^ANCHORS ' "$W/$v.log" | cut -d' ' -f2-)" >> "$W/anchors.txt"
done
"$(dirname "$B")/5.3/python/bin/python.exe" -I design/concept/src/compose.py "$W"
for v in in_car stand cutaway schematic; do
  msedge --headless --disable-gpu --user-data-dir="$W/edge_$v" --window-size=1600,900 \
    --screenshot="$W/c_$v.png" "file:///$W/overlay_built.html#$v"
done
```

The `c_*.png` files are the labelled images in design/concept/ (D5_01 in_car, D5_02 stand, D5_03 cutaway, D5_04 schematic).

Checked in D6: compose.py run from this folder reproduces the D5 overlay page byte for byte. The renders were not rerun in D6.
