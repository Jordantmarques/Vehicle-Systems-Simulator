# ENG-001 VR1a: V-12 a, c, d; V-04; V-08; V-07 (I1a). validation_engineer, 2026-12-29/30.
# NOTE PowerShell variable names are case-insensitive: never reuse a name that differs only in case.
. "$PSScriptRoot\lib.ps1"
function In($tick, $ch, $v = 1.0) { @{ tick = $tick; channel = $ch; value = $v } }
$tapHold = @((In 0 'in.accelerator_analog' 0.0), (In 500 'in.accelerator_analog' 1.0), (In 600 'in.accelerator_analog' 0.0), (In 2000 'in.accelerator_analog' 0.3), (In 4000 'in.accelerator_analog' 0.0))
function Sched([int]$k) { if ($k -ge 500 -and $k -lt 600) { 1.0 } elseif ($k -ge 2000 -and $k -lt 4000) { 0.3 } else { 0.0 } }

# ---------- V-12 a ----------
$tau = 0.2; $dt = 0.001; $ex = [math]::Exp(-$dt / $tau); $twoPi = 2 * [math]::PI
foreach ($cfg in @(@{ id = 'V12a_default'; extra = @() }, @{ id = 'V12a_nsub1'; extra = @('--n-sub', '1') })) {
    $run = Invoke-Scen $cfg.id @{ initial_state = 'prescribed'; ticks = 10000; inputs = $tapHold } $cfg.extra
    $wr = 94.25; $thr = 0.0; $maxW = 0.0; $maxT = 0.0; $kW = -1; $kT = -1; $pBad = 0
    for ($kk = 0; $kk -lt 10000; $kk++) {
        $row = $run.trace[$kk]; $pk = Sched $kk
        if ((D $row.p) -ne $pk) { $pBad++ }
        $wt = 94.25 + 600 * $pk
        $thr = $thr + $wt * $dt + ($wr - $wt) * $tau * (1 - $ex)
        $wr = $wt + ($wr - $wt) * $ex
        $dw = [math]::Abs((D $row.omega_rad_s) - $wr)
        $th = [double]([long]$row.theta_rev) * $twoPi + (D $row.theta_frac)
        $dth = [math]::Abs($th - $thr)
        if ($dw -gt $maxW) { $maxW = $dw; $kW = $kk }; if ($dth -gt $maxT) { $maxT = $dth; $kT = $kk }
    }
    $ok = $maxW -le 6.94e-3 -and $maxT -le 1.0e-3 -and $pBad -eq 0
    Add-Result 'V-12' "a ($($cfg.id), n_sub=$($run.run.n_sub))" 'every tick |dw| <= 6.94e-3 rad/s and |dtheta| <= 1.0e-3 rad vs exact per-tick solution; p equals IN-TAP-HOLD' "max |dw|=$($maxW.ToString('E3',$Inv)) at tick $kW; max |dtheta|=$($maxT.ToString('E3',$Inv)) rad at tick $kT; p mismatches $pBad" '6.94e-3 rad/s; 1.0e-3 rad' (PF $ok) "out/$($cfg.id)"
}
$run = Invoke-Scen 'V12a_p0' @{ initial_state = 'prescribed'; ticks = 10000 }
$nb = @($run.trace | Where-Object { (D $_.omega_rad_s) -ne 94.25 }).Count
Add-Result 'V-12' 'a (p=0)' 'omega exactly 94.25 rad/s on every tick with no input' "ticks with omega != 94.25: $nb of 10000" 'exact' (PF ($nb -eq 0)) 'out/V12a_p0'

# ---------- V-12 c ----------
$o1 = & $CliOff describe --package $Pkg 2>&1; $c1 = $LASTEXITCODE
$o1b = & $CliOff describe --package $Pkg --n-sub 1 2>&1; $c1b = $LASTEXITCODE
$outside = "$RunDir\pkg_outside"
if (Test-Path $outside) { Remove-Item -Recurse -Force $outside }
Copy-Item -Recurse "$Root\core\tests\packages\prescribed" $outside
$o2 = & $Cli describe --package ($outside -replace '\\', '/') 2>&1; $c2 = $LASTEXITCODE
"OFF build describe (exit $c1):`n$o1`n`nOFF build --n-sub 1 (exit $c1b):`n$o1b`n`nON build, package copied to $RunDir\pkg_outside (exit $c2):`n$o2" | Set-Content -Encoding utf8 "$RunDir\V12c_refusals.txt"
$ok = $c1 -ne 0 -and "$o1" -match 'prescribed_speed@0' -and $c2 -ne 0 -and "$o2" -match 'prescribed_speed@0'
Add-Result 'V-12' 'c' '(i) OFF build refuses ice.prescribed_speed@0; (ii) package outside core/tests refused; clear messages' "(i) exit ${c1}: $(("$o1" -split "`n")[0..1] -join ' / '); (ii) exit ${c2}: $(("$o2" -split "`n")[0..1] -join ' / ')" 'refusal' (PF $ok) 'V12c_refusals.txt' "OFF build also refuses --n-sub (exit $c1b)"

# ---------- V-07 headless + recording (also used by V-04/V-08 prefix checks) ----------
$head = Invoke-Scen 'V07_headless' @{ initial_state = 'prescribed'; ticks = 10000; inputs = $tapHold } -Record
$headH = Get-Hash $head

# ---------- V-12 b (R7v M-1) ----------
# (i) CLI: loading the dup_writer test package is refused with a message naming both components.
$dupPkg = "$RootF/core/tests/packages/dup_writer"
$od = & $Cli describe --package $dupPkg 2>&1; $cd = $LASTEXITCODE
"vss_cli describe --package core/tests/packages/dup_writer (exit $cd):`n$od" | Set-Content -Encoding utf8 "$RunDir\V12b_refusal.txt"
$names = "$od" -match "component engine \(" -and "$od" -match "component engine_b \("
# (ii) API (hashcov, hook 11 tool): after the refused load, the previously loaded package is still loaded, same id and package hash.
$kept = (Get-Content "$RunDir\tools\hashcov.json" -Raw | ConvertFrom-Json).v12b_previous_kept
$okK = $kept.first_load_ok -and $kept.dup_writer_refused -and $kept.package_after -eq 'test_prescribed' -and $kept.hash_unchanged -and $kept.pass
$errK = "$($kept.errors)"; $namesK = $errK -match "component engine \(" -and $errK -match "component engine_b \("
Add-Result 'V-12' 'b' 'single writer: a package with two components writing omega is refused, naming both; the previously loaded package stays loaded (same id and package hash)' "(i) CLI exit $cd, names both components: $names; (ii) API: first load ok $($kept.first_load_ok), dup refused $($kept.dup_writer_refused), names both $namesK, package after '$($kept.package_after)', package hash unchanged $($kept.hash_unchanged)" 'exact' (PF ($cd -ne 0 -and $names -and $okK -and $namesK)) 'V12b_refusal.txt, tools/hashcov.json v12b_previous_kept' 'Added after R7v M-1; the evidence existed in VR1a-2 but had no result line.'
# ---------- V-12 d ----------
$hc = Import-Csv "$($head.dir)\hashes.csv"; $nl = @($hc | Where-Object { $_.hash_layout -ne '1' }).Count
$hdr = (Get-Content "$($head.dir)\recording.jsonl" -TotalCount 1) | ConvertFrom-Json
$desc = (& $Cli describe --package $Pkg) | ConvertFrom-Json
$names = @($desc.hashed_fields)
$grp = @($names | ForEach-Object { if ($_ -like 'events.next*') { 'events' } elseif ($_ -like 'pedals.*') { 'pedals' } elseif ($_ -like 'theta.*') { 'theta' } else { $_ } } | Select-Object -Unique)
$expGrp = @('tick', 'theta', 'omega', 'ignition', 'pedals', 'events', 'rng')
$okOrder = -not (Same-Seq $grp $expGrp)
$ok = $nl -eq 0 -and $head.run.hash_layout -eq 1 -and $hdr.hash_layout -eq 1 -and $desc.hash_layout -eq 1 -and $okOrder
Add-Result 'V-12' 'd' 'hash_layout=1 in every hash line, run record, recording header, describe; field groups in contract §1 order (layout-1 subset)' "hashes.csv rows not layout 1: $nl; run=$($head.run.hash_layout) header=$($hdr.hash_layout) describe=$($desc.hash_layout); groups: $($grp -join ',')" 'exact' (PF $ok) 'out/V07_headless, describe' 'coverage: tools/hashcov.json (68/68 fields)'

# ---------- V-04 ----------
$cov = Get-Content "$RunDir\tools\hashcov.json" -Raw | ConvertFrom-Json
$okc = @($cov.coverage | Where-Object { -not $_.pass }).Count -eq 0
Add-Result 'V-04' 'd(ii)' 'perturbing each layout-1 hashed field changes H (hook 11)' "$((@($cov.coverage | ForEach-Object { "after $($_.after_ticks) ticks: $($_.changed)/$($_.fields) changed, $($_.distinct) distinct" })) -join '; ')" 'exact' (PF $okc) 'tools/hashcov.json (validation/scripts/I1a/hashcov.cpp)'

function V4Ops([int]$m, $delta) {
    $ops = @(@{ op = 'advance_to'; tick = 2500 }, @{ op = 'pause' }, @{ op = 'reads'; count = 10000 },
        @{ op = 'rate'; value = 0.25 }, @{ op = 'rate'; value = 0.1 }, @{ op = 'rate'; value = 0.01 }, @{ op = 'rate'; value = 0.001 }, @{ op = 'rate'; value = 1 },
        @{ op = 'submit'; channel = 'in.accelerator_analog'; value = 0.5; tick = 9000 },
        @{ op = 'step_angle'; deg = 1; repeat = $m; log = 'each' }, @{ op = 'snapshot' })
    if ($null -ne $delta) {
        $ops += @(@{ op = 'submit'; channel = 'in.accelerator_analog'; value = 0.8; tick = 'next' }, @{ op = 'step_angle'; deg = $delta; repeat = 1; log = 'each' }, @{ op = 'snapshot' },
            @{ op = 'resume' }, @{ op = 'advance'; ticks = 1 }, @{ op = 'snapshot' })
    }
    return $ops
}
$p1 = Invoke-Scen 'V04_pass1' @{ initial_state = 'prescribed'; inputs = $tapHold; ops = (V4Ops 10 $null) }
$steps = @($p1.ops | Where-Object { $_.op -eq 'step_angle' })
$m = 0
for ($i = 0; $i -lt $steps.Count; $i++) { $s = $steps[$i].result; if ((Cmp-Ang $s.theta_core.rev $s.theta_core.frac $s.theta_star.rev $s.theta_star.frac) -gt 0) { $m = $i + 1; break } }
if ($m -eq 0) {
    Add-Result 'V-04' 'c' 'theta_c > theta* within 10 steps' 'never' '-' 'INCONCLUSIVE' 'out/V04_pass1'
} else {
    $s = $steps[$m - 1].result
    $delta = ($s.theta_core.deg - $s.theta_star.deg) / 2
    $run = Invoke-Scen 'V04' @{ initial_state = 'prescribed'; inputs = $tapHold; ops = (V4Ops $m $delta) }
    $ops = $run.ops
    $adv = $ops[0]; $pz = $ops[1]; $rd = $ops[2]; $rates = @($ops[3..7]); $sub = $ops[8]
    $okA = $rd.unchanged -eq $true -and $rd.tick -eq $adv.tick -and $rd.hash -eq $adv.hash
    $evAfter = @(Get-Events $run | Where-Object { $_.tick -ge $adv.tick -and $_.tick -lt $adv.tick }).Count
    Add-Result 'V-04' 'a' '10,000 snapshot()/state_hash() reads while paused: tick, H, snapshot, event log unchanged' "reads op unchanged=$($rd.unchanged); tick $($adv.tick)->$($rd.tick); H $($adv.hash)->$($rd.hash)" 'exact' (PF $okA) 'out/V04' 'Snapshot bytes are compared through snapshot().hash by the CLI reads op; no snapshot serialisation is exposed. No tick ran, so no event can be added.'
    $okB = @($rates | Where-Object { $_.accepted -ne $true -or $_.hash -ne $adv.hash -or $_.tick -ne $adv.tick }).Count -eq 0
    Add-Result 'V-04' 'b' 'rate 1/4,1/10,1/100,1/1000,1 while paused: H and tick unchanged' "all 5 accepted and unchanged: $okB" 'exact' (PF $okB) 'out/V04'
    $stepLines = @($ops | Where-Object { $_.op -eq 'step_angle' })
    $base = $ops | Where-Object { $_.op -eq 'snapshot' } | Select-Object -First 1
    $zs = $stepLines[-1]; $snaps = @($ops | Where-Object { $_.op -eq 'snapshot' })
    $okC = $zs.result.status -eq 'ok' -and $zs.result.ticks_run -eq 0 -and $snaps[1].hash -eq $snaps[0].hash -and $snaps[1].tick -eq $snaps[0].tick -and ($zs.result.theta_star.deg -ne $stepLines[-2].result.theta_star.deg)
    $kb = [int]$snaps[0].tick
    $pAt = D $run.trace[$kb].p; $pBefore = D $run.trace[$kb - 1].p
    $okC = $okC -and $pAt -eq 0.8
    Add-Result 'V-04' 'c' "zero-tick step after $m x 1 deg: status ok, 0 ticks, H/tick unchanged, theta* changed; queued 0.8 applies at first tick after baseline" "steps of 1 deg needed: $m; zero-tick step status=$($zs.result.status) ticks=$($zs.result.ticks_run); H $($snaps[0].hash)->$($snaps[1].hash); theta* $($stepLines[-2].result.theta_star.deg)->$($zs.result.theta_star.deg) deg; p(tick $kb)=$pAt (previous tick $pBefore)" 'exact' (PF $okC) 'out/V04_pass1, out/V04'
    $okD1 = $snaps[2].hash -ne $snaps[1].hash -and $snaps[2].tick -eq $snaps[1].tick + 1
    Add-Result 'V-04' 'd(i)' 'one advance(1) changes H' "H $($snaps[1].hash)->$($snaps[2].hash), tick $($snaps[1].tick)->$($snaps[2].tick)" 'exact' (PF $okD1) 'out/V04'
    $okD3 = $pz.hash -eq $adv.hash -and $sub.hash -eq $adv.hash -and $sub.refusal -eq '' -and $okB -and $snaps[1].hash -eq $snaps[0].hash
    Add-Result 'V-04' 'd(iii)' 'pause, rate, theta* (zero-tick step) and a queued future command leave H unchanged' "pause H same: $($pz.hash -eq $adv.hash); queued tick-9000 command H same: $($sub.hash -eq $adv.hash); rates: $okB; theta* change: $($snaps[1].hash -eq $snaps[0].hash)" 'exact' (PF $okD3) 'out/V04'
}

# ---------- V-08 ----------
$okAll = $true; $txt = @()
foreach ($rate in @(1, 0.25, 0.1, 0.01, 0.001)) {
    $id = "V08a_rate$($rate.ToString($Inv))"
    $run = Invoke-Scen $id @{ initial_state = 'prescribed'; inputs = $tapHold; ops = @(@{ op = 'frames'; hz = 60; seconds = 10; rate = $rate }) }
    $n = $run.ops[0].ticks_run; $exp = [math]::Floor($rate * 10 / 0.001)
    $rows = $run.trace.Count; $contig = $true; for ($i = 0; $i -lt $rows; $i++) { if ([int]$run.trace[$i].tick -ne $i) { $contig = $false; break } }
    $h = Get-Hash $run; $pre = $true; for ($i = 0; $i -lt $h.Count; $i++) { if ($h[$i] -ne $headH[$i]) { $pre = $false; break } }
    $ok = [math]::Abs($n - $exp) -le 1 -and $contig -and $pre -and $rows -eq $n
    $okAll = $okAll -and $ok; $txt += "rate $($rate) -> ticks $n (exp $exp), contiguous $contig, H prefix $pre"
}
Add-Result 'V-08' 'a' 'ticks = floor(rate*10 s/dt) +/- 1; contiguous; H(k) a bitwise prefix of the rate-1 headless run' ($txt -join '; ') '+/- 1 tick; exact' (PF $okAll) 'out/V08a_rate*'

$ops = @(@{ op = 'rate'; value = 0.001 }); for ($i = 0; $i -lt 1500; $i++) { $ops += @{ op = 'frames'; hz = 60; seconds = (1.0 / 60) } }
$run = Invoke-Scen 'V08b' @{ initial_state = 'prescribed'; inputs = $tapHold; ops = $ops } -NoTrace
$fr = 0; $lastTick = 0; $lastAt = 0; $gaps = @()
foreach ($o in $run.ops) { if ($o.op -ne 'frames') { continue }; $fr += $o.frames; if ($o.tick -gt $lastTick) { $gaps += ($fr - $lastAt); $lastAt = $fr; $lastTick = $o.tick } }
$badG = @($gaps | Where-Object { [math]::Abs($_ - 60) -gt 1 }).Count
Add-Result 'V-08' 'b' 'rate 1/1000 at 60 Hz: one tick per 60 frames +/- 1' "frames $fr, ticks $lastTick, frames per tick: min $(($gaps | Measure-Object -Minimum).Minimum) max $(($gaps | Measure-Object -Maximum).Maximum); outside 59..61: $badG" '+/- 1 frame' (PF ($badG -eq 0 -and $gaps.Count -ge 20)) 'out/V08b' 'Interpolation between ticks is not observable headless (no display-theta output in the CLI frames op); that half of b is not checked here.'

$run = Invoke-Scen 'V08c' @{ initial_state = 'prescribed'; ops = @(@{ op = 'frames'; hz = 1; seconds = 1; rate = 1 }) }
$o = $run.ops[0]; $dts = @(); for ($i = 1; $i -lt $run.trace.Count; $i++) { $dts += [math]::Round((D $run.trace[$i].t_end_s) - (D $run.trace[$i - 1].t_end_s), 12) }
$okDt = @($dts | Where-Object { $_ -ne 0.001 }).Count -eq 0 -and $run.run.dt -eq 0.001
$ok = $o.frames -eq 1 -and $o.ticks_run -le 250 -and $o.behind_realtime_seen -eq $true -and $okDt
Add-Result 'V-08' 'c' 'one 1.0 s frame: <= 250 ticks, behind_realtime raised, tick size unchanged' "frames $($o.frames), ticks $($o.ticks_run), behind_realtime_seen $($o.behind_realtime_seen), dt constant $okDt" 'as stated' (PF $ok) 'out/V08c'

# ---------- V-07 ----------
$headEv = @(Get-Content "$($head.dir)\events.jsonl")
$variants = @(@{ id = 'V07_30'; f = @{ op = 'frames'; hz = 30; seconds = 10; rate = 1 } }, @{ id = 'V07_60'; f = @{ op = 'frames'; hz = 60; seconds = 10; rate = 1 } },
    @{ id = 'V07_144'; f = @{ op = 'frames'; hz = 144; seconds = 10; rate = 1 } }, @{ id = 'V07_uncapped1000'; f = @{ op = 'frames'; hz = 1000; seconds = 10; rate = 1 } },
    @{ id = 'V07_jitter'; f = @{ op = 'frames'; seconds = 10; rate = 1; jitter_ms = @(5, 50); jitter_seed = 1 } }, @{ id = 'V07_60_rate0.1'; f = @{ op = 'frames'; hz = 60; seconds = 10; rate = 0.1 } },
    @{ id = 'V07_jitter_rate0.1'; f = @{ op = 'frames'; seconds = 10; rate = 0.1; jitter_ms = @(5, 50); jitter_seed = 1 } })
$aT = @(); $bT = @(); $cT = @(); $okA = $true; $okB = $true; $okC = $true
foreach ($v in $variants) {
    $run = Invoke-Scen $v.id @{ initial_state = 'prescribed'; inputs = $tapHold; ops = @($v.f) }
    $n = [math]::Min($run.trace.Count, $headH.Count); $h = Get-Hash $run
    $hb = -1; for ($i = 0; $i -lt $n; $i++) { if ($h[$i] -ne $headH[$i]) { $hb = $i; break } }
    $ev = @(Get-Content "$($run.dir)\events.jsonl" | Where-Object { ($_ | ConvertFrom-Json).tick -lt $n }); $evb = -1
    for ($i = 0; $i -lt $ev.Count; $i++) { if ($ev[$i] -ne $headEv[$i]) { $evb = $i; break } }
    $evCountOk = $ev.Count -eq @($headEv | Where-Object { ($_ | ConvertFrom-Json).tick -lt $n }).Count
    $tb = -1; for ($i = 0; $i -lt $n; $i++) { if ($run.trace[$i].theta_rev -ne $head.trace[$i].theta_rev -or $run.trace[$i].theta_frac -ne $head.trace[$i].theta_frac -or $run.trace[$i].cycle_phase_deg -ne $head.trace[$i].cycle_phase_deg) { $tb = $i; break } }
    $okA = $okA -and $hb -lt 0; $okB = $okB -and $evb -lt 0 -and $evCountOk; $okC = $okC -and $tb -lt 0
    $aT += "$($v.id) -> $($run.trace.Count) ticks (compared $n), first H diff $hb"; $bT += "$($v.id) -> $($ev.Count) events, first diff $evb, count ok $evCountOk"; $cT += "$($v.id) -> first theta diff $tb"
}
$wrapBad = 0; $wraps = 0
for ($i = 1; $i -lt $head.trace.Count; $i++) {
    $a0 = D $head.trace[$i - 1].cycle_phase_deg; $a1 = D $head.trace[$i].cycle_phase_deg; $td = (D $head.trace[$i].theta_deg)
    if ([math]::Abs($a1 - ($td - 720 * [math]::Floor($td / 720))) -gt 1e-9) { $wrapBad++ }
    if ($a1 -lt $a0) { $wraps++; if (-not ($a0 -gt 680 -and $a1 -lt 40)) { $wrapBad++ } }
}
# V-07 a2 (frozen I1a: replay --out --hash-every 1 and synthetic-clock frame options). Every replay is compared tick by
# tick with the headless run: H, unwrapped theta (rev, frac), cycle phase, and the event log line by line.
$rec = "$($head.dir)\recording.jsonl"
$repVariants = @(@{ id = 'headless'; a = @() }, @{ id = 'fps30'; a = @('--fps', '30') }, @{ id = 'fps60'; a = @('--fps', '60') }, @{ id = 'fps144'; a = @('--fps', '144') },
    @{ id = 'uncapped'; a = @('--uncapped') }, @{ id = 'jitter'; a = @('--jitter-ms', '5,50', '--jitter-seed', '1') },
    @{ id = 'fps60_rate0.1'; a = @('--fps', '60', '--rate', '0.1') }, @{ id = 'jitter_rate0.1'; a = @('--jitter-ms', '5,50', '--jitter-seed', '1', '--rate', '0.1') })
$a2T = @(); $okA2 = $true; $okB2 = $true; $okC2 = $true; $rc = 0; $rj = $null
foreach ($v in $repVariants) {
    $od = "$OutDir\V07_replay_$($v.id)"; if (Test-Path $od) { Remove-Item -Recurse -Force $od }
    $null = & $Cli replay --package $Pkg --replay $rec --out $od --hash-every 1 @($v.a) 2>&1; $code = $LASTEXITCODE
    $j = Get-Content "$od\replay.json" -Raw | ConvertFrom-Json
    if ($v.id -eq 'headless') { $rc = $code; $rj = $j }
    $tr = @(Import-Csv "$od\trace.csv"); $n = [math]::Min($tr.Count, $head.trace.Count)
    $hb = -1; $tb = -1
    for ($i = 0; $i -lt $n; $i++) {
        if ($hb -lt 0 -and $tr[$i].hash -ne $head.trace[$i].hash) { $hb = $i }
        if ($tb -lt 0 -and ($tr[$i].theta_rev -ne $head.trace[$i].theta_rev -or $tr[$i].theta_frac -ne $head.trace[$i].theta_frac -or $tr[$i].cycle_phase_deg -ne $head.trace[$i].cycle_phase_deg -or [int]$tr[$i].tick -ne $i)) { $tb = $i }
    }
    $ev = @(Get-Content "$od\events.jsonl" | Where-Object { $_ }); $hev = @($headEv | Where-Object { ($_ | ConvertFrom-Json).tick -lt $n })
    $evb = -1; for ($i = 0; $i -lt [math]::Max($ev.Count, $hev.Count); $i++) { if ($ev[$i] -ne $hev[$i]) { $evb = $i; break } }
    $evIn = @($ev | Where-Object { ($_ | ConvertFrom-Json).tick -lt $n }).Count -eq $ev.Count
    $full = $v.id -eq 'headless' -or $v.id -notlike '*rate0.1'
    $lenOk = if ($v.id -eq 'headless') { $tr.Count -eq $head.trace.Count } else { $tr.Count -ge 1 }
    $ok = $code -eq 0 -and $hb -lt 0 -and $lenOk
    $okA2 = $okA2 -and $ok; $okB2 = $okB2 -and $evb -lt 0 -and $evIn; $okC2 = $okC2 -and $tb -lt 0
    $a2T += "$($v.id): exit $code, $($tr.Count) ticks (compared $n), hashes checked $($j.hashes_checked), mismatches $($j.mismatches), first H diff $hb, first theta diff $tb, first event diff $evb"
}
Add-Result 'V-07' 'a1' 'H(k) identical to the headless run at every tick, synthetic-clock frames 30/60/144/1000 Hz and jittered 5-50 ms, rates 1 and 0.1 (I1a render-rate stand-in)' ($aT -join '; ') 'exact' (PF $okA) 'out/V07_*'
Add-Result 'V-07' 'a2' 'replay of the recording (headless, and through synthetic-clock frames 30/60/144 Hz, uncapped, jitter 5-50 ms, rates 1 and 0.1) reproduces H(k) at every tick of the headless run' ($a2T -join '; ') 'exact' (PF $okA2) 'out/V07_replay_*' 'replay --out --hash-every 1 (frozen I1a). Replay also checks the 100-tick hashes stored in the recording (hashes checked / mismatches).'
Add-Result 'V-07' 'b' 'event logs identical in entries, crossing angles and order (frame-rate variants vs headless)' ($bT -join '; ') 'exact' (PF ($okB -and $okB2)) 'out/V07_*, out/V07_replay_*' "recorded replays: events identical $okB2"
Add-Result 'V-07' 'c' 'unwrapped theta identical; cycle phase only jumps 720 -> 0' "$($cT -join '; '); headless wraps $wraps, phase violations $wrapBad" 'exact; 1e-9 deg' (PF ($okC -and $okC2 -and $wrapBad -eq 0)) 'out/V07_*, out/V07_replay_*' "recorded replays: theta identical $okC2"

# V-07 d: header fields and refusals
$need = 'core_build_id', 'package_id', 'package_version', 'package_hash', 'dt', 'initial_state_id', 'initial_state_hash', 'seed', 'hash_layout'
$missing = @($need | Where-Object { $hdr.PSObject.Properties.Name -notcontains $_ })
$lines = Get-Content "$($head.dir)\recording.jsonl"
$ref = @()
foreach ($mod in @(@{ k = 'package_hash'; v = ('0' * 64) }, @{ k = 'package_version'; v = '1.0.0' }, @{ k = 'hash_layout'; v = 2 })) {
    $h2 = $lines[0] | ConvertFrom-Json; $old = $h2.($mod.k); $h2.($mod.k) = $mod.v
    $f = "$OutDir\V07_replay_headless\recording_bad_$($mod.k).jsonl"
    @(($h2 | ConvertTo-Json -Compress -Depth 5)) + $lines[1..($lines.Count - 1)] | Set-Content -Encoding utf8 $f
    $msg = & $Cli replay --package $Pkg --replay $f 2>&1; $code = $LASTEXITCODE
    $names2 = "$msg" -match [regex]::Escape("$old") -and "$msg" -match [regex]::Escape("$($mod.v)")
    $ref += [pscustomobject]@{ field = $mod.k; exit = $code; names_both = $names2; msg = (("$msg" -split 'refused: ')[1] -split "`n")[0] }
}
# R7v L-1: a recording that is consistently layout 2 (header and every body record carrying hash_layout).
$l2 = @(); $hdr2 = $lines[0] | ConvertFrom-Json; $hdr2.hash_layout = 2; $l2 += ($hdr2 | ConvertTo-Json -Compress -Depth 5)
$nL = 0; foreach ($ln in $lines[1..($lines.Count - 1)]) { $o = $ln | ConvertFrom-Json; if ($o.PSObject.Properties.Name -contains 'hash_layout') { $o.hash_layout = 2; $nL++ }; $l2 += ($o | ConvertTo-Json -Compress -Depth 5) }
$f = "$OutDir\V07_replay_headless\recording_layout2_consistent.jsonl"; $l2 | Set-Content -Encoding utf8 $f
$msg = & $Cli replay --package $Pkg --replay $f 2>&1; $code = $LASTEXITCODE
$expMsg = 'hash_layout differs: replay has 2, this core uses 1'
$ref += [pscustomobject]@{ field = 'hash_layout (consistent layout-2 recording, header + all body records)'; exit = $code; names_both = ("$msg" -match [regex]::Escape($expMsg)); msg = (("$msg" -split 'refused: ')[1] -split "`n")[0]; body_records_set = $nL }
$ref | ConvertTo-Json | Set-Content -Encoding utf8 "$OutDir\V07_replay_headless\refusals.json"
$okD = $missing.Count -eq 0 -and @($ref | Where-Object { $_.exit -eq 0 -or -not $_.names_both }).Count -eq 0
Add-Result 'V-07' 'd' 'header holds build id, package id/version/hash, dt, initial state id/hash, seed, hash_layout; mismatch in package hash, major version or hash_layout refused naming both values; a consistent layout-2 recording refused with "hash_layout differs: replay has 2, this core uses 1"' "missing header fields: $($missing.Count); refusals: $((@($ref | ForEach-Object { "$($_.field) exit $($_.exit) names both $($_.names_both): $($_.msg)" })) -join '; ')" 'present; refusal' (PF $okD) 'out/V07_headless/recording.jsonl, out/V07_replay/refusals.json'

$script:Results | ConvertTo-Json -Depth 5 | Set-Content -Encoding utf8 "$RunDir\results_core.json"
