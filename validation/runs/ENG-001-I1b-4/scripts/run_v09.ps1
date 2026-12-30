# ENG-001 V-09 B and C (C1-C4) and the fastest-dynamics rule, I1b (cases draft 2.12 / ENG-001-V13). validation_engineer.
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
function Test-B([string]$tag, [double]$hold, [string[]]$extra = @()) {
    $tap = New-Inputs @(@(0.0, 'in.accelerator_analog', 0.0), @(0.5, 'in.accelerator_analog', 1.0), @(0.6, 'in.accelerator_analog', 0.0), @(2.0, 'in.accelerator_analog', $hold), @(4.0, 'in.accelerator_analog', 0.0))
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
$Bexp = 'ladder 1/0.5/0.25 ms: e1 > e2 (floor rule) for RPM, theta, p_m, p_b; event order identical; thresholds: RPM <= 0.5 % of peak, theta(end) <= 0.2 % of travel, torque terms <= 2 % of peak |net|, p_m and p_b <= 1 kPa, event time error x omega <= 0.1 deg'
# d2.10 scenario (IN-TAP-HOLD, hold 0.3): information only since cases d2.11 (crosses the rev limiter).
$b0 = Test-B 'V09B' 0.3; $LB0run = $b0.LB[0].run.run
Add-Result 'V-09' 'B (d2.10 IN-TAP-HOLD, information)' "d2.10 scenario, $Bexp" "verdict under the d2.10 checks: $($b0.res); $($b0.txt)" 'as stated [INT]' 'INFO' 'out/V09B_dt*' 'Crosses the 8,000 rpm limiter (discrete switch); replaced by IN-TAP-HOLD-B in cases d2.11 (lead ruling 2 after VR1b rev 1).'
Add-Result 'V-09' 'B (d2.10, pre-limiter agreement)' 'informative: the same errors over ticks before the rev limiter first engages in any ladder run' "limiter first active at coarse tick $($b0.kl); $(($b0.pre | ForEach-Object { Fmt $_ }) -join '; ')" '-' 'INFO' 'out/V09B_dt*'
# d2.11 IN-TAP-HOLD-B: alpha_B = largest of {0.2, 0.15, 0.1, 0.05} with limiter_active = 0 on every tick and peak <= 7,500 rpm in every ladder run.
$sel = @(); $bB = $null
foreach ($aB in 0.2, 0.15, 0.1, 0.05) {
    $x = Test-B "V09B2_a$($aB.ToString($Inv))" $aB @('--freeze-idle-pi')   # d2.12 (R13v M-1)
    $qual = @(0..2 | Where-Object { $x.lim[$_] -ne 0 -or $x.peaks[$_] -gt 7500 }).Count -eq 0
    $sel += "alpha_B $aB`: peak rpm $(($x.peaks | ForEach-Object { [math]::Round($_, 1) }) -join '/'), limiter ticks $($x.lim -join '/'), qualifies $qual"
    if ($qual) { $bB = $x; $bB | Add-Member -NotePropertyName a -NotePropertyValue $aB; break }
}
if (-not $bB) { Add-Result 'V-09' 'B' "IN-TAP-HOLD-B (cases d2.11): $Bexp" "no alpha_B qualifies: $($sel -join '; ')" 'as stated [INT]' 'INCONCLUSIVE' 'out/V09B2_*' }
else { Add-Result 'V-09' 'B' "IN-TAP-HOLD-B (cases d2.11/d2.12; --freeze-idle-pi; hold alpha_B over 2-4 s chosen by the pre-registered rule; any failure is a FAIL): $Bexp" "selection: $($sel -join '; '); chosen alpha_B $($bB.a). $($bB.txt); switches (reported, not gated): $($bB.sw)" 'as stated [INT]' $bB.res "out/V09B2_a$($bB.a.ToString($Inv))_dt*" 'Scenario pre-registered in cases d2.11 (V12) and d2.12 (V13, --freeze-idle-pi) after the VR1b rev 1 B FAIL; thresholds unchanged.' }
# ---------- C1-C3: WOT stiffness at the H1 points ----------
$Kp = 21.6; $Tmax = 600.0
$cRes = @{}
foreach ($cp in @(@{ id = 'C1'; n = 4400; ex = @() }, @{ id = 'C2'; n = 6800; ex = @() }, @{ id = 'C3'; n = 8000; ex = @('--no-limiter') })) {
    $sc = @{ duration_s = 5; inputs = (New-Inputs @(@(0.0, 'in.dyno_mode', 2), @(0.0, 'in.dyno_setpoint', $cp.n), @(0.0, 'in.accelerator_analog', 1.0))) }
    $L = Invoke-Ladder "V09$($cp.id)" $sc $cp.ex; $nC = $L[0].n; $nf = Test-Nonfinite $L
    $osc = @($L | ForEach-Object { Find-Osc $_ } | Where-Object { $null -ne $_ }); $oscS = @($osc | Where-Object { -not $_.pi }).Count; $oscPI = @($osc | Where-Object { $_.pi }).Count
    $per = @(); $okHold = $true; $wind = $false; $Iout = 0; $notSettled = $false
    foreach ($ld in $L) {
        $r = $ld.c['rpm']; $tl = $ld.c['T_load_Nm']; $ii = $ld.c['dyno_I_Nm']; $k3 = [int][math]::Round(3.0 / $ld.dt)
        $ov = (($r | Measure-Object -Maximum).Maximum) - $cp.n; $bad = @($k3..($ld.n - 1) | Where-Object { [math]::Abs($r[$_] - $cp.n) -gt 20 }).Count
        $Iout += @($ii | Where-Object { $_ -lt 0 -or $_ -gt $Tmax }).Count
        $held0 = @(0..($ld.n - 1) | Where-Object { $r[$_] -gt $cp.n -and $tl[$_] -eq 0 }).Count
        $faulted = $ld.n -lt [int][math]::Round(5.0 / $ld.dt) -or ($null -ne $ld.fault -and "$($ld.fault)" -ne '' -and "$($ld.fault)" -ne 'none')
        if (($ov -gt 500 -or $faulted -or $bad -gt 0) -and $held0 -gt 0) { $wind = $true }
        if ($bad -gt 0 -or $faulted) { $notSettled = $true; $okHold = $false }
        $dpb = (@($k3..($ld.n - 1) | ForEach-Object { $ld.c['p_m_Pa'][$_] - $ld.c['p_b_Pa'][$_] }) | Measure-Object -Maximum).Maximum
        $per += "dt $($ld.dt * 1000) ms: ticks $($ld.n), n_sub $($ld.nsub), overshoot $([math]::Round($ov, 1)) rpm, hold ticks off > 20 rpm $bad, max p_m - p_b in hold $([math]::Round($dpb, 1)) Pa (info)"
    }
    $kh = [int][math]::Round(3.0 / 0.001); $kE = [math]::Min($nC, $L[1].n / 2)
    $eR = Get-Err $L 'rpm' $kh $kE; $eM = Get-Err $L 'p_m_Pa' $kh $kE; $eP = Get-Err $L 'p_b_Pa' $kh $kE
    $th = $L[2].c['theta_deg']; $trav = $th[-1] - $Th0
    $eT = Get-Err $L 'theta_deg' $kh $kE $trav; $peak = ($L[2].c['rpm'] | Measure-Object -Maximum).Maximum; $tq = Get-TorqueErr $L $kh $kE
    $thEnd = [math]::Max([math]::Abs($L[0].c['theta_deg'][-1] - $L[1].c['theta_deg'][-1]), [math]::Abs($L[1].c['theta_deg'][-1] - $L[2].c['theta_deg'][-1]))
    $abs = [math]::Max($eR.e1, $eR.e2) -le 0.005 * $peak -and $thEnd -le 0.002 * $trav -and $tq.ok -and [math]::Max($eM.e1, $eM.e2) -le 1000 -and [math]::Max($eP.e1, $eP.e2) -le 1000
    $monoBad = @($eR, $eT, $eM, $eP | Where-Object { $_.mono -eq 'not monotonic' }).Count; $inc = @($eR, $eT, $eM, $eP | Where-Object { $_.mono -like 'INCONCLUSIVE*' }).Count
    $res = if ($nf -gt 0 -or $oscS -gt 0) { 'FAIL (scheme)' } elseif ($oscPI -gt 0) { 'INCONCLUSIVE (PI limit cycle)' } elseif ($wind -or $Iout -gt 0) { 'FAIL (dyno PI conformance)' } elseif ($notSettled) { 'FAIL (operating point not reached)' } elseif (-not $abs -or $monoBad -gt 0) { 'FAIL' } elseif ($inc -gt 0) { 'INCONCLUSIVE' } else { 'PASS' }
    $cRes[$cp.id] = $L
    Add-Result 'V-09' $cp.id "WOT, dyno constant_speed $($cp.n) rpm$(if ($cp.ex) { ', --no-limiter' }), 5 s at 1/0.5/0.25 ms: attribution rules; |RPM - set| <= 20 from 3.0 to 5.0 s at each dt; window thresholds (B table) and e1 > e2 (floor rule) for RPM, theta, p_m, p_b" "$($per -join '; '); non-finite $nf; plenum oscillations: scheme $oscS, PI $oscPI; I outside [0, 600] $Iout; window: $(Fmt $eR); $(Fmt $eT); theta(end) diff $($thEnd.ToString('G4', $Inv)) deg (0.2 % travel $([math]::Round(0.002 * $trav, 2))); $(Fmt $eM); $(Fmt $eP); torque worst $($tq.worst.ToString('G4', $Inv)) N m vs $([math]::Round(0.02 * $tq.net, 2))" 'as stated [INT]' $res "out/V09$($cp.id)_dt*"
}
# ---------- C4: setpoint up-step 4,400 -> 4,500 rpm at k_s = N(5.0 s), held 2 s, at dt only ----------
$sc = @{ duration_s = 7; inputs = (New-Inputs @(@(0.0, 'in.dyno_mode', 2), @(0.0, 'in.dyno_setpoint', 4400), @(0.0, 'in.accelerator_analog', 1.0), @(5.0, 'in.dyno_setpoint', 4500))) }
$r4 = Invoke-B 'V09C4' $sc; $c4 = Cols $r4 $Q; $ks = 5000
$pre = (($r4.trace[0..4999] | ForEach-Object { $_.hash }) -join ',') -eq (($cRes['C1'][0].run.trace | ForEach-Object { $_.hash }) -join ',')
$dW = $twoPi * 100 / 60; $tl = $c4['T_load_Nm']; $exp = $tl[$ks - 1] - $Kp * $dW; $err = $tl[$ks] - $exp
$set = @(6000..6999 | Where-Object { [math]::Abs($c4['rpm'][$_] - 4500) -gt 20 }).Count
$first = -1; for ($k = $ks; $k -lt 7000; $k++) { $okk = $true; for ($j = $k; $j -lt 7000; $j++) { if ([math]::Abs($c4['rpm'][$j] - 4500) -gt 20) { $okk = $false; break } }; if ($okk) { $first = $k; break } }
$exc = (($c4['rpm'][$ks..6999] | Measure-Object -Maximum).Maximum) - 4500
$nf4 = 0; foreach ($row in $r4.trace) { foreach ($p in $row.PSObject.Properties) { if ($p.Name -ne 'hash' -and "$($p.Value)" -match '(?i)nan|inf') { $nf4++ } } }
$ok4 = [math]::Abs($err) -le 15 -and $tl[$ks] -gt 0 -and $set -eq 0 -and $nf4 -eq 0
Add-Result 'V-09' 'C4' '|T_load(k_s) - (T_load(k_s-1) - Kp dw_set)| <= 15 N m and T_load(k_s) > 0; |RPM - 4,500| <= 20 from 6.0 s through 7.0 s' "first 5,000 ticks H equal to C1 at dt: $pre; T_load(k_s-1) $([math]::Round($tl[$ks - 1], 3)), T_load(k_s) $([math]::Round($tl[$ks], 3)), expected $([math]::Round($exp, 3)), error $([math]::Round($err, 3)) N m; ticks off > 20 rpm in [6, 7) s $set; settled (stays within 20 rpm) from t = $([math]::Round($first * 0.001, 3)) s ($([math]::Round(($first - $ks) * 0.001, 3)) s after k_s); past-setpoint excursion $([math]::Round($exc, 2)) rpm (reported, not gated); non-finite $nf4" '15 N m; 20 rpm [INT]' (PF $ok4) 'out/V09C4'
# ---------- Fastest dynamics rule (cases d2.12, R13v L-2: gate h lambda_max <= 1.0 on the load-time runs at dt, dt/2, dt/4) ----------
$tau = 0.000139; $fdT = @(); $fdOk = $true
foreach ($rr in $b0.LB) { $lmx = [double]$rr.run.run.lambda_max; $ns = [int]$rr.run.run.n_sub; $nsSrc = $rr.run.run.n_sub_source; $h = $rr.dt / $ns; $z = -$h * $lmx; $Rz = 1 + $z + $z * $z / 2 + [math]::Pow($z, 3) / 6 + [math]::Pow($z, 4) / 24
    $fdOk = $fdOk -and ($h * $lmx -le 1.0) -and $nsSrc -eq 'load'
    $fdT += "dt $($rr.dt * 1000) ms: n_sub $ns ($nsSrc), h $($h * 1000) ms, h lambda_max $([math]::Round($h * $lmx, 5)), R(-h lambda_max) $([math]::Round($Rz, 4)), h/tau $([math]::Round($h / $tau, 3))" }
Add-Result 'V-09' 'fastest dynamics' 'cases d2.12: h lambda_max <= 1.0 (ADR-001 §5.1 design rule) on the load-time runs at dt, dt/2, dt/4 (hook-14 overrides excluded); tau reported = 0.139 ms (regularised WOT)' "lambda_max $lmx 1/s (run record); $($fdT -join '; ')" '1.0' (PF $fdOk) 'run.json of out/V09B_dt*; engineering/ENG-001_engine_spec.md §5.1; ADR-001 §5.1' 'Rule set after the VR1b rev 1 FAIL of the d2.10 rule (lead ruling 3, R13v L-2); looser than d2.10 (tau/10), disclosed. At dt = 1 ms the step is stable for the fastest mode but h is about 0.9 tau, so it does not resolve tau; accuracy at the stiff points is shown by C1-C4.'
Save-Results 'results_v09.json'
