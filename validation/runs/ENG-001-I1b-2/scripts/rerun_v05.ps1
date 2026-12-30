# ENG-001 VR1b: I1b rerun of V-05 a-i, j1-j3 (FX-IDLE; j1 on engine_off with ignition start) plus j1b, the thermodynamic
# record and vehicle.speed (cases V11). Copy of validation/scripts/I1a/run_v05.ps1 (unchanged there); edits marked "I1b:". validation_engineer, 2026-12-30.
# NOTE PowerShell variable names are case-insensitive: never reuse a name that differs only in case.
. "$PSScriptRoot\libport.ps1"   # I1b
# I1b: FX-IDLE does not start at theta = 0. Probe theta*_base at the pause (= theta_c(0)) and place per the case:
# theta_target = first unwrapped angle with phase phi0 that is >= theta*_base + 1 deg; Delta0 = theta_target - theta*_base.
$probe = Invoke-Scen 'V05_probe' @{ initial_state = 'prescribed'; ops = @(@{ op = 'pause' }) }
$B0 = $probe.ops[0].paused.theta_star_base; $r0 = [long]$B0.rev; $f0 = [double]$B0.frac; $B0deg = [double]$B0.deg
function Get-Target([double]$phi) { $t = 720.0 * [math]::Ceiling((($B0deg + 1.0) - $phi) / 720.0) + $phi; if ($t -lt $B0deg + 1.0) { $t += 720.0 }; return $t }
$vsBad = 0; $vsN = 0; $thermo = @()
$EM = Get-EventModel   # firing order, TDC offsets, valve and spark phases read from data/BNR34.engine.params.json
$script:fGroups = 0
$ko = @{ TDC = 0; BDC = 1; EVO = 2; EVC = 3; IVO = 4; IVC = 5; spark = 6 }
$expCount = @{ TDC = 2; BDC = 2; IVO = 1; IVC = 1; EVO = 1; EVC = 1; spark = 1 }

# Index trace rows by exact (rev, frac) so theta_core can be located.
function Index-Trace($run) {
    $ix = @{}; for ($i = 0; $i -lt $run.trace.Count; $i++) { $ix["$($run.trace[$i].theta_rev)|$((D $run.trace[$i].theta_frac).ToString('R', $Inv))"] = $i }; return $ix
}
# Minimality check for one step result. Returns '' if ok, else a reason.
function Test-Min($run, $ix, $res, [long]$r0, [double]$f0) {
    $tc = $res.theta_core; $ts = $res.theta_star
    if ($res.ticks_run -eq 0) { if ((Cmp-Ang $ts.rev $ts.frac $tc.rev $tc.frac) -le 0) { return '' } else { return 'zero ticks but theta* > theta_c' } }
    $key = "$($tc.rev)|$(([double]$tc.frac).ToString('R', $Inv))"
    if (-not $ix.ContainsKey($key)) { return "theta_core not found in trace" }
    $row = $ix[$key]
    if ($row -ne $res.k_end - 1) { return "theta_core row $row vs k_end $($res.k_end)" }
    if ($row -eq 0) { $pr = $r0; $pf = $f0 } else { $pr = [long]$run.trace[$row - 1].theta_rev; $pf = D $run.trace[$row - 1].theta_frac }
    $c1 = Cmp-Ang $pr $pf $ts.rev $ts.frac; $c2 = Cmp-Ang $ts.rev $ts.frac $tc.rev $tc.frac
    if ($c1 -lt 0 -and $c2 -le 0) { return '' } else { return "not minimal at k_end $($res.k_end)" }
}
function Ang($o) { return [pscustomobject]@{ rev = [long]$o.rev; frac = [double]$o.frac; deg = [double]$o.deg } }

$phis = @(0, 37.5, 359.9, 719.99)
$runsDef = @(@{ n = 'A'; deg = 720; rep = 1 }, @{ n = 'B'; deg = 1; rep = 720 }, @{ n = 'C'; deg = 10; rep = 72 })
$agg = @{ groups = @(); a = @(); b = @(); c = @(); d = @(); e = @(); f = @(); h = @(); i = @(); place = @() }
$bad = @{ a = 0; b = 0; c = 0; d = 0; e = 0; f = 0; h = 0; place = 0 }
$zeroSteps = 0; $totalSteps = 0
foreach ($phi in $phis) {
    $tgt = Get-Target $phi; $d0 = $tgt - $B0deg   # I1b
    $ends = @()
    foreach ($rd in $runsDef) {
        $id = "V05_phi$($phi.ToString($Inv))_$($rd.n)"
        $run = Invoke-Scen $id @{ initial_state = 'prescribed'; ops = @(@{ op = 'pause' }, @{ op = 'step_angle'; deg = $d0; repeat = 1; log = 'each' }, @{ op = 'kin' }, @{ op = 'snapshot' },
                @{ op = 'step_angle'; deg = $rd.deg; repeat = $rd.rep; log = 'each' }, @{ op = 'kin' }, @{ op = 'snapshot' }) }   # I1b: snapshots
        $ix = Index-Trace $run
        $steps = @($run.ops | Where-Object { $_.op -eq 'step_angle' })
        $kins = @($run.ops | Where-Object { $_.op -eq 'kin' })
        $s0 = Ang $steps[0].result.theta_star
        if ([math]::Abs($s0.deg - $tgt) -gt 1e-9) { $bad.place++; $agg.place += "$id placement theta*=$($s0.deg) target $tgt" }   # I1b
        foreach ($sn in @($run.ops | Where-Object { $_.op -eq 'snapshot' })) { $vsN++; if ($sn.snapshot.signals.'vehicle.speed' -ne 0) { $vsBad++ } }   # I1b
        # c, i, and closed form on every call
        foreach ($st in $steps) {
            $totalSteps++; if ($st.result.ticks_run -eq 0) { $zeroSteps++ }
            $why = Test-Min $run $ix $st.result $r0 $f0   # I1b: start angle of FX-IDLE
            if ($why) { $bad.c++; $agg.c += "$id call $($st.call): $why" }
            $cf = $st.result.theta_star_base.deg + $st.result.n * $st.result.delta_deg
            if ([math]::Abs($cf - $st.result.theta_star.deg) -gt 1e-9) { $bad.a++; $agg.a += "$id call $($st.call): closed form off by $($cf - $st.result.theta_star.deg)" }
        }
        $se = Ang $steps[-1].result.theta_star
        if ([math]::Abs(($se.deg - $s0.deg) - 720) -gt 1e-9) { $bad.a++; $agg.a += "$id travel $($se.deg - $s0.deg)" }
        # b cams
        $k0 = $kins[0].kinematics; $k1 = $kins[1].kinematics
        foreach ($cam in 'intake_cam', 'exhaust_cam') {
            if ([math]::Abs(($k1.$cam.deg - $k0.$cam.deg) - 360) -gt 1e-9) { $bad.b++; $agg.b += "$id $cam advance $($k1.$cam.deg - $k0.$cam.deg)" }
            foreach ($kk in $k0, $k1) { if ([math]::Abs($kk.$cam.deg / $kk.theta.deg - 0.5) -gt 1e-12) { $bad.b++; $agg.b += "$id $cam ratio" } }
        }
        # d, e geometry
        for ($c = 0; $c -lt 6; $c++) {
            $x0 = $k0.cylinders[$c]; $x1 = $k1.cylinders[$c]
            foreach ($q in @(@('piston_s_m', 1e-9), @('rod_angle_deg', 1e-9), @('intake_lift_m', 1e-9), @('exhaust_lift_m', 1e-9))) {
                if ([math]::Abs($x1.($q[0]) - $x0.($q[0])) -gt $q[1]) { $bad.d++; $agg.d += "$id cyl $($x0.cyl) $($q[0]) diff $($x1.($q[0]) - $x0.($q[0]))" }
            }
            if ($x1.stroke -ne $x0.stroke) { $bad.e++; $agg.e += "$id cyl $($x0.cyl) stroke $($x0.stroke)->$($x1.stroke)" }
        }
        # f events in (theta*0, theta*_end]
        $ev = @(Get-Events $run | Where-Object { (Cmp-Ang $_.angle_rev $_.angle_frac $s0.rev $s0.frac) -gt 0 -and (Cmp-Ang $_.angle_rev $_.angle_frac $se.rev $se.frac) -le 0 })
        $cnt = @{}; foreach ($e in $ev) { $key = "$($e.cyl)|$($e.kind)"; $cnt[$key] = 1 + [int]$cnt[$key] }
        foreach ($cy in 1..6) { foreach ($kd in $expCount.Keys) { $got = [int]$cnt["$cy|$kd"]; if ($got -ne $expCount[$kd]) { $bad.f++; $agg.f += "$id cyl $cy $kd count $got" } } }
        # f (C2.12, exact): groups by the data-derived angle (lib.ps1 Get-EventModel / Test-EventGroups, data/BNR34.engine.params.json).
        $tg = Test-EventGroups $ev $EM $id
        foreach ($pr in $tg.problems) { $bad.f++; $agg.f += $pr }
        if ($tg.triples -ne 6 -or $tg.pairs -ne 12 -or $tg.singles -ne 12) { $bad.f++; $agg.f += "$id group sizes: singles $($tg.singles), pairs $($tg.pairs), triples $($tg.triples) (expected 12 singles, 12 pairs, 6 triples)" }
        $agg.groups += "$id singles $($tg.singles) pairs $($tg.pairs) triples $($tg.triples)"; $script:fGroups += $tg.multi
        $ra0 = [int]$steps[0].result.k_end - 1; $ra1 = [int]$steps[-1].result.k_end - 1   # I1b: thermodynamic record (information)
        $thermo += "$id p_m $([math]::Round((D $run.trace[$ra0].p_m_Pa), 1))->$([math]::Round((D $run.trace[$ra1].p_m_Pa), 1)) Pa, rpm $([math]::Round((D $run.trace[$ra0].rpm), 2))->$([math]::Round((D $run.trace[$ra1].rpm), 2))"
        $ends += [pscustomobject]@{ run = $rd.n; k_end = $steps[-1].result.k_end; hash = $steps[-1].hash; deg = $se.deg; rev = $se.rev; frac = $se.frac }
    }
    $k1s = @($ends.k_end | Select-Object -Unique).Count; $h1s = @($ends.hash | Select-Object -Unique).Count; $t1s = @($ends | ForEach-Object { "$($_.rev)|$($_.frac.ToString('R',$Inv))" } | Select-Object -Unique).Count
    if ($k1s -ne 1 -or $h1s -ne 1 -or $t1s -ne 1) { $bad.h++ }
    $agg.h += "phi $($phi): k_end $(@($ends.k_end) -join '/'), H $(@($ends.hash) -join '/'), theta*_end distinct values $t1s"
}
function Line($k) { if ($bad[$k] -eq 0) { 'none' } else { "$($bad[$k]) violations; first: $(($agg[$k] | Select-Object -First 3) -join ' | ')" } }
Add-Result 'V-05' 'start' 'theta* placed exactly at the target (first angle with phase phi0 >= theta*_base + 1 deg; FX-IDLE theta*_base from the pause)' "violations: $(Line 'place')" '1e-9 deg' (PF ($bad.place -eq 0)) 'out/rerun/V05_*'
Add-Result 'V-05' 'a' 'theta*_end - theta*0 = 720 deg; theta* = base + n*delta on every call' "12 runs; $(Line 'a')" '1e-9 deg' (PF ($bad.a -eq 0)) 'out/rerun/V05_*'
Add-Result 'V-05' 'b' 'both cams advance 360 deg; cam/crank ratio 0.5 (tautological guard)' "12 runs; $(Line 'b')" '1e-9 deg; 1e-12' (PF ($bad.b -eq 0)) 'out/rerun/V05_*'
Add-Result 'V-05' 'c' 'tick minimality after every step call (k_end-1 < theta* <= k_end, or zero ticks if theta* <= theta_c)' "$totalSteps calls; $(Line 'c')" 'exact' (PF ($bad.c -eq 0)) 'out/rerun/V05_*'
Add-Result 'V-05' 'd' 'piston pin, rod angle, all valve lifts equal at theta*0 and theta*_end' "12 runs x 6 cyl; $(Line 'd')" '1e-9 m; 1e-9 deg' (PF ($bad.d -eq 0)) 'out/rerun/V05_*'
Add-Result 'V-05' 'e' 'stroke label equal per cylinder' "$(Line 'e')" 'exact' (PF ($bad.e -eq 0)) 'out/rerun/V05_*'
Add-Result 'V-05' 'f' 'events in (theta*0, theta*_end]: per cyl 2 TDC, 2 BDC, 1 IVO/IVC/EVO/EVC/spark; each at its nominal phase from data/; events at one nominal angle share tick and bitwise fraction, ordered by firing position then kind (C2.12, exact); groups strictly ordered by (tick, frac); 6 TDC pairs, 6 BDC pairs, 6 IVC/EVC/IVO triples' "12 runs; $($script:fGroups) multi-event groups checked (18 per run expected: 216); $(Line 'f'); $($agg.groups[0]); event model from $($EM.source -replace [regex]::Escape($Root + '\'), '')" 'exact, no tolerance' (PF ($bad.f -eq 0)) 'out/rerun/V05_*'
$kinOut = & $Cli kin --package $Pkg --deg 0 | ConvertFrom-Json
$offs = @($kinOut[0].cylinders | ForEach-Object { [pscustomobject]@{ cyl = $_.cyl; off = (((-$_.cycle_angle_deg) % 720) + 720) % 720 } } | Sort-Object off)
$offOk = (-not (Same-Seq @($offs.cyl) @(1, 5, 3, 6, 2, 4))) -and @($offs | Where-Object { $e = [math]::Round($_.off / 120) * 120; [math]::Abs($_.off - $e) -gt 1e-9 }).Count -eq 0 -and @($offs | ForEach-Object { [math]::Round($_.off) } | Select-Object -Unique).Count -eq 6
Add-Result 'V-05' 'g' 'firing TDC offsets {0,120,...,600} each once, in order 1-5-3-6-2-4' "offsets: $((@($offs | ForEach-Object { "cyl $($_.cyl)=$($_.off)" })) -join ', ')" '1e-9 deg' (PF $offOk) 'vss_cli kin --deg 0'
Add-Result 'V-05' 'h' 'A, B, C end at same k_end with identical H and theta*_end' ($agg.h -join '; ') 'exact' (PF ($bad.h -eq 0)) 'out/rerun/V05_*'
Add-Result 'V-05' 'i' 'zero-tick steps allowed and counted; none leaves the core behind theta*' "zero-tick calls $zeroSteps of $totalSteps; minimality violations $($bad.c)" 'as c' (PF ($bad.c -eq 0)) 'out/rerun/V05_*'

# j1
# I1b: engine_off; in.ignition = start for the next tick after the resume; advance(1) until omega > 0, at most N(1 s).
# The number of advance(1) calls K is found by a probe run of the same schedule (1,000 advance(1) calls).
$j1pre = @(@{ op = 'pause' }, @{ op = 'step_angle'; deg = 5; repeat = 1; log = 'each' }, @{ op = 'step_angle'; deg = 10; repeat = 1; log = 'each' },
    @{ op = 'advance_until_angle'; delta_deg = (180 / [math]::PI) }, @{ op = 'resume' }, @{ op = 'submit'; channel = 'in.ignition'; value = 1; tick = 'next' })
$pr = Invoke-Scen 'V05_j1_probe' @{ initial_state = 'prescribed_stopped'; ops = ($j1pre + @(1..1000 | ForEach-Object { @{ op = 'advance'; ticks = 1 } })) }
$Kst = 0; for ($i = 0; $i -lt $pr.trace.Count; $i++) { if ((D $pr.trace[$i].omega_rad_s) -gt 0) { $Kst = $i + 1; break } }
$run = Invoke-Scen 'V05_j1' @{ initial_state = 'prescribed_stopped'; ops = ($j1pre + @(1..([math]::Max(1, $Kst)) | ForEach-Object { @{ op = 'advance'; ticks = 1 } }) + @(@{ op = 'pause' }, @{ op = 'step_angle'; deg = 10; repeat = 1; log = 'each' })) }
$ix = Index-Trace $run
$h0 = $run.run.initial_state_hash; $refs = @($run.ops[1], $run.ops[2], $run.ops[3]); $why = @()
foreach ($rf in $refs) {
    $r = $rf.result
    if ($r.status -ne 'crank stopped' -or $r.ticks_run -ne 0 -or $rf.hash -ne $h0) { $why += "$($rf.op): status $($r.status), ticks $($r.ticks_run), H $($rf.hash)" }
    if ($r.theta_star.deg -ne 0 -or $r.theta_star_base.deg -ne 0 -or $r.n -ne 0 -or $null -ne $r.delta_deg) { $why += "$($rf.op): bookkeeping theta*=$($r.theta_star.deg) base=$($r.theta_star_base.deg) n=$($r.n) delta=$($r.delta_deg)" }
}
$w1 = D $run.trace[[math]::Max(1, $Kst) - 1].omega_rad_s   # I1b: after K advance(1) calls
$fin = $run.ops[-1].result; $last = $run.trace[$fin.k_end - $fin.ticks_run - 1]
$baseOk = $fin.theta_star_base.rev -eq [long]$last.theta_rev -and [double]$fin.theta_star_base.frac -eq (D $last.theta_frac)
$okF = $fin.status -eq 'ok' -and $baseOk -and $fin.n -eq 1 -and $fin.delta_deg -eq 10 -and [math]::Abs($fin.theta_star.deg - ($fin.theta_star_base.deg + 10)) -le 1e-9
$mw = Test-Min $run $ix $fin 0 0.0   # engine_off starts at theta = 0
$ok = $why.Count -eq 0 -and $w1 -gt 0 -and $okF -and -not $mw
Add-Result 'V-05' 'j1' 'three calls at omega=0 refused "crank stopped", 0 ticks, H/tick and theta*, base, n, delta (unset) unchanged; after advance(1) omega>0 and step(10) accepted: base=theta_c at pause, n=1, delta=10, minimal' "refusal problems: $(if($why){$why -join ' | '}else{'none'}); advance(1) calls until omega > 0: $Kst (max 1,000); omega then $w1; final: status $($fin.status), base=theta_c $baseOk, n $($fin.n), delta $($fin.delta_deg), minimality $(if($mw){$mw}else{'ok'})" 'exact' $(if ($Kst -eq 0) { 'INCONCLUSIVE' } else { PF $ok }) 'out/rerun/V05_j1, out/rerun/V05_j1_probe' 'Under contract C2.9 advance(1) while paused would also re-sync theta*; here the advance runs after resume, as the case specifies.'

# j2, j3
$big = 1e6 * 180 / [math]::PI
$run = Invoke-Scen 'V05_j2' @{ initial_state = 'prescribed'; ops = @(@{ op = 'pause' }, @{ op = 'advance_until_angle'; delta_deg = $big }, @{ op = 'step_angle'; deg = 10; repeat = 1; log = 'each' }) }
$ix = Index-Trace $run
$j2 = $run.ops[1].result; $tc = $j2.theta_core
$ok2 = $j2.status -eq 'not reached' -and $j2.ticks_run -eq 10000 -and $j2.theta_star.rev -eq $tc.rev -and $j2.theta_star.frac -eq $tc.frac -and $j2.theta_star_base.rev -eq $tc.rev -and $j2.theta_star_base.frac -eq $tc.frac -and $j2.n -eq 0 -and $null -eq $j2.delta_deg
Add-Result 'V-05' 'j2' 'not reached after exactly N(10 s)=10,000 ticks; theta* = base = theta_c, n = 0, Delta unchanged (unset)' "status $($j2.status), ticks $($j2.ticks_run), theta*=theta_c $($j2.theta_star.frac -eq $tc.frac -and $j2.theta_star.rev -eq $tc.rev), base=theta_c $($j2.theta_star_base.frac -eq $tc.frac), n $($j2.n), Delta $(if($null -eq $j2.delta_deg){'unset (unchanged: no step size was set before)'}else{$j2.delta_deg})" 'exact' (PF $ok2) 'out/rerun/V05_j2'
$j3 = $run.ops[2].result; $mw = Test-Min $run $ix $j3 $r0 $f0   # I1b
$ok3 = $j3.status -eq 'ok' -and $j3.theta_star_base.rev -eq $tc.rev -and $j3.theta_star_base.frac -eq $tc.frac -and $j3.n -eq 1 -and [math]::Abs($j3.theta_star.deg - ($tc.deg + 10)) -le 1e-9 -and -not $mw
Add-Result 'V-05' 'j3' 'after j2, step(10): theta* = theta_c(j2) + 10 deg, n = 1, minimal' "status $($j3.status), base=theta_c(j2) $($j3.theta_star_base.frac -eq $tc.frac), n $($j3.n), theta*-base $($j3.theta_star.deg - $tc.deg), minimality $(if($mw){$mw}else{'ok'})" '1e-9 deg; exact' (PF $ok3) 'out/rerun/V05_j2'
$run = Invoke-Scen 'V05_j2b' @{ initial_state = 'prescribed'; ops = @(@{ op = 'pause' }, @{ op = 'step_angle'; deg = 5; repeat = 1; log = 'each' }, @{ op = 'advance_until_angle'; delta_deg = $big }) }
$s5 = $run.ops[1].result; $jb = $run.ops[2].result; $tcb = $jb.theta_core
$okb = $s5.status -eq 'ok' -and $s5.delta_deg -eq 5 -and $jb.status -eq 'not reached' -and $jb.ticks_run -eq 10000 -and $jb.delta_deg -eq 5 -and $jb.n -eq 0 -and $jb.theta_star.rev -eq $tcb.rev -and $jb.theta_star.frac -eq $tcb.frac -and $jb.theta_star_base.rev -eq $tcb.rev -and $jb.theta_star_base.frac -eq $tcb.frac
Add-Result 'V-05' 'j2 (Delta set)' 'R7v L-2: with Delta = 5 deg set by a step first, not reached keeps Delta = 5; theta* = base = theta_c, n = 0' "step(5): status $($s5.status), Delta $($s5.delta_deg); then advance_until_angle: status $($jb.status), ticks $($jb.ticks_run), Delta $($jb.delta_deg), n $($jb.n), theta*=base=theta_c $($jb.theta_star.frac -eq $tcb.frac -and $jb.theta_star_base.frac -eq $tcb.frac)" 'exact' (PF $okb) 'out/rerun/V05_j2b' 'Added after R7v; new run on the same frozen build.'

# ---------- I1b: j1b, thermodynamic record, vehicle.speed ----------
# j1b: FX-IDLE, paused, step(5) accepted; resume; in.ignition = off; run until omega = 0; pause; step(10) refused.
$pb = Invoke-Scen 'V05_j1b_probe' @{ initial_state = 'prescribed'; ops = @(@{ op = 'pause' }, @{ op = 'step_angle'; deg = 5; repeat = 1; log = 'each' }, @{ op = 'resume' },
    @{ op = 'submit'; channel = 'in.ignition'; value = 0; tick = 'next' }, @{ op = 'advance'; ticks = 10000 }) }
$kz = -1; for ($i = 0; $i -lt $pb.trace.Count; $i++) { if ((D $pb.trace[$i].omega_rad_s) -eq 0) { $kz = $i; break } }
if ($kz -lt 0) { Add-Result 'V-05' 'j1b' 'refusal keeps a set Delta' 'omega never reached 0 within 10 s after ignition off' 'exact' 'INCONCLUSIVE' 'out/rerun/V05_j1b_probe' } else {
    $k0 = [int]$pb.ops[1].result.k_end; $nAdv = $kz + 1 - $k0
    $run = Invoke-Scen 'V05_j1b' @{ initial_state = 'prescribed'; ops = @(@{ op = 'pause' }, @{ op = 'step_angle'; deg = 5; repeat = 1; log = 'each' }, @{ op = 'resume' },
        @{ op = 'submit'; channel = 'in.ignition'; value = 0; tick = 'next' }, @{ op = 'advance'; ticks = $nAdv }, @{ op = 'pause' }, @{ op = 'step_angle'; deg = 10; repeat = 1; log = 'each' }) }
    $s5 = $run.ops[1].result; $pz = $run.ops[5]; $rf = $run.ops[6]; $r = $rf.result; $lr = $run.trace[-1]
    $wEnd = D $lr.omega_rad_s; $tcP = $pz.paused.theta_core
    $atC = $r.theta_star_base.rev -eq [long]$lr.theta_rev -and [double]$r.theta_star_base.frac -eq (D $lr.theta_frac) -and $r.theta_star.rev -eq $tcP.rev -and [double]$r.theta_star.frac -eq [double]$tcP.frac
    $same = $r.delta_deg -eq $pz.paused.delta_deg -or ($null -eq $pz.paused.PSObject.Properties['delta_deg'])
    $ok = $s5.status -eq 'ok' -and $s5.delta_deg -eq 5 -and $wEnd -eq 0 -and $r.status -eq 'crank stopped' -and $r.ticks_run -eq 0 -and $rf.hash -eq $pz.hash -and [int]$r.k_end -eq [int]$pz.tick -and $r.delta_deg -eq 5 -and $r.n -eq 0 -and $atC -and $r.theta_star_base.deg -eq $pz.paused.theta_star_base.deg -and $r.theta_star.deg -eq $pz.paused.theta_star.deg
    Add-Result 'V-05' 'j1b' 'step(5) accepted; ignition off; omega = 0; pause; step(10) refused "crank stopped", 0 ticks, H and tick unchanged; hook 3: Delta = 5 (kept across resume and pause), theta*_base = theta_c at the pause, n = 0, theta* = theta_c, all equal to the pause values' "step(5) status $($s5.status) Delta $($s5.delta_deg); ignition off at tick $k0, omega = 0 from tick $kz (advance $nAdv); omega at pause $wEnd; step(10): status $($r.status), ticks $($r.ticks_run), H unchanged $($rf.hash -eq $pz.hash), tick unchanged (k_end $($r.k_end) = pause tick $($pz.tick)), Delta $($r.delta_deg), n $($r.n), base = theta* = theta_c $atC" 'exact' (PF $ok) 'out/rerun/V05_j1b, out/rerun/V05_j1b_probe'
}
Add-Result 'V-05' 'thermo (I1b, information)' 'thermodynamic state need not repeat; recorded at theta*0 and theta*_end' ($thermo -join '; ') '-' 'INFO' 'out/rerun/V05_*'
Add-Result 'V-05' 'vehicle.speed (I1b)' 'vehicle.speed == 0.0 throughout' "snapshots at theta*0 and theta*_end of the 12 runs: $vsN, nonzero $vsBad" 'exact' (PF ($vsBad -eq 0 -and $vsN -eq 24)) 'out/rerun/V05_phi*' 'Checked at the 24 snapshots (the step ops run many ticks per op); per-tick evidence for the same signal: V-01 a, V-02/V-03 vehicle.speed lines.'
Save-Results 'results_rerun_v05.json'
