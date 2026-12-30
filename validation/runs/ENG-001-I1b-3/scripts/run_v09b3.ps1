# ENG-001 V-09 B, VR1b rev 3 (cases draft 2.13 / ENG-001-V14). validation_engineer. Not production code.
# IN-TAP-HOLD-B d2.13: 0 (0-0.5 s), 1.0 (0.5-0.6 s), 0 (0.6-2.0 s), alpha_B (2.0-3.0 s), 0 (3.0-10.0 s); FX-IDLE; --freeze-idle-pi in
# every ladder run (hook 12); limiter on. alpha_B = largest of {0.2, 0.15, 0.1, 0.05, 0.04, 0.03} with limiter_active = 0 on
# every tick and peak RPM <= 7,500 rpm in every ladder run. None qualifies: INCONCLUSIVE, back to the lead, no further change.
# Checks and thresholds as d2.10 (Test-B, unchanged). Values that fail selection have their convergence figures neither
# reported nor read (Test-B computes them; this script prints only the selection data for those).
. "$PSScriptRoot\lib09.ps1"
$Bexp = 'ladder 1/0.5/0.25 ms: e1 > e2 (floor rule) for RPM, theta, p_m, p_b; event order identical; thresholds: RPM <= 0.5 % of peak, theta(end) <= 0.2 % of travel, torque terms <= 2 % of peak |net|, p_m and p_b <= 1 kPa, event time error x omega <= 0.1 deg'
$sel = @(); $bB = $null
foreach ($aB in 0.2, 0.15, 0.1, 0.05, 0.04, 0.03) {
    $x = Test-B "V09B3_a$($aB.ToString($Inv))" $aB @('--freeze-idle-pi') 3.0
    $qual = @(0..2 | Where-Object { $x.lim[$_] -ne 0 -or $x.peaks[$_] -gt 7500 }).Count -eq 0
    $pkT = @($x.LB | ForEach-Object { $rp = $_.c['rpm']; $im = [array]::IndexOf($rp, ($rp | Measure-Object -Maximum).Maximum); [math]::Round(($im + 1) * $_.dt, 3) })
    $sel += "alpha_B $aB`: peak rpm $(($x.peaks | ForEach-Object { [math]::Round($_, 1) }) -join '/') at t $($pkT -join '/') s, limiter ticks $($x.lim -join '/'), qualifies $qual"
    if ($qual) { $bB = $x; $bB | Add-Member -NotePropertyName a -NotePropertyValue $aB; break }
}
$note = 'Scenario pre-registered in cases d2.13 (V14) after the VR1b rev 2 INCONCLUSIVE; known: alpha 0.05 peaked at 7,596.4 rpm at the end of the 2 s hold (d2.12 form), its convergence figures not read. Thresholds unchanged. Any failure is a FAIL (d2.12).'
if (-not $bB) { Add-Result 'V-09' 'B' "IN-TAP-HOLD-B (cases d2.13; --freeze-idle-pi; hold 2-3 s): $Bexp" "no alpha_B qualifies: $($sel -join '; ')" 'as stated [INT]' 'INCONCLUSIVE' 'out/V09B3_*' $note }
else { Add-Result 'V-09' 'B' "IN-TAP-HOLD-B (cases d2.13; --freeze-idle-pi; hold alpha_B over 2-3 s chosen by the pre-registered rule; any failure is a FAIL): $Bexp" "selection: $($sel -join '; '); chosen alpha_B $($bB.a). $($bB.txt); switches (reported, not gated): $($bB.sw)" 'as stated [INT]' $bB.res "out/V09B3_a$($bB.a.ToString($Inv))_dt*" $note }
Save-Results 'results_v09b3.json'