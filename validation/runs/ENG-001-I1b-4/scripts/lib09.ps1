# ENG-001 V-09 shared functions for VR1b rev 3 (lib09.ps1): a verbatim copy of run_v09.ps1 (rev 2) up to the B selection,
# except that Test-B takes the release time of the alpha_B hold (cases d2.13: 3.0 s; d2.11/d2.12: 4.0 s). validation_engineer.
# Not production code. Ladder dt, dt/2, dt/4 (1, 0.5, 0.25 ms), load-time n_sub (h shrinks with dt), inputs by N(t).
# Common sim times: the coarse grid (row k of dt, row 2k+1 of dt/2, row 4k+3 of dt/4 all end at (k+1) ms).
# eps_x = 1e-12 max|x| over the finest run (theta: the crank travel). e2 <= eps_x: INCONCLUSIVE for x. e1 > e2 is
# applied only where e1 > 10 eps_x ("at round-off floor" otherwise; the absolute thresholds still gate).
. "$PSScriptRoot\lib1b.ps1"
$dts = @(0.001, 0.0005, 0.00025); $twoPi = 2 * [math]::PI
$st0 = Get-Content "$Src\packages\bnr34_vspec2_2000\states\idle_warm.json" -Raw | ConvertFrom-Json; $Th0 = ([double]$st0.theta.rev * $twoPi + [double]$st0.theta.frac) * 180 / [math]::PI   # FX-IDLE start angle [deg]
function Cols($run, [string[]]$names) { $o = @{}; foreach ($n in $names) { $o[$n] = [double[]]@($run.trace | ForEach-Object { D $_.$n }) }; $o }
$Q = @('rpm', 'theta_deg', 'p_m_Pa', 'p_b_Pa', 'omega_rad_s', 'T_ind_Nm', 'T_fric_Nm', 'T_pump_Nm', 'T_load_Nm', 'T_start_Nm', 'dyno_I_Nm', 'limiter_active', 'fuel_cut')
function Invoke-Ladder([string]$id, [hashtable]$sc, [string[]]$extra = @()) {
    $out = @()
    foreach ($dt in $dts) {
        $s = $sc.Clone(); $s.dt = $dt; $tag = "${id}_dt$([math]::Round($dt * 1e6))us"
        $r = Invoke-B $tag $s $extra -OkExit @(0, 1, 2, 3, 4)
        $c = Cols $r $Q; $ev = @(Get-Content "$($r.dir)\events.jsonl" -ErrorAction SilentlyContinue | Where-Object { $_ } | ForEach-Object { $_ | ConvertFrom-Json })
        $out += [pscustomobject]@{ dt = $dt; run = $r; c = $c; n = $r.trace.Count; ev = $ev; nsub = $r.run.n_sub; fault = $r.run.fault; exit = $r.exit }
    }
    , $out
}
# Errors over coarse-grid rows [k0, k1) (coarse indices). Returns e1, e2, eps, q, floor/monotonic verdicts.
function Get-Err($L, [string]$x, [int]$k0, [int]$k1, [double]$scale = [double]::NaN) {
    $a = $L[0].c[$x]; $b = $L[1].c[$x]; $f = $L[2].c[$x]; $e1 = 0.0; $e2 = 0.0
    for ($k = $k0; $k -lt $k1; $k++) { $d1 = [math]::Abs($a[$k] - $b[2 * $k + 1]); $d2 = [math]::Abs($b[2 * $k + 1] - $f[4 * $k + 3]); if ($d1 -gt $e1) { $e1 = $d1 }; if ($d2 -gt $e2) { $e2 = $d2 } }
    $mx = if ([double]::IsNaN($scale)) { ($f | ForEach-Object { [math]::Abs($_) } | Measure-Object -Maximum).Maximum } else { $scale }
    $eps = 1e-12 * $mx; $q = if ($e2 -gt 0) { [math]::Log($e1 / $e2, 2) } else { [double]::NaN }
    $mono = if ($e2 -le $eps) { 'INCONCLUSIVE (e2 <= eps)' } elseif ($e1 -le 10 * $eps) { 'floor' } elseif ($e1 -gt $e2) { 'ok' } else { 'not monotonic' }
    [pscustomobject]@{ x = $x; e1 = $e1; e2 = $e2; eps = $eps; q = $q; mono = $mono }
}
function Fmt($e) { "$($e.x): e1 $($e.e1.ToString('G4', $Inv)), e2 $($e.e2.ToString('G4', $Inv)), q $([math]::Round($e.q, 2)), $($e.mono)" }
function Test-Nonfinite($L) { $n = 0; foreach ($ld in $L) { foreach ($row in $ld.run.trace) { foreach ($p in $row.PSObject.Properties) { if ($p.Name -ne 'hash' -and "$($p.Value)" -match '(?i)nan|inf') { $n++ } } } }; $n }
# Plenum oscillation (attribution rule 1): p_m tick change alternates sign for >= 10 consecutive ticks, each > 1 Pa;
# T_load alternation over the same ticks makes it a PI limit cycle (INCONCLUSIVE) instead of a scheme FAIL.
function Find-Osc($lv) {
    $p = $lv.c['p_m_Pa']; $t = $lv.c['T_load_Nm']; $run = 0; $found = @()
    for ($k = 2; $k -lt $p.Count; $k++) {
        $d0 = $p[$k - 1] - $p[$k - 2]; $d1 = $p[$k] - $p[$k - 1]
        if ([math]::Abs($d0) -gt 1 -and [math]::Abs($d1) -gt 1 -and [math]::Sign($d0) -ne [math]::Sign($d1)) { $run++ } else { $run = 0 }
        if ($run -eq 9) {   # 10 consecutive changes alternating
            $alt = $true; for ($j = $k - 9; $j -le $k; $j++) { $a0 = $t[$j - 1] - $t[$j - 2]; $a1 = $t[$j] - $t[$j - 1]; if (-not ($a0 -ne 0 -and $a1 -ne 0 -and [math]::Sign($a0) -ne [math]::Sign($a1))) { $alt = $false } }
            $found += [pscustomobject]@{ tick = $k; pi = $alt }
        }
    }
    return $found   # not wrapped: an empty result must stay empty when collected
}
# Events: order identical (cyl, kind, angle) and crossing-time error x omega in crank degrees.
function Test-Events($L) {
    # Order compared over the common prefix (the runs' crank travel differs, so the event counts differ).
    $m = ($L | ForEach-Object { $_.ev.Count } | Measure-Object -Minimum).Minimum
    $sig = @($L | ForEach-Object { ($_.ev[0..($m - 1)] | ForEach-Object { "$($_.cyl)|$($_.kind)|$($_.angle_rev)|$($_.angle_frac.ToString('R', $Inv))" }) -join ';' })
    $same = $sig[0] -eq $sig[1] -and $sig[1] -eq $sig[2]; $mx1 = 0.0; $mx2 = 0.0; $at1 = -1
    $w = $L[2].c['omega_rad_s']
    for ($i = 0; $i -lt $m; $i++) {
        if ("$($L[0].ev[$i].cyl)|$($L[0].ev[$i].kind)|$($L[0].ev[$i].angle_rev)" -ne "$($L[2].ev[$i].cyl)|$($L[2].ev[$i].kind)|$($L[2].ev[$i].angle_rev)") { break }
        $t = @(0..2 | ForEach-Object { ([double]$L[$_].ev[$i].tick + [double]$L[$_].ev[$i].frac) * $L[$_].dt })
        $wf = $w[[int]$L[2].ev[$i].tick] * 180 / [math]::PI
        $d1 = [math]::Abs($t[0] - $t[1]) * $wf; $d2 = [math]::Abs($t[1] - $t[2]) * $wf
        if ($d1 -gt $mx1) { $mx1 = $d1; $at1 = [int]$L[0].ev[$i].tick }; if ($d2 -gt $mx2) { $mx2 = $d2 }
    }
    [pscustomobject]@{ same = $same; counts = "$(@($L | ForEach-Object { $_.ev.Count }) -join '/') (compared $m)"; deg1 = $mx1; deg2 = $mx2; at1 = $at1 }
}function Get-TorqueErr($L, [int]$k0, [int]$k1) {
    $f = $L[2].c; $net = 0.0; for ($k = 0; $k -lt $f['rpm'].Count; $k++) { $v = [math]::Abs($f['T_ind_Nm'][$k] - $f['T_fric_Nm'][$k] - $f['T_pump_Nm'][$k] - $f['T_load_Nm'][$k] + $f['T_start_Nm'][$k]); if ($v -gt $net) { $net = $v } }
    $terms = @('T_ind_Nm', 'T_fric_Nm', 'T_pump_Nm', 'T_load_Nm', 'T_start_Nm') | ForEach-Object { Get-Err $L $_ $k0 $k1 }
    $worst = ($terms | ForEach-Object { [math]::Max($_.e1, $_.e2) } | Measure-Object -Maximum).Maximum
    [pscustomobject]@{ net = $net; terms = $terms; worst = $worst; ok = $worst -le 0.02 * $net }
}
# Evaluates one B ladder (cases d2.10/d2.11 checks and thresholds). Returns the verdict, the text and the run set.
function Test-B([string]$tag, [double]$hold, [string[]]$extra = @(), [double]$release = 4.0) {
    $tap = New-Inputs @(@(0.0, 'in.accelerator_analog', 0.0), @(0.5, 'in.accelerator_analog', 1.0), @(0.6, 'in.accelerator_analog', 0.0), @(2.0, 'in.accelerator_analog', $hold), @($release, 'in.accelerator_analog', 0.0))
    $LB = Invoke-Ladder $tag @{ duration_s = 10; inputs = $tap } $extra
    $nB = $LB[0].n; $okLen = $LB[1].n -eq 2 * $nB -and $LB[2].n -eq 4 * $nB
    $th = $LB[2].c['theta_deg']; $trav = $th[-1] - $Th0
    $eR = Get-Err $LB 'rpm' 0 $nB; $eT = Get-Err $LB 'theta_deg' 0 $nB $trav; $eM = Get-Err $LB 'p_m_Pa' 0 $nB; $eP = Get-Err $LB 'p_b_Pa' 0 $nB
    $thEnd1 = [math]::Abs($LB[0].c['theta_deg'][-1] - $LB[1].c['theta_deg'][-1]); $thEnd2 = [math]::Abs($LB[1].c['theta_deg'][-1] - $LB[2].c['theta_deg'][-1])
    $peak = ($LB[2].c['rpm'] | Measure-Object -Maximum).Maximum; $tq = Get-TorqueErr $LB 0 $nB; $evB = Test-Events $LB; $nf = Test-Nonfinite $LB
    $abs = [math]::Max($eR.e1, $eR.e2) -le 0.005 * $peak -and [math]::Max($thEnd1, $thEnd2) -le 0.002 * $trav -and $tq.ok -and [math]::Max($eM.e1, $eM.e2) -le 1000 -and [math]::Max($eP.e1, $eP.e2) -le 1000 -and [math]::Max($evB.deg1, $evB.deg2) -le 0.1
    $monoBad = @($eR, $eT, $eM, $eP | Where-Object { $_.mono -eq 'not monotonic' }).Count; $inc = @($eR, $eT, $eM, $eP | Where-Object { $_.mono -like 'INCONCLUSIVE*' }).Count
    $resB = if (-not $okLen -or $nf -gt 0 -or -not $evB.same -or -not $abs -or $monoBad -gt 0) { 'FAIL' } elseif ($inc -gt 0) { 'INCONCLUSIVE' } else { 'PASS' }
    # Informative: errors before the rev limiter first engages in any of the three runs (coarse ticks), and after it.
    $kl = $nB; foreach ($j in 0..2) { $la = $LB[$j].c['limiter_active']; for ($i = 0; $i -lt $la.Count; $i++) { if ($la[$i] -ne 0) { $kc = [int][math]::Floor($i * $LB[$j].dt / 0.001); if ($kc -lt $kl) { $kl = $kc }; break } } }
    $pre = @('rpm', 'p_m_Pa', 'p_b_Pa') | ForEach-Object { Get-Err $LB $_ 0 $kl }; $preT = Get-Err $LB 'theta_deg' 0 $kl $trav
    $txt = "ticks $(@($LB | ForEach-Object { $_.n }) -join '/'), n_sub $(@($LB | ForEach-Object { $_.nsub }) -join '/'), non-finite $nf; $(Fmt $eR) (peak $([math]::Round($peak, 1)) rpm); $(Fmt $eT) (travel $([math]::Round($trav, 1)) deg); theta(end) diffs $($thEnd1.ToString('G4', $Inv))/$($thEnd2.ToString('G4', $Inv)) deg; $(Fmt $eM); $(Fmt $eP); torque worst diff $($tq.worst.ToString('G4', $Inv)) N m vs 2 % of peak |net| $([math]::Round(0.02 * $tq.net, 2)) ($(($tq.terms | ForEach-Object { "$($_.x) q $([math]::Round($_.q, 2))" }) -join ', ')); events $($evB.counts), order identical $($evB.same), time error x omega $($evB.deg1.ToString('G4', $Inv))/$($evB.deg2.ToString('G4', $Inv)) deg (worst e1 at dt-tick $($evB.at1)); turbo shaft speed: not logged (illustrative, not gated)"
    $sw = @(0..2 | ForEach-Object { $j = $_; $fcut = $LB[$j].c['fuel_cut']; $ia = @($LB[$j].run.trace | ForEach-Object { [int]$_.idle_active }); $c1 = @(1..($fcut.Count - 1) | Where-Object { $fcut[$_] -ne $fcut[$_ - 1] }).Count; $c2 = @(1..($ia.Count - 1) | Where-Object { $ia[$_] -ne $ia[$_ - 1] }).Count; "dt $($LB[$j].dt * 1000) ms: fuel_cut changes $c1, idle_active changes $c2" }) -join '; '
    $peaks = @($LB | ForEach-Object { ($_.c['rpm'] | Measure-Object -Maximum).Maximum }); $lim = @($LB | ForEach-Object { @($_.c['limiter_active'] | Where-Object { $_ -ne 0 }).Count })
    [pscustomobject]@{ res = $resB; txt = $txt; LB = $LB; kl = $kl; pre = @($pre + $preT); peaks = $peaks; lim = $lim; sw = $sw }
}
