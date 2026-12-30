# ENG-001 V-05 f negative control (R7v M-2). validation_engineer, 2026-12-30. Not production code.
# Applies the exact C2.12 check of run_v05.ps1 (lib.ps1 Test-EventGroups, event model from data/) to the 12 V-05 runs of
# an existing run folder, reading only its out/ files (no CLI run). Usage:
#   pwsh -File validation/scripts/I1a/run_v05f_control.ps1 <run folder name under validation/runs>
param([Parameter(Mandatory)][string]$Folder)
$env:VSS_VRUN = $Folder
. "$PSScriptRoot\lib.ps1"
$EM = Get-EventModel
$tot = 0; $uneq = 0; $probs = 0; $lines = @()
foreach ($phi in @('0', '37.5', '359.9', '719.99')) { foreach ($rn in 'A', 'B', 'C') {
    $d = "$OutDir\V05_phi$($phi)_$rn"
    $ops = @(Get-Content "$d\ops.jsonl" | Where-Object { $_ } | ForEach-Object { $_ | ConvertFrom-Json })
    $steps = @($ops | Where-Object { $_.op -eq 'step_angle' }); $s0 = $steps[0].result.theta_star; $se = $steps[-1].result.theta_star
    $ev = @(Get-Content "$d\events.jsonl" | Where-Object { $_ } | ForEach-Object { $_ | ConvertFrom-Json } |
        Where-Object { (Cmp-Ang $_.angle_rev $_.angle_frac $s0.rev $s0.frac) -gt 0 -and (Cmp-Ang $_.angle_rev $_.angle_frac $se.rev $se.frac) -le 0 })
    $t = Test-EventGroups $ev $EM "V05_phi$($phi)_$rn"
    $tot += $t.multi; $uneq += $t.unequal; $probs += $t.problems.Count
    $lines += "V05_phi$($phi)_$rn : multi-event groups $($t.multi), with unequal tick/fraction $($t.unequal), problems $($t.problems.Count)"
} }
$lines += "TOTAL $Folder : multi-event groups $tot, with unequal tick/fraction $uneq, problems $probs (event model: $($EM.source -replace [regex]::Escape($Root + '\'), ''))"
$lines
