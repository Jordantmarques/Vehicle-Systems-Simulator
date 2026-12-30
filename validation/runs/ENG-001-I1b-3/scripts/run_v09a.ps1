# ENG-001 V-09 A (smooth box, formal order) per cases draft 2.10 / ENG-001-V11, I1b. validation_engineer. Not production code.
# 1. FX-SMOOTH(dt_A): FX-IDLE, in.accelerator_analog alpha_S (0.025, cases d2.12), dyno fan (mode then setpoint T_ref in tick 0); run in 10 s blocks
#    up to 60 s; steady (FX-IDLE criterion) = RPM span <= 5 rpm and p_m span <= 0.1 kPa over the last 1 s of a block.
#    T_ref by bisection (CLI runs) for a steady speed 3,000 +- 50 rpm. Saved with --save-state and added as state
#    "fx_smooth" to a copy of the package under this run folder (the package hash of the copy differs: one more state file).
# 2. Ladder at dt_A with --n-sub 1, 2, 4, --freeze-idle-pi --no-limiter; alpha stepped to alpha_A at t = 0, held 2 s;
#    alpha_A = largest of {0.03, 0.0275, 0.02625} (d2.12) whose three runs stay in the tick-end box with margins.
# 3. Local margin rule d_k > 2 c_k against the true bounds; stability |lambda| h <= 0.5 (1 ms) or 0.6 (2 ms) along the
#    coarsest run; e1, e2, eps_x, q for RPM, theta, p_m, p_b. Floor fallback to dt_A = 2 ms if any e2 <= 100 eps_x.
. "$PSScriptRoot\lib1b.ps1"
$AlphaS = 0.025; $Ladder = @(0.03, 0.0275, 0.02625)   # cases d2.12 (V13), FX-SMOOTH per ENG-001-FXS1 (VR1b rev 1: 0.05; 0.06, 0.055, 0.0525)
$P = @{}; foreach ($q in (Get-Content $Params -Raw | ConvertFrom-Json).parameters) { $P[$q.id] = $q.value }
$Rg = [double]$P['gas_constant_air']; $Tc = [double]$P['charge_temperature']; $Vm = [double]$P['intake_volume_post_throttle']; $Vd = [double]$P['displacement']
$Amax = [double]$P['throttle_effective_area_max']; $g = [double]$P['gamma_air']; $pAmb = [double]$P['ambient_pressure']
$evN = [double[]]@($P['volumetric_eff_table'].rpm); $evV = [double[]]@($P['volumetric_eff_table'].eta_v)
function EtaV([double]$n) { if ($n -le $evN[0]) { return $evV[0] }; for ($i = 1; $i -lt $evN.Count; $i++) { if ($n -le $evN[$i]) { return $evV[$i - 1] + ($evV[$i] - $evV[$i - 1]) * ($n - $evN[$i - 1]) / ($evN[$i] - $evN[$i - 1]) } }; return $evV[-1] }
function DPsi([double]$r) { $c = 2 * $g / ($g - 1); $psi = [math]::Sqrt($c * ([math]::Pow($r, 2 / $g) - [math]::Pow($r, ($g + 1) / $g))); return $c * ((2 / $g) * [math]::Pow($r, 2 / $g - 1) - (($g + 1) / $g) * [math]::Pow($r, 1 / $g)) / (2 * $psi) }
$aDir = "$RunDir\V09A"; New-Item -ItemType Directory -Force $aDir | Out-Null
function Read-Cols([string]$csv, [string[]]$names) {
    $rd = [IO.StreamReader]::new($csv); $hdr = $rd.ReadLine().Split(','); $ix = @{}; foreach ($n in $names) { $ix[$n] = [array]::IndexOf($hdr, $n) }
    $o = @{}; foreach ($n in $names) { $o[$n] = [System.Collections.Generic.List[double]]::new() }
    while ($null -ne ($ln = $rd.ReadLine())) { $f = $ln.Split(','); foreach ($n in $names) { $o[$n].Add([double]::Parse($f[$ix[$n]], $Inv)) } }
    $rd.Close(); $r = @{}; foreach ($n in $names) { $r[$n] = $o[$n].ToArray() }; return $r
}
function Get-Steady($c, [double]$dtA) {   # earliest 10 s block end with the steady criterion; returns block index (1..6) or 0
    $per = [int][math]::Round(1.0 / $dtA)
    for ($b = 1; $b -le 6; $b++) { $e = [int][math]::Round(10.0 * $b / $dtA); if ($e -gt $c['rpm'].Count) { break }
        $w = $c['rpm'][($e - $per)..($e - 1)]; $pm = $c['p_m_Pa'][($e - $per)..($e - 1)]
        $sr = ($w | Measure-Object -Maximum).Maximum - ($w | Measure-Object -Minimum).Minimum; $sp = ($pm | Measure-Object -Maximum).Maximum - ($pm | Measure-Object -Minimum).Minimum
        if ($sr -le 5 -and $sp -le 100) { return [pscustomobject]@{ block = $b; end = $e; rpm = ($w | Measure-Object -Average).Average; span_rpm = $sr; span_pm = $sp } } }
    return $null
}
function New-Smooth([double]$dtA) {
    $tag = "dt$([math]::Round($dtA * 1e6))us"; $log = @()
    $gen = { param($T) $sc = @{ dt = $dtA; duration_s = 60; inputs = (New-Inputs @(@(0.0, 'in.accelerator_analog', $AlphaS), @(0.0, 'in.dyno_mode', 3), @(0.0, 'in.dyno_setpoint', $T))) }
        $r = Invoke-B "V09A_gen_${tag}" $sc; $c = Read-Cols "$($r.dir)\trace.csv" @('rpm', 'p_m_Pa'); $s = Get-Steady $c $dtA
        $last = ($c['rpm'][($c['rpm'].Count - [int](1 / $dtA))..($c['rpm'].Count - 1)] | Measure-Object -Average).Average
        [pscustomobject]@{ T = $T; steady = $s; n = $(if ($s) { $s.rpm } else { $last }) } }
    $lo = 10.0; $hi = 1000.0; $a = & $gen $lo; $b = & $gen $hi; $log += "T_ref $lo -> $([math]::Round($a.n, 1)) rpm; $hi -> $([math]::Round($b.n, 1)) rpm"
    if (-not ($a.n -gt 3000 -and $b.n -lt 3000)) { return [pscustomobject]@{ ok = $false; log = $log } }
    $best = $null
    for ($it = 0; $it -lt 40; $it++) {
        $m = 0.5 * ($lo + $hi); $x = & $gen $m; $log += "T_ref $([math]::Round($m, 6)) -> $([math]::Round($x.n, 2)) rpm, steady $([bool]$x.steady)"
        if ($x.steady -and [math]::Abs($x.n - 3000) -le 50) { $best = $x; break }
        if ($x.n -gt 3000) { $lo = $m } else { $hi = $m }
    }
    if (-not $best) { return [pscustomobject]@{ ok = $false; log = $log } }
    # Save the state at the steady block end and add it to a copy of the package
    $st = "$aDir\fx_smooth_$tag.json"
    $sc = @{ dt = $dtA; duration_s = (10.0 * $best.steady.block); inputs = (New-Inputs @(@(0.0, 'in.accelerator_analog', $AlphaS), @(0.0, 'in.dyno_mode', 3), @(0.0, 'in.dyno_setpoint', $best.T))) }
    $r = Invoke-B "V09A_fix_${tag}" $sc @('--save-state', $st, '--state-id', 'fx_smooth', '--state-description', "FX-SMOOTH (V-09 A) at dt $dtA s: alpha $AlphaS, fan T_ref $($best.T) N m, $($best.steady.block * 10) s from FX-IDLE")
    $pk = "$aDir\$tag\packages\bnr34_vspec2_2000"; if (Test-Path "$aDir\$tag") { Remove-Item -Recurse -Force "$aDir\$tag" }
    New-Item -ItemType Directory -Force "$pk\states", "$aDir\$tag\data" | Out-Null
    Copy-Item "$Src\packages\bnr34_vspec2_2000\states\*.json" "$pk\states\"; Copy-Item $st "$pk\states\fx_smooth.json"; Copy-Item $Params "$aDir\$tag\data\BNR34.engine.params.json"
    $veh = (Get-Content "$Src\packages\bnr34_vspec2_2000\vehicle.json" -Raw).Replace('"initial_states": { "idle_warm": "states/idle_warm.json", "engine_off": "states/engine_off.json" }', '"initial_states": { "idle_warm": "states/idle_warm.json", "engine_off": "states/engine_off.json", "fx_smooth": "states/fx_smooth.json" }')
    if ($veh -notmatch 'fx_smooth') { throw 'vehicle.json anchor' }; Write-LF "$pk\vehicle.json" $veh
    $sj = Get-Content $st -Raw | ConvertFrom-Json
    [pscustomobject]@{ ok = $true; log = $log; T = $best.T; rpm = $best.steady.rpm; steady = $best.steady; pkg = ($pk -replace '\\', '/'); state = $st; kfan = $sj.dyno.setpoint; hash = (Get-FileHash $st -Algorithm SHA256).Hash.ToLower(); run = $r }
}
# Box with margins (tick ends) and the local rule against the true bounds.
$Qs = @('rpm', 'theta_deg', 'p_m_Pa', 'p_b_Pa', 'mdot_air_kg_s', 'p', 'A_idle_m2', 'omega_rad_s')
function Test-Box($c) { $bad = 0; $first = ''
    for ($k = 0; $k -lt $c['rpm'].Count; $k++) { $n = $c['rpm'][$k]; $pm = $c['p_m_Pa'][$k]; $rr = $pm / $c['p_b_Pa'][$k]
        $ok = $n -gt 2550 -and $n -lt 3450 -and $rr -gt 0.54 -and $rr -lt 0.97 -and $pm -gt 30500 -and $pm -lt ($pAmb - 1000) -and $c['mdot_air_kg_s'][$k] -lt 0.120 -and $c['p'][$k] -lt 0.7
        if (-not $ok) { $bad++; if (-not $first) { $first = "tick $k (N $([math]::Round($n, 1)), r $([math]::Round($rr, 4)), p_m $([math]::Round($pm, 0)), mdot $([math]::Round($c['mdot_air_kg_s'][$k], 4)))" } } }
    [pscustomobject]@{ bad = $bad; first = $first } }
function Test-Local($c) { $fails = @(); $maxc = @{}
    $series = @{ N = $c['rpm']; r = [double[]]@(0..($c['rpm'].Count - 1) | ForEach-Object { $c['p_m_Pa'][$_] / $c['p_b_Pa'][$_] }); p_m = $c['p_m_Pa']; mdot = $c['mdot_air_kg_s'] }
    $bounds = @{ N = @(2500, 3500); r = @(0.5283, 0.98); p_m = @(30000, $pAmb); mdot = @($null, 0.122) }
    foreach ($q in 'N', 'r', 'p_m', 'mdot') { $x = $series[$q]; $mc = 0.0
        for ($k = 0; $k -lt $x.Count; $k++) { $c1 = if ($k -gt 0) { [math]::Abs($x[$k] - $x[$k - 1]) } else { 0 }; $c2 = if ($k -lt $x.Count - 1) { [math]::Abs($x[$k + 1] - $x[$k]) } else { 0 }; $ck = [math]::Max($c1, $c2); if ($ck -gt $mc) { $mc = $ck }
            $lo = $bounds[$q][0]; $hi = $bounds[$q][1]; $d = [double]::PositiveInfinity; if ($null -ne $lo) { $d = [math]::Min($d, $x[$k] - $lo) }; if ($null -ne $hi) { $d = [math]::Min($d, $hi - $x[$k]) }
            if (-not ($d -gt 2 * $ck)) { $fails += "$q tick $k (d $d, c $ck)" } }
        $maxc[$q] = $mc }
    [pscustomobject]@{ fails = $fails; maxc = $maxc } }
function Get-Lambda($c, [double]$h) { $mx = 0.0; $at = -1
    for ($k = 0; $k -lt $c['rpm'].Count; $k++) { $rr = $c['p_m_Pa'][$k] / $c['p_b_Pa'][$k]; $Ae = $c['p'][$k] * $Amax + $c['A_idle_m2'][$k]; $n = $c['rpm'][$k]
        $l = [math]::Sqrt($Rg * $Tc) * $Ae / $Vm * [math]::Abs((DPsi $rr)) + (EtaV $n) * $Vd * $n / (120 * $Vm); if ($l -gt $mx) { $mx = $l; $at = $k } }
    [pscustomobject]@{ lam = $mx; at = $at; lh = $mx * $h } }
function Get-E($cs, [string]$x, [double]$scale = [double]::NaN) { $a = $cs[0][$x]; $b = $cs[1][$x]; $f = $cs[2][$x]; $e1 = 0.0; $e2 = 0.0
    for ($k = 0; $k -lt $a.Count; $k++) { $d1 = [math]::Abs($a[$k] - $b[$k]); $d2 = [math]::Abs($b[$k] - $f[$k]); if ($d1 -gt $e1) { $e1 = $d1 }; if ($d2 -gt $e2) { $e2 = $d2 } }
    $mx = if ([double]::IsNaN($scale)) { ($f | ForEach-Object { [math]::Abs($_) } | Measure-Object -Maximum).Maximum } else { $scale }; $eps = 1e-12 * $mx
    [pscustomobject]@{ x = $x; e1 = $e1; e2 = $e2; eps = $eps; q = $(if ($e2 -gt 0) { [math]::Log($e1 / $e2, 2) } else { [double]::NaN }) } }
function Invoke-A([double]$dtA) {
    $tag = "dt$([math]::Round($dtA * 1e6))us"; $fx = New-Smooth $dtA
    if (-not $fx.ok) { return [pscustomobject]@{ status = 'BLOCKED'; text = "FX-SMOOTH at $tag not generated: $($fx.log -join '; ')"; fx = $fx } }
    $chosen = $null; $boxTxt = @()
    foreach ($aA in $Ladder) {
        $cs = @(); foreach ($ns in 1, 2, 4) { $r = Invoke-B "V09A_${tag}_a$($aA.ToString($Inv))_nsub$ns" @{ package = $fx.pkg; initial_state = 'fx_smooth'; dt = $dtA; duration_s = 2; inputs = (New-Inputs @(@(0.0, 'in.accelerator_analog', $aA))) } @('--n-sub', "$ns", '--freeze-idle-pi', '--no-limiter'); $cs += , (Read-Cols "$($r.dir)\trace.csv" $Qs) }
        $bx = @($cs | ForEach-Object { Test-Box $_ }); $nb = ($bx | Measure-Object -Property bad -Sum).Sum
        $boxTxt += "alpha_A $aA`: ticks outside the box (3 runs) $nb$(if ($nb) { ", first $(($bx | Where-Object { $_.bad } | Select-Object -First 1).first)" })"
        if ($nb -eq 0) { $chosen = [pscustomobject]@{ a = $aA; cs = $cs }; break }
    }
    if (-not $chosen) { $c0 = $cs[0]; $pbv = $c0['p_b_Pa']; return [pscustomobject]@{ status = 'INCONCLUSIVE'; text = "FX-SMOOTH: T_ref $([math]::Round($fx.T, 6)) N m (k_fan stored $($fx.kfan)), steady $([math]::Round($fx.rpm, 2)) rpm at $($fx.steady.block * 10) s (spans $([math]::Round($fx.steady.span_rpm, 3)) rpm, $([math]::Round($fx.steady.span_pm, 2)) Pa), state sha256 $($fx.hash), bisection: $($fx.log -join ' | '); no alpha_A stays in the box: $($boxTxt -join '; '); alpha_A 0.0525 n_sub 1: p_m $([math]::Round(($c0['p_m_Pa'] | Measure-Object -Minimum).Minimum, 0))-$([math]::Round(($c0['p_m_Pa'] | Measure-Object -Maximum).Maximum, 0)) Pa, p_b $([math]::Round(($pbv | Measure-Object -Minimum).Minimum, 0))-$([math]::Round(($pbv | Measure-Object -Maximum).Maximum, 0)) Pa, against the bound p_m < p_amb - 1 kPa = $($pAmb - 1000) Pa"; fx = $fx } }
    $loc = @($chosen.cs | ForEach-Object { Test-Local $_ }); $locF = @($loc | ForEach-Object { $_.fails })
    $lam = Get-Lambda $chosen.cs[0] $dtA; $lim = if ($dtA -ge 0.002) { 0.6 } else { 0.5 }
    $Th0 = $chosen.cs[2]['theta_deg'][0] - $chosen.cs[2]['omega_rad_s'][0] * $dtA * 180 / [math]::PI   # informative only (travel scale)
    $trav = $chosen.cs[2]['theta_deg'][-1] - $Th0
    $es = @((Get-E $chosen.cs 'rpm'), (Get-E $chosen.cs 'theta_deg' $trav), (Get-E $chosen.cs 'p_m_Pa'), (Get-E $chosen.cs 'p_b_Pa'))
    [pscustomobject]@{ status = 'ran'; fx = $fx; a = $chosen.a; box = $boxTxt; loc = $loc; locF = $locF; lam = $lam; lim = $lim; es = $es; floor = @($es | Where-Object { $_.e2 -le 100 * $_.eps }).Count -gt 0 }
}
function Fmt-A($A) {
    if ($A.status -ne 'ran') { return $A.text }
    "FX-SMOOTH: T_ref $([math]::Round($A.fx.T, 6)) N m (k_fan stored $($A.fx.kfan)), steady $([math]::Round($A.fx.rpm, 2)) rpm at $($A.fx.steady.block * 10) s (spans $([math]::Round($A.fx.steady.span_rpm, 3)) rpm, $([math]::Round($A.fx.steady.span_pm, 2)) Pa), state sha256 $($A.fx.hash); bisection $($A.fx.log.Count) runs; " +
    "alpha_A $($A.a) ($($A.box -join '; ')); local rule failures $($A.locF.Count)$(if ($A.locF.Count) { " (first $($A.locF[0]))" }); max c_k (n_sub 1): $(($A.loc[0].maxc.GetEnumerator() | ForEach-Object { "$($_.Key) $($_.Value.ToString('G4', $Inv))" }) -join ', '); " +
    "max |lambda| $([math]::Round($A.lam.lam, 2)) 1/s at tick $($A.lam.at), |lambda| h $([math]::Round($A.lam.lh, 4)) (limit $($A.lim)); " +
    (($A.es | ForEach-Object { "$($_.x): e1 $($_.e1.ToString('G4', $Inv)), e2 $($_.e2.ToString('G4', $Inv)), eps $($_.eps.ToString('G3', $Inv)), q $([math]::Round($_.q, 3))" }) -join '; ')
}
function Verdict($A) {
    if ($A.status -ne 'ran') { return $A.status }
    if ($A.locF.Count -gt 0 -or $A.lam.lh -gt $A.lim) { return 'INCONCLUSIVE' }
    if (@($A.es | Where-Object { $_.e2 -le $_.eps }).Count -gt 0) { return 'INCONCLUSIVE' }
    if (@($A.es | Where-Object { -not ($_.q -ge 3.2) }).Count -gt 0) { return 'FAIL' }
    return 'PASS'
}
$A1 = Invoke-A 0.001
if ($A1.status -eq 'ran' -and $A1.floor) {
    Add-Result 'V-09' 'A (1 ms ladder, information)' 'floor fallback triggered (some e2 <= 100 eps_x): reported for information only' (Fmt-A $A1) '-' 'INFO' 'out/V09A_dt1000us_*, V09A/'
    $A2 = Invoke-A 0.002
    Add-Result 'V-09' 'A (2 ms ladder)' 'FX-SMOOTH at 2 ms; alpha_A in the box; local rule; |lambda| h <= 0.6 at h = 2 ms; for RPM, theta, p_m, p_b: e2 > eps_x and q >= 3.2' (Fmt-A $A2) 'q >= 0.8 p = 3.2' (Verdict $A2) 'out/V09A_dt2000us_*, V09A/'
} else {
    Add-Result 'V-09' 'A (1 ms ladder)' 'FX-SMOOTH; alpha_A in the box; local rule; |lambda| h <= 0.5 at h = 1 ms; for RPM, theta, p_m, p_b: e2 > eps_x and q >= 3.2 (floor fallback not triggered)' (Fmt-A $A1) 'q >= 0.8 p = 3.2' (Verdict $A1) 'out/V09A_dt1000us_*, V09A/'
}
Save-Results 'results_v09a.json'
