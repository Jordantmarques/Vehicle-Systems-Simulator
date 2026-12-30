# ENG-001 V-05 k faulted bookkeeping (cases draft 2.11 / ENG-001-V12: path 1 at k_f = k_p + 2, 0-based labels; lead ruling after VR1b rev 1). validation_engineer. Not production code.
. "$PSScriptRoot\lib1b.ps1"
$kf = 2   # d2.11: k_p = 0 (idle_warm is stored at tick 0); the first tick run carries label 0, so k_f = k_p + 2 = 2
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
$t1 = Test-K $p1 'path 1 (inject label 2 = k_p + 2, overspeed)'
$fc = @($p1.ops | Where-Object { $_.op -ne 'pause' -and $_.result.status -eq 'faulted' } | Select-Object -First 1)
$kOk = $p1.run.fault.tick -eq $kf -and [int]$fc[0].result.k_end -eq $kf
# Information: the d2.10 placement (label 3), which VR1b rev 1 gated INCONCLUSIVE.
$po = Invoke-B 'V05k_path1_d210_label3' @{ ops = $seq } @('--inject-fault', '3:overspeed') -Record -OkExit 0, 7
$to = Test-K $po 'd2.10 placement (inject label 3, information)'
Add-Result 'V-05' 'k path 1' 'd2.11: hook 16 at label k_f = k_p + 2; faulting call (the second step): 0 ticks, last accepted label k_p + 1 (k_end = k_p + 2), theta*=base=last accepted theta_c, n 0, Delta 10 kept; later calls faulted (advance too), nothing changes; one {tick,fault,reason} in the replay body' "$($t1.txt); fault tick $($p1.run.fault.tick), faulting call k_end $($fc[0].result.k_end). Information, d2.10 placement: $($to.txt)" 'exact' (PF ($t1.ok -and $kOk)) 'out/V05k_path1, out/V05k_path1_d210_label3' 'Tick placement set after the VR1b rev 1 result (lead ruling 1, cases d2.11); disclosed.'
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
