# ENG-001 VR1a-2 addendum: V-03 h5, h6 (draft 2.6, R6v L-6). validation_engineer, 2026-12-30.
# NOTE PowerShell variable names are case-insensitive: never reuse a name that differs only in case.
. "$PSScriptRoot\lib.ps1"
function In($tick, $ch, $v = 1.0) { @{ tick = $tick; channel = $ch; value = $v } }
$rup = 0.001 / 0.15; $kr = 1500; $TEnd = 4000; $kp = 3200
$Kh = In 500 'in.key_w' 1
function V3([string]$id, [object[]]$ins) { Invoke-Scen $id @{ initial_state = 'prescribed'; ticks = $TEnd; inputs = $ins } }

$r = V3 'V03h5' @($Kh, (In $kr 'in.key_w' 0), (In $kr 'release_all'), (In $kp 'in.key_w' 1))
$p = Get-P $r; $z = Test-PRange $p $kr $kp 0
$ok = $p[$kr - 1] -eq 1 -and $z[0] -and [math]::Abs($p[$kp] - $rup) -le 1e-12
Add-Result 'V-03' 'h5 (d2.6)' 'key held; key_w false then release_all at k_r: p=0 over [k_r, 3.2 s); key-down at 3.2 s is an edge: p(3200)=r_up' "p(1499)=$(F $p[$kr-1]); p==0 over [1500,3200): $($z[0]) $(if(-not $z[0]){"first bad $($z[1])"}); p(3200)=$(F $p[$kp])" 'exact; r_up 1e-12' (PF $ok) 'out/V03h5'

$a = V3 'V03h6' @($Kh, (In $kr 'focus_lost'), (In $kr 'in.key_w' 0), (In $kp 'in.key_w' 1))
$b = V3 'V03h6_ref' @($Kh, (In $kr 'release_all'), (In $kr 'in.key_w' 0), (In $kp 'in.key_w' 1))
$p = Get-P $a; $z = Test-PRange $p $kr $kp 0
$dp = Same-Seq ($a.trace.p) ($b.trace.p); $dh = Same-Seq (Get-Hash $a) (Get-Hash $b)
$ok = $p[$kr - 1] -eq 1 -and $z[0] -and [math]::Abs($p[$kp] - $rup) -le 1e-12 -and -not $dp -and -not $dh
Add-Result 'V-03' 'h6 (d2.6)' 'focus_lost then key_w false at k_r (adapter pattern), key-down at 3.2 s with no focus_regained: p=0 over [k_r, 3.2 s), p(3200)=r_up; p and H identical to release_all in place of focus_lost' "p(1499)=$(F $p[$kr-1]); p==0 over [1500,3200): $($z[0]); p(3200)=$(F $p[$kp]); p vs ref: $(if($dp){$dp}else{'identical'}); H vs ref: $(if($dh){$dh}else{'identical'})" 'exact; r_up 1e-12' (PF $ok) 'out/V03h6, out/V03h6_ref'

$c = V3 'V03h5_control' @($Kh, (In $kr 'release_all'), (In $kp 'in.key_w' 1))
$p = Get-P $c; $z = Test-PRange $p $kr $TEnd 0
Add-Result 'V-03' 'h5 control' 'negative control for h5: without the key_w false, the 3.2 s key_w true is not an edge (raw already true), so p stays 0' "p==0 over [1500,4000): $($z[0]); p(3200)=$(F $p[$kp])" 'exact' (PF $z[0]) 'out/V03h5_control' 'Shows h5 detects whether the raw key-up was tracked through the release.'
$script:Results | ConvertTo-Json -Depth 5 | Set-Content -Encoding utf8 "$RunDir\results_addendum.json"
