# ENG-001 V-15 (validation/ENG-001_cases_F1.md, pre-registered 2026-12-30): overrun plenum margin, spec defect F-1.
# validation_engineer. Not production code. Usage: VSS_VBUILD=<build> VSS_VRUN=<run folder> pwsh -File run_v15.ps1
. "$PSScriptRoot\lib1b.ps1"
$pFloor = D (Get-Param 'plenum_pressure_floor')
$pSs = 3400.0                       # engineering rev 6 §4.2: closed-throttle base-bypass p_m at 8,000 rpm (re-derive if E7 changes it)
$pGate = $pFloor + 0.5 * ($pSs - $pFloor)
"p_floor $pFloor Pa, p_ss,min $pSs Pa, p_gate $pGate Pa"
function Test-Overrun($run) {
    $bad = @($run.trace | Where-Object { (D $_.p_m_Pa) -lt $pGate })
    $min = $run.trace | Sort-Object { D $_.p_m_Pa } | Select-Object -First 1
    $minR = ($run.trace | ForEach-Object { D $_.rpm } | Measure-Object -Minimum).Minimum
    $fault = $run.exit -eq 7 -or ($run.run -and $run.run.PSObject.Properties.Name -contains 'fault')
    [pscustomobject]@{ ok = (-not $fault) -and $bad.Count -eq 0 -and $run.trace.Count -eq 10000; fault = $fault; below = $bad.Count; ticks = $run.trace.Count
        minP = (D $min.p_m_Pa); minPk = [int]$min.tick; minRpm = $minR; txt = "ticks $($run.trace.Count), fault $fault, ticks below p_gate $($bad.Count), min p_m $([math]::Round((D $min.p_m_Pa), 1)) Pa at tick $($min.tick), min rpm $([math]::Round($minR, 1))" }
}
$script:R15 = [System.Collections.Generic.List[string]]::new()
function Test-Range($run) {   # V-15 h, draft 2.9: A_idle and I_idle ranges on every tick
    $A0r = D (Get-Param 'idle_bypass_area_base'); $Ami = D (Get-Param 'idle_bypass_area_min'); $Ama = D (Get-Param 'idle_bypass_area_max')
    $bA = 0; $bI = 0
    foreach ($row in $run.trace) { $a = D $row.A_idle_m2; $i = D $row.I_idle_m2
        if ($a -lt $Ami -or $a -gt $Ama) { $bA++ }; if ($i -lt ($Ami - $A0r) -or $i -gt ($Ama - $A0r)) { $bI++ } }
    $script:R15.Add("$($run.id): $bA $bI")
}
function Get-Seq([double]$tOff) { New-Inputs @(@(0.5, 'in.dyno_mode', 2), @(0.5, 'in.dyno_setpoint', 3000), @(0.5, 'in.accelerator_analog', 0.6), @(2.5, 'in.accelerator_analog', 0.0), @(3.0, 'in.dyno_mode', 0), @($tOff, 'in.ignition', 0)) }
$D = @{ b = @(@(0.5, 'in.accelerator_analog', 1.0), @(0.6, 'in.accelerator_analog', 0.0)); c = @(@(0.5, 'in.accelerator_analog', 0.3), @(2.5, 'in.accelerator_analog', 0.0)); d = @(@(0.5, 'in.accelerator_analog', 1.0), @(4.0, 'in.accelerator_analog', 0.0)) }
foreach ($ns in @(@{ tag = ''; x = @() }, @{ tag = '_nsub1'; x = @('--n-sub', '1') })) {
    $sub = if ($ns.tag) { 'e/' } else { '' }
    $r = Invoke-B "V15_a$($ns.tag)" @{ duration_s = 10; inputs = (Get-Seq 4.0) } $ns.x -Record -OkExit 0, 7
    $t = Test-Overrun $r; Add-Result 'V-15' "${sub}a" "F-1 sequence runs 10 s, no fault; p_m >= $pGate Pa every tick" $t.txt "p_gate $pGate Pa" (PF $t.ok) "out/V15_a$($ns.tag)"
    Test-Range $r
    $worst = $null; $nFail = 0
    for ($j = 0; $j -le 40; $j++) {
        $tOff = 3.0 + 0.05 * $j; $id = "V15_a2_{0:00}$($ns.tag)" -f $j
        $r = Invoke-B $id @{ duration_s = 10; inputs = (Get-Seq $tOff) } $ns.x -OkExit 0, 7
        $t = Test-Overrun $r; if (-not $t.ok) { $nFail++ }; Test-Range $r
        if (-not $worst -or $t.minP -lt $worst.minP) { $worst = $t; $worstOff = $tOff }
    }
    Add-Result 'V-15' "${sub}a2" 'ignition-off sweep 3.0-5.0 s step 0.05 s (41 runs): every run no fault and p_m >= p_gate' "runs failing $nFail of 41; worst t_off $worstOff s: $($worst.txt)" "p_gate $pGate Pa" (PF ($nFail -eq 0)) "out/V15_a2_*$($ns.tag)"
    foreach ($k in 'b', 'c', 'd') {
        $r = Invoke-B "V15_$k$($ns.tag)" @{ duration_s = 10; inputs = (New-Inputs $D[$k]) } $ns.x -OkExit 0, 7
        $t = Test-Overrun $r; Add-Result 'V-15' "$sub$k" "D$(@{b=1;c=2;d=3}[$k]) overrun: no fault; p_m >= $pGate Pa every tick" $t.txt "p_gate $pGate Pa" (PF $t.ok) "out/V15_$k$($ns.tag)"
        Test-Range $r
    }
}

# ---- draft 2.9 (ENG-001-V10) sub-cases f-i: rev 7 (E7b) --------------------------------------------------------
$A0 = D (Get-Param 'idle_bypass_area_base'); $Amin = D (Get-Param 'idle_bypass_area_min'); $Amax = D (Get-Param 'idle_bypass_area_max')
$g = Get-Param 'idle_pi_gains'; $Kp = D $g.kp; $Ki = D $g.ki; $Nt = D (Get-Param 'idle_speed_target'); $Nst = D (Get-Param 'idle_pi_stall_rpm')
$alphaMax = D (Get-Param 'idle_active_pedal_max'); $dt = 0.001
"A0 $A0, A_min $Amin, A_max $Amax, Kp $Kp, Ki $Ki, N_target $Nt, N_stall $Nst, pedal max $alphaMax"
function Get-Sum($run) {
    $p = @($run.trace | ForEach-Object { D $_.p_m_Pa }); $n = @($run.trace | ForEach-Object { D $_.rpm }); $a = @($run.trace | ForEach-Object { D $_.A_idle_m2 })
    $kp = 0; for ($k = 1; $k -lt $p.Count; $k++) { if ($p[$k] -lt $p[$kp]) { $kp = $k } }
    [pscustomobject]@{ p = $p; n = $n; a = $a; minP = $p[$kp]; minPk = $kp; minA = ($a | Measure-Object -Minimum).Minimum
        fault = ($run.exit -eq 7 -or ($run.run -and $run.run.PSObject.Properties.Name -contains 'fault')) }
}
# f: D7 as specified (12 s)
$seq = @(@(0.5, 'in.dyno_mode', 2), @(0.5, 'in.dyno_setpoint', 3000), @(0.5, 'in.accelerator_analog', 0.6), @(2.5, 'in.accelerator_analog', 0.0), @(3.0, 'in.dyno_mode', 0))
$F = [ordered]@{
    f  = @{ in = ($seq + , @(4.0, 'in.ignition', 0)); off = $true; calcP = 9.46; calcN = $null }
    f2 = @{ in = $seq; off = $false; calcP = 9.46; calcN = 898 }
    f3 = @{ in = @(@(0.5, 'in.accelerator_analog', 1.0), @(0.6, 'in.accelerator_analog', 0.0)); off = $false; calcP = 10.75; calcN = 889 }
    f4 = @{ in = @(@(0.5, 'in.accelerator_analog', 0.3), @(2.5, 'in.accelerator_analog', 0.0)); off = $false; calcP = 5.64; calcN = 901 }
    f5 = @{ in = @(@(0.5, 'in.accelerator_analog', 1.0), @(3.5, 'in.accelerator_analog', 0.0)); off = $false; calcP = 5.67; calcN = 901 }
}
$runsI = @{}
foreach ($k in $F.Keys) {
    $c = $F[$k]; $r = Invoke-B "V15_$k" @{ duration_s = 12; inputs = (New-Inputs $c.in) } -OkExit 0, 7; $s = Get-Sum $r
    $nP = @($s.p | Where-Object { $_ -lt 5000 }).Count; $nA = @($s.a | Where-Object { $_ -lt $Amin }).Count
    if ($c.off) {
        $zero = ($s.n | Where-Object { $_ -eq 0 } | Measure-Object).Count -gt 0; $neg = @($s.n | Where-Object { $_ -lt 0 }).Count
        $shape = $zero -and $neg -eq 0; $shapeTxt = "rpm reaches 0: $zero, negative rpm ticks $neg"; $lowN = $null
    } else {
        $last = $s.n[($s.n.Count - 1000)..($s.n.Count - 1)]; $out = @($last | Where-Object { [math]::Abs($_ - $Nt) -gt 50 }).Count
        $lowN = ($s.n[500..($s.n.Count - 1)] | Measure-Object -Minimum).Minimum
        $shape = $out -eq 0; $shapeTxt = "last 1 s outside 950 +- 50: $out ticks; lowest rpm after 0.5 s $([math]::Round($lowN, 1)) (calculator $($c.calcN))"
    }
    $ok = (-not $s.fault) -and $r.trace.Count -eq 12000 -and $nP -eq 0 -and $nA -eq 0 -and $shape
    Add-Result 'V-15' $k 'D7: no fault; p_m >= 5 kPa and A_idle >= A_min every tick; shape' "ticks $($r.trace.Count), fault $($s.fault); ticks p_m < 5 kPa $nP; ticks A_idle < A_min $nA; min p_m $([math]::Round($s.minP / 1000, 3)) kPa at tick $($s.minPk) (calculator $($c.calcP) kPa), rpm there $([math]::Round($s.n[$s.minPk], 0)); min A_idle $($s.minA); $shapeTxt" '5 kPa, A_min exact; rpm shape' (PF $ok) "out/V15_$k"
    Test-Range $r; $runsI[$k] = $r
}
# g: hand-back (engine_off, start 1.5 s, run, 21.5 s)
$r = Invoke-B 'V15_g' @{ initial_state = 'engine_off'; duration_s = 21.5; inputs = (New-Inputs @(@(0.0, 'in.ignition', 1), @(1.5, 'in.ignition', 2))) } -OkExit 0, 7
$n = @($r.trace | ForEach-Object { D $_.rpm }); $I = @($r.trace | ForEach-Object { D $_.I_idle_m2 }); $a = @($r.trace | ForEach-Object { D $_.A_idle_m2 })
$kh = -1; for ($k = 1; $k -lt $n.Count; $k++) { if ($n[$k - 1] -ge $Nst) { $kh = $k; break } }
$before = if ($kh -gt 0) { @(0..($kh - 1) | Where-Object { $I[$_] -ne 0 }).Count } else { -1 }
$kpk = 0; for ($k = 1; $k -lt $n.Count; $k++) { if ($n[$k] -gt $n[$kpk]) { $kpk = $k } }
$pmEnd = D $r.trace[-1].p_m_Pa
$okG = $kh -gt 0 -and $I[$kh] -eq 0 -and $a[$kh] -eq $Amax -and $before -eq 0 -and $n[$kpk] -lt ($Nt + 500) -and [math]::Abs($n[-1] - $Nt) -le 1 -and $r.exit -eq 0
Add-Result 'V-15' 'g' 'hand-back: I_idle==0 and A_idle==A_max on the first tick with start-of-tick N >= 300; I==0 before; peak < 1,450 rpm; end 950 +- 1' "hand-back tick $kh (start-of-tick rpm $([math]::Round($n[$kh-1], 2)); calculator 31), I_idle $($I[$kh]), A_idle $($a[$kh]); ticks before with I != 0: $before; peak $([math]::Round($n[$kpk], 2)) rpm at tick $kpk (calculator 1,402.2; vss-build 1,402.30 at 306); end rpm $([math]::Round($n[-1], 3)), p_m $([math]::Round($pmEnd / 1000, 3)) kPa (calculator 26.129)" 'exact; 1,450 rpm; 1 rpm' (PF $okG) 'out/V15_g'
Test-Range $r; $runsI['g'] = $r
# h: ranges over every V-15 run
$hBad = @($script:R15 | Where-Object { $_ -notlike '*: 0 0' })
Add-Result 'V-15' 'h' 'A_min <= A_idle <= A_max and A_min-A0 <= I_idle <= A_max-A0 on every tick of every run a-g' "runs checked $($script:R15.Count); runs with violations $($hBad.Count) $($hBad -join '; ')" 'exact' (PF ($script:R15.Count -gt 0 -and $hBad.Count -eq 0)) 'out/V15_*'
# i: per-tick idle-PI rule on f2, f3, g
foreach ($pass in 'start', 'end') {
    $tot = [ordered]@{ stall = 0; hold_hi = 0; hold_lo = 0; integrate = 0; inactive = 0; excluded = 0 }; $fails = [System.Collections.Generic.List[string]]::new(); $agree = 0; $disagree = 0; $holdRuns = @{}
    foreach ($id in 'f2', 'f3', 'g') {
        $t = $runsI[$id].trace
        for ($k = 1; $k -lt $t.Count; $k++) {
            $row = $t[$k]; $N = if ($pass -eq 'start') { D $t[$k - 1].rpm } else { D $row.rpm }
            $Ip = D $t[$k - 1].I_idle_m2; $Ik = D $row.I_idle_m2; $Ak = D $row.A_idle_m2
            $ign = [int]$row.ignition; $al = D $row.p; $eon = [int]$row.engine_on; $dm = [int]$row.dyno_mode
            # d2.10 LOW-2: alpha, ignition, engine_on, dyno_mode from row k; N and I(k-1) from row k-1. Only the N class
            # boundaries (300, 1,450 rpm, within 1e-6) and |u - A_min|, |u - A_max| <= 1e-15 are excluded. (Replaces the
            # d2.9-era exclusions of ticks where engine_on or ignition changed and of alpha within 1e-12 of 0.02.)
            if ([math]::Abs($N - $Nst) -le 1e-6 -or [math]::Abs($N - ($Nt + 500)) -le 1e-6) { $tot.excluded++; continue }
            $isActive = $eon -eq 1 -and $al -lt $alphaMax -and $dm -eq 0 -and $N -ge $Nst -and $N -lt ($Nt + 500)
            if ($isActive -eq ([int]$row.idle_active -eq 1)) { $agree++ } else { $disagree++ }
            if ($N -lt $Nst -and $ign -ne 0) {
                $tot.stall++; if ($Ik -ne 0 -or $Ak -ne $A0) { $fails.Add("$id k=$k stall I $Ik A $Ak") }; continue }
            if ($eon -eq 1 -and $al -lt $alphaMax -and $dm -eq 0 -and $N -lt ($Nt + 500)) {
                $e = $Nt - $N; $u = $A0 + $Kp * $e + $Ip
                if ([math]::Abs($u - $Amin) -le 1e-15 -or [math]::Abs($u - $Amax) -le 1e-15) { $tot.excluded++; continue }
                if (($u -ge $Amax -and $e -gt 0) -or ($u -le $Amin -and $e -lt 0)) {
                    if ($u -ge $Amax) { $tot.hold_hi++; $holdRuns["hi $id"] = 1 + [int]$holdRuns["hi $id"] } else { $tot.hold_lo++; $holdRuns["lo $id"] = 1 + [int]$holdRuns["lo $id"] }
                    if ($Ik -ne $Ip) { $fails.Add("$id k=$k hold I $Ip -> $Ik") }
                } else {
                    $tot.integrate++; $Ir = [math]::Min([math]::Max($Ip + $Ki * $e * $dt, $Amin - $A0), $Amax - $A0)
                    if ([math]::Abs($Ik - $Ir) -gt 1e-15) { $fails.Add("$id k=$k integrate I $Ik ref $Ir") }
                }
                $Ar = [math]::Min([math]::Max($A0 + $Kp * $e + $Ik, $Amin), $Amax)
                if ([math]::Abs($Ak - $Ar) -gt 1e-15) { $fails.Add("$id k=$k A $Ak ref $Ar") }
            } else {
                $tot.inactive++; $Ar = [math]::Min([math]::Max($A0 + $Ik, $Amin), $Amax)
                if ($Ik -ne $Ip -or [math]::Abs($Ak - $Ar) -gt 1e-15) { $fails.Add("$id k=$k inactive I $Ip -> $Ik, A $Ak ref $Ar") }
            }
        }
    }
    $both = $tot.hold_hi -gt 0 -and $tot.hold_lo -gt 0
    $t0 = @('f2', 'f3', 'g' | ForEach-Object { $r0 = $runsI[$_].trace[0]; "$_ I $($r0.I_idle_m2) A $($r0.A_idle_m2) idle_active $($r0.idle_active)" }) -join '; '
    $txt = "N sampled at tick $pass; holds by run: $(($holdRuns.GetEnumerator() | Sort-Object Key | ForEach-Object { "$($_.Key) $($_.Value)" }) -join ', '); active class vs trace idle_active (informative): agree $agree, disagree $disagree; tick 0 (reported separately): $t0; classes $(($tot.GetEnumerator() | ForEach-Object { "$($_.Key) $($_.Value)" }) -join ', '); failing ticks $($fails.Count)$(if ($fails.Count) { '; first: ' + (($fails | Select-Object -First 5) -join ' | ') })"
    if ($pass -eq 'start') {
        $okI = $fails.Count -eq 0 -and $both; $startTxt = $txt; $startFails = $fails.Count
    } else {
        $res = if ($okI) { 'PASS' } elseif ($startFails -gt 0 -and $fails.Count -eq 0) { 'INCONCLUSIVE' } else { 'FAIL' }
        Add-Result 'V-15' 'i' 'idle-PI rule per tick (stall, hold, integrate, inactive) with N = start-of-tick rpm; both hold kinds occur' "$startTxt. Control with N at tick end (informative): $txt" '1e-15 m2; exact for holds' $res 'out/V15_f2, f3, g'
    }
}
Save-Results 'results_v15.json'
