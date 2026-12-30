# ENG-001 VR1b: writes validation/runs/<VSS_VRUN>/RESULTS.md (LF) from the results_*.json files and the header below,
# then RUN.manifest (sha256, path relative to the repo root, size; sorted; LF) over the run folder and the I1b scripts.
# validation_engineer, 2026-12-30. Not production code.
. "$PSScriptRoot\lib1b.ps1"
$order = 'results_fxidle', 'results_engine', 'results_rerun_pedals', 'results_rerun_core', 'results_rerun_v05', 'results_v05k', 'results_v07', 'results_v09', 'results_v09a', 'results_v12ef', 'results_v13', 'results_v14', 'results_v15'
$all = foreach ($f in $order) { foreach ($r in @(Get-Content "$RunDir\$f.json" -Raw | ConvertFrom-Json)) { $r | Add-Member -NotePropertyName file -NotePropertyValue $f -PassThru } }
$cnt = $all | Group-Object result | Sort-Object Name | ForEach-Object { "$($_.Name) $($_.Count)" }
function Esc([string]$s) { $s.Replace('|', '\|').Replace("`r", '').Replace("`n", ' ') }
$hdr = Get-Content "$PSScriptRoot\RESULTS_header.md" -Raw
$hdr = $hdr.Replace('@COUNTS@', ($cnt -join ', ')).Replace('@TOTAL@', "$($all.Count)")
$rows = @('| Case | Sub | Result | Observed | Tolerance | Evidence | Note |', '|---|---|---|---|---|---|---|')
$rows += $all | ForEach-Object { "| $(Esc $_.case) | $(Esc $_.sub) | **$(Esc $_.result)** | $(Esc $_.observed) | $(Esc $_.tolerance) | $(Esc $_.evidence) | $(Esc $_.note) |" }
Write-LF "$RunDir\RESULTS.md" ($hdr.TrimEnd() + "`n`n## 3. Result lines`n`nOne line per gated or reported check, in script order. Expected values are in each script's Add-Result call and in the cases (V11).`n`n" + ($rows -join "`n"))
# RUN.manifest: every file under the run folder except out/ and scenarios/ trees' bulk data is listed too (all files).
$files = @(Get-ChildItem -Recurse -File $RunDir | Where-Object { $_.Name -ne 'RUN.manifest' }) + @(Get-ChildItem -File "$PSScriptRoot")
$lines = $files | ForEach-Object { $rel = $_.FullName.Substring($Root.Length + 1).Replace('\', '/'); "$((Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLower())  $rel  $($_.Length)" } | Sort-Object { $_.Split('  ')[1] }
$lines = @("# RUN.manifest ENG-001-I1b-1 (VR1b, freeze 3: project/changes/manifests/ENG-001-I1b-3.manifest sha256 82f0e4b543454b249acc342b5af29955dfb3baf1160976b2ef1096d439df9a27). sha256, path, bytes.") + ($lines | Sort-Object { ($_ -split '  ')[1] } -Culture ([Globalization.CultureInfo]::InvariantCulture))
Write-LF "$RunDir\RUN.manifest" $lines
"RESULTS.md: $($all.Count) lines ($($cnt -join ', ')); RUN.manifest: $($lines.Count - 1) files"
