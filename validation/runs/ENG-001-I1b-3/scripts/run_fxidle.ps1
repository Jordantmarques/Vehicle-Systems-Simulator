# ENG-001 FX-IDLE fixture check (cases V11 §2), I1b freeze 3. validation_engineer. Not production code.
# (1) Reproduce the stored state from its provenance (scenarios/idle_warm.json, 21.5 s, run at 1.5 s) on the frozen package
#     and compare the saved state with states/idle_warm.json field by field (after the provenance normalisation:
#     tick := 0, theta.rev := theta.rev mod 2).
# (2) Generate by the §2 procedure: engine_off, ignition start at tick 0, run at the first tick with RPM >= 400 or at
#     2.0 s, pedals 0, 10 s blocks up to 60 s, steady = RPM span <= 5 rpm and p_m span <= 0.1 kPa over the last 1 s.
#     Compare its steady state with the stored one (informative: the stored fixture is the package's idle_warm).
. "$PSScriptRoot\lib1b.ps1"
$stF = "$Src\packages\bnr34_vspec2_2000\states\idle_warm.json"; $st = Get-Content $stF -Raw | ConvertFrom-Json
$gen = Get-Content "$Src\packages\bnr34_vspec2_2000\scenarios\idle_warm.json" -Raw | ConvertFrom-Json -AsHashtable
$gen.package = $PkgB; $save = "$RunDir\FXIDLE_regen_state.json"
$r1 = Invoke-B 'FXIDLE_regen' $gen @('--save-state', $save, '--state-id', 'idle_warm')
$s1 = Get-Content $save -Raw | ConvertFrom-Json
function Flat($o, [string]$p = '') { $h = [ordered]@{}; foreach ($q in $o.PSObject.Properties) { $k = if ($p) { "$p.$($q.Name)" } else { $q.Name }; if ($q.Value -is [pscustomobject]) { foreach ($e in (Flat $q.Value $k).GetEnumerator()) { $h[$e.Key] = $e.Value } } else { $h[$k] = $q.Value } }; $h }
$s1.tick = 0; $s1.theta.rev = [long]$s1.theta.rev % 2
$a = Flat $st; $b = Flat $s1; $diff = @(); foreach ($k in $a.Keys) { if ($k -eq 'description') { continue }; if ("$($a[$k])" -ne "$($b[$k])") { $diff += "$k stored $($a[$k]) regen $($b[$k])" } }
$extra = @($b.Keys | Where-Object { -not $a.Contains($_) })
Add-Result 'FX-IDLE' 'reproduce' 'the provenance generation on the freeze-3 package reproduces states/idle_warm.json (all fields but description, after the stated normalisation)' "regen ticks $($r1.trace.Count), final H $($r1.run.final_hash) (provenance $( (Get-Content "$stF.provenance.json" -Raw | ConvertFrom-Json).generated_by.final_hash)); differing fields $($diff.Count)$(if ($diff) { ': ' + ($diff -join '; ') }); fields only in regen: $($extra -join ',')" 'exact' (PF ($diff.Count -eq 0 -and $extra.Count -eq 0)) 'out/FXIDLE_regen, FXIDLE_regen_state.json' "stored idle_warm.json sha256 $((Get-FileHash $stF -Algorithm SHA256).Hash.ToLower()); provenance package hash at generation e7cefb4b (freeze 2), this run on 22d0ed44 (freeze 3)."
# (2) §2 procedure
$pr = Invoke-B 'FXIDLE_s2_probe' @{ initial_state = 'engine_off'; duration_s = 2.0; inputs = (New-Inputs @(@(0.0, 'in.ignition', 1))) }
$k400 = -1; for ($i = 0; $i -lt $pr.trace.Count; $i++) { if ((D $pr.trace[$i].rpm) -ge 400) { $k400 = $i; break } }
$kRun = if ($k400 -ge 0) { $k400 + 1 } else { 2000 }   # first tick whose start-of-tick RPM >= 400 (row k400 ends at >= 400 rpm)
$r2 = Invoke-B 'FXIDLE_s2' @{ initial_state = 'engine_off'; duration_s = 60; inputs = @([ordered]@{ tick = 0; channel = 'in.ignition'; value = 1 }, [ordered]@{ tick = $kRun; channel = 'in.ignition'; value = 2 }) }
$rpm = @($r2.trace | ForEach-Object { D $_.rpm }); $pm = @($r2.trace | ForEach-Object { D $_.p_m_Pa }); $blk = 0
for ($b2 = 1; $b2 -le 6; $b2++) { $e = 10000 * $b2; $w = $rpm[($e - 1000)..($e - 1)]; $p = $pm[($e - 1000)..($e - 1)]
    $sr = ($w | Measure-Object -Maximum).Maximum - ($w | Measure-Object -Minimum).Minimum; $sp = ($p | Measure-Object -Maximum).Maximum - ($p | Measure-Object -Minimum).Minimum
    if ($sr -le 5 -and $sp -le 100) { $blk = $b2; break } }
$txt = if ($blk) { $e = 10000 * $blk; "steady at block $blk ($($blk * 10) s): RPM $([math]::Round($rpm[$e - 1], 6)) (stored $([math]::Round([double]$st.omega * 60 / (2 * [math]::PI), 6))), p_m $([math]::Round($pm[$e - 1], 3)) Pa (stored $([math]::Round([double]$st.p_m, 3))), I_idle $($r2.trace[$e - 1].I_idle_m2) (stored $($st.ecu.I_idle))" } else { 'not steady within 60 s' }
Add-Result 'FX-IDLE' '§2 generation' 'engine_off, start at 0, run at first tick RPM >= 400 or 2.0 s; steady (5 rpm, 0.1 kPa over the last 1 s of a 10 s block) within 60 s' "run stamped at tick $kRun (first RPM >= 400 at row $k400); $txt" 'as stated' $(if ($blk) { 'PASS' } else { 'FAIL' }) 'out/FXIDLE_s2, out/FXIDLE_s2_probe' 'The stored idle_warm was generated with run at a fixed 1.5 s and 21.5 s (its scenario), not by the §2 rule; reported for the lead.'
Save-Results 'results_fxidle.json'
