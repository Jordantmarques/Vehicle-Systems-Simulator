# ENG-001 V-05 k faulted bookkeeping (cases draft 2.10 / ENG-001-V11). validation_engineer. Not production code.
. "$PSScriptRoot\lib1b.ps1"
$kf = 3   # k_p = 0 (idle_warm is stored at tick 0); first tick run is 1
$seq = @(@{ op = 'pause' }, @{ op = 'step_angle'; deg = 10; repeat = 1; log = 'each' }, @{ op = 'step_angle'; deg = 10; repeat = 1; log = 'each' }, @{ op = 'step_angle'; deg = 10; repeat = 1; log = 'each' }, @{ op = 'advance'; ticks = 1 }, @{ op = 'advance_until_angle'; delta_deg = 10 })
function Test-K($run, [string]$path) {
    $st = @($run.ops | Where-Object { $_.op -ne 'pause' }); $f = $st | Where-Object { $_.result.status -eq 'faulted' } | Select-Object -First 1
    $fi = [array]::IndexOf($st, $f); $prev = if ($fi -gt 0) { $st[$fi - 1] } else { $null }
    $later = @($st | Select-Object -Skip ($fi + 1))
    $same = @($later | Where-Object { $_.result.status -ne 'faulted' -or $_.result.ticks_run -ne 0 -or $_.hash -ne $f.hash -or $_.result.theta_star.frac -ne $f.result.theta_star.frac -or $_.result.n -ne $f.result.n -or $_.result.delta_deg -ne $f.result.delta_deg }).Count
    $adv = @($later | Where-Object { $_.op -eq 'advance' }); $advOk = $adv.Count -ge 1 -and @($adv | Where-Object { $_.result.status -ne 'faulted' }).Count -eq 0
    $rec = @(Get-Content "$($run.dir)\recording.jsonl" | Where-Object { $_ -match '"fault"' })
    $tc = $f.result.theta_core
    $ok = $f -and $f.result.ticks_run -eq 0 -and $f.result.n -eq 0 -and $f.result.delta_deg -eq 10 -and $f.result.theta_star.frac -eq $tc.frac -and $f.result.theta_star_base.frac -eq $tc.frac -and $same -eq 0 -and $rec.Count -eq 1 -and $run.exit -eq 7 -and $advOk
    [pscustomobject]@{ ok = $ok; txt = "$path; faulting call index $fi, ticks $($f.result.ticks_run), n $($f.result.n), Delta $($f.result.delta_deg), theta*=base=theta_c $($f.result.theta_star.frac -eq $tc.frac -and $f.result.theta_star_base.frac -eq $tc.frac); later calls changed $same; advance status $(($adv | ForEach-Object { $_.result.status }) -join '/') (gated faulted, d2.10); fault records in replay body $($rec.Count); fault $($run.run.fault | ConvertTo-Json -Compress); exit $($run.exit); k_end before fault $($prev.result.k_end)" }
}
$p1 = Invoke-B 'V05k_path1' @{ ops = $seq } @('--inject-fault', "${kf}:overspeed") -Record -OkExit 0, 7
$t1 = Test-K $p1 'path 1 (inject tick 3, overspeed)'
# Diagnostic (informative): trace and recording label the first tick run after the load as tick 0, so hook 16's TICK
# is that label; label k_p + 2 = 2 is the first tick of the second step call. Run to locate the convention difference.
$pd = Invoke-B 'V05k_path1_diag_label2' @{ ops = $seq } @('--inject-fault', '2:overspeed') -Record -OkExit 0, 7
$td = Test-K $pd 'diagnostic (inject label 2, overspeed)'
$res1 = if ($t1.ok -and $p1.run.fault.tick -eq $kf) { 'PASS' } elseif ($td.ok) { 'INCONCLUSIVE' } else { 'FAIL' }
Add-Result 'V-05' 'k path 1' 'faulting call: 0 ticks, theta*=base=last accepted theta_c, n 0, Delta 10 kept; later calls faulted (advance too), nothing changes; one {tick,fault,reason} in the replay body' "$($t1.txt). Diagnostic, informative: $($td.txt); diagnostic passes every path-1 check: $($td.ok)" 'exact' $res1 'out/V05k_path1, out/V05k_path1_diag_label2' "Command: $($p1.args). INCONCLUSIVE: the case's k_f = k_p + 3 counts ticks from 1, while hook 16 and the trace label the first tick 0; ruling requested."
# Path 2: natural overspeed. Run 1 finds the fault and the first tick above 8,500 rpm; run 2 pauses there and steps.
$p2a = Invoke-B 'V05k_path2_find' @{ inputs = (New-Inputs @(0.0, 'in.accelerator_analog', 1.0)); duration_s = 10 } @('--no-limiter') -OkExit 0, 7
if ($p2a.exit -ne 7) {
    Add-Result 'V-05' 'k path 2' 'natural overspeed: gated only if a fault occurs within N(10 s)' "no fault within 10 s (exit $($p2a.exit)); max rpm $((($p2a.trace | ForEach-Object { D $_.rpm }) | Measure-Object -Maximum).Maximum)" 'exact' 'NOT GATED (no natural fault)' 'out/V05k_path2_find'
} else {
    $kp2 = [int](($p2a.trace | Where-Object { (D $_.rpm) -gt 8500 } | Select-Object -First 1).tick)
    $seqP = @(@{ op = 'advance_to'; tick = $kp2 + 1 }, @{ op = 'pause' }, @{ op = 'step_angle'; deg = 10; repeat = 2000; log = 'each' }, @{ op = 'advance'; ticks = 1 }, @{ op = 'advance_until_angle'; delta_deg = 10 })
    $p2 = Invoke-B 'V05k_path2' @{ inputs = (New-Inputs @(0.0, 'in.accelerator_analog', 1.0)); ops = $seqP } @('--no-limiter') -Record -OkExit 0, 7
    # flatten: step_angle with log 'each' writes one record per call
    $t2 = Test-K $p2 "path 2 (natural, pause after tick $kp2 above 8,500 rpm; find-run fault $($p2a.run.fault | ConvertTo-Json -Compress))"
    Add-Result 'V-05' 'k path 2' 'natural overspeed: same bookkeeping as path 1 at the natural fault' $t2.txt 'exact' (PF $t2.ok) 'out/V05k_path2, out/V05k_path2_find'
}
Save-Results 'results_v05k.json'
