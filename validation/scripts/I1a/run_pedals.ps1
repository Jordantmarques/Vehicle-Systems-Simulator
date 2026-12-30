# ENG-001 VR1a: V-02 a, b, c, e and V-03 a–h3 (I1a). validation_engineer, 2026-12-29.
. "$PSScriptRoot\lib.ps1"
$rup = 0.001 / 0.15; $rdn = 0.001 / 0.10
function In($tick, $ch, $v = 1.0) { @{ tick = $tick; channel = $ch; value = $v } }

# ---------- V-02 ----------
$k = 100
$r = Invoke-Scen 'V02a' @{ initial_state = 'prescribed'; ticks = 1000; inputs = @((In $k 'in.key_w' 1), (In $k 'in.key_w' 0)) }
$p = Get-P $r
$z1 = Test-PRange $p 0 $k 0; $z2 = Test-PRange $p ($k + 1) 1000 0
$ok = $z1[0] -and $z2[0] -and [math]::Abs($p[$k] - 1 / 150) -le 1e-12
Add-Result 'V-02' 'a' 'p(k)=1/150, p(k+1..)=0, p(<k)=0 (k=100)' "p(100)=$(F $p[$k]); p(101)=$(F $p[$k+1]); zeros ok: $($z1[0]) $($z2[0])" '1e-12' (PF $ok) 'out/V02a'

$n = 100
$r = Invoke-Scen 'V02b' @{ initial_state = 'prescribed'; ticks = 1000; inputs = @((In $k 'in.key_w' 1), (In ($k + $n) 'in.key_w' 0)) }
$p = Get-P $r; $bad = @()
for ($i = 0; $i -lt $n; $i++) { $e = [math]::Min(1.0, ($i + 1) / 150); if ([math]::Abs($p[$k + $i] - $e) -gt 1e-12) { $bad += $k + $i } }
$Pk = $p[$k + $n - 1]
for ($j = 0; $j -lt 300; $j++) { $e = [math]::Max(0.0, $Pk - ($j + 1) / 100); if ([math]::Abs($p[$k + $n + $j] - $e) -gt 1e-12) { $bad += $k + $n + $j } }
$ok = $bad.Count -eq 0 -and [math]::Abs($Pk - 100 / 150) -le 1e-12
Add-Result 'V-02' 'b' 'ramp up (i+1)/150 for 100 ticks, P=100/150, then P-(j+1)/100 to 0' "P=$(F $Pk); max dev ticks bad: $($bad.Count)" '1e-12' (PF $ok) 'out/V02b'

$r = Invoke-Scen 'V02c1' @{ initial_state = 'prescribed'; ticks = 400; inputs = @((In $k 'in.accelerator_analog' 0.5), (In $k 'in.accelerator_analog' 0.0)) }
$p = Get-P $r; $z = Test-PRange $p ($k + 1) 400 0
$ok1 = $p[$k] -eq 0.5 -and $z[0] -and (Test-PRange $p 0 $k 0)[0]
$r = Invoke-Scen 'V02c2' @{ initial_state = 'prescribed'; ticks = 400; inputs = @((In $k 'in.accelerator_analog' 0.2), (In $k 'in.accelerator_analog' 0.7), (In $k 'in.accelerator_analog' 0.4), (In $k 'in.accelerator_analog' 0.1)) }
$q = Get-P $r; $z = Test-PRange $q ($k + 1) 400 0.1
$ok2 = $q[$k] -eq 0.7 -and $z[0]
Add-Result 'V-02' 'c' 'p(k)=0.5,p(k+1..)=0; form 2: p(k)=0.7,p(k+1..)=0.1' "form1 p(k)=$(F $p[$k]) p(k+1)=$(F $p[$k+1]); form2 p(k)=$(F $q[$k]) p(k+1)=$(F $q[$k+1])" 'exact' (PF ($ok1 -and $ok2)) 'out/V02c1, out/V02c2'

$ins = @((In $k 'in.key_w' 1)); for ($tt = $k + 33; $tt -lt $k + 500; $tt += 33) { $ins += In $tt 'in.key_w' 1 }; $ins += In ($k + 500) 'in.key_w' 0
$a = Invoke-Scen 'V02e_repeat' @{ initial_state = 'prescribed'; ticks = 1000; inputs = $ins }
$b = Invoke-Scen 'V02e_single' @{ initial_state = 'prescribed'; ticks = 1000; inputs = @((In $k 'in.key_w' 1), (In ($k + 500) 'in.key_w' 0)) }
$dp = Same-Seq ($a.trace.p) ($b.trace.p); $dh = Same-Seq (Get-Hash $a) (Get-Hash $b)
Add-Result 'V-02' 'e' 'p trace and H sequence bitwise identical (auto-repeat every 33 ticks vs single press)' "p: $(if($dp){$dp}else{'identical'}); H: $(if($dh){$dh}else{'identical'}) ($($ins.Count - 2) repeats)" 'exact' (PF (-not $dp -and -not $dh)) 'out/V02e_repeat, out/V02e_single'

# ---------- V-03 ----------
$kr = 1500; $TEnd = 4000
$Kh = In 500 'in.key_w' 1; $Ah = In 500 'in.accelerator_analog' 0.6
function V3([string]$id, [object[]]$ins, [switch]$Rec) { Invoke-Scen $id @{ initial_state = 'prescribed'; ticks = $TEnd; inputs = $ins } -Record:$Rec }

$ra = V3 'V03a' @($Kh, (In $kr 'release_all'))
$p = Get-P $ra; $z = Test-PRange $p $kr $TEnd 0
Add-Result 'V-03' 'a' 'p(k_r)=0 and p=0 until a new key-down (none follows); precondition p(k_r-1)=1' "p(1499)=$(F $p[$kr-1]); p==0 over [1500,4000): $($z[0]) $(if(-not $z[0]){"first bad $($z[1])"})" 'exact' (PF ($z[0] -and $p[$kr - 1] -eq 1)) 'out/V03a'

$r = V3 'V03b' @($Ah, (In $kr 'release_all'))
$p = Get-P $r; $z = Test-PRange $p $kr $TEnd 0
Add-Result 'V-03' 'b' 'p(k_r)=0 and thereafter; precondition p(k_r-1)=0.6' "p(1499)=$(F $p[$kr-1]); p==0 over [1500,4000): $($z[0])" 'exact' (PF ($z[0] -and $p[$kr - 1] -eq 0.6)) 'out/V03b'

$r = V3 'V03b2' @($Ah, (In $kr 'release_all'), (In 1600 'in.accelerator_analog' 0.6), (In 1700 'in.accelerator_analog' 0.7), (In 1800 'in.accelerator_analog' 0.04), (In 1900 'in.accelerator_analog' 0.6))
$p = Get-P $r; $z1 = Test-PRange $p $kr 1800 0; $z2 = Test-PRange $p 1800 1900 0.04; $z3 = Test-PRange $p 1900 $TEnd 0.6
Add-Result 'V-03' 'b2' 'p=0 [1500,1800); 0.04 [1800,1900); 0.6 from 1900' "segments ok: $($z1[0]) $($z2[0]) $($z3[0])" 'exact' (PF ($z1[0] -and $z2[0] -and $z3[0])) 'out/V03b2'

$r = V3 'V03c' @($Kh, $Ah, (In $kr 'release_all'))
$p = Get-P $r; $z = Test-PRange $p $kr $TEnd 0
Add-Result 'V-03' 'c' 'p(k_r)=0; both sources latched off thereafter' "p(1499)=$(F $p[$kr-1]); p==0 over [1500,4000): $($z[0])" 'exact' (PF ($z[0] -and $p[$kr - 1] -eq 1)) 'out/V03c'

$rd = V3 'V03d' @($Kh, (In $kr 'device_disconnected')) -Rec
$p = Get-P $rd; $z = Test-PRange $p $kr $TEnd 0
$recl = @(Get-Content "$($rd.dir)\recording.jsonl" | ForEach-Object { $_ | ConvertFrom-Json })
$inrec = @($recl | Where-Object { $_.PSObject.Properties.Name -contains 'channel' -and $_.channel -eq 'device_disconnected' -and $_.tick -eq $kr }).Count
$same = (Same-Seq ($rd.trace.p) ($ra.trace.p))
Add-Result 'V-03' 'd' 'device_disconnected alone: same as (a); in the recording at k_r' "p==0 from 1500: $($z[0]); p trace vs (a): $(if($same){$same}else{'identical'}); recording entries at 1500: $inrec" 'exact' (PF ($z[0] -and -not $same -and $inrec -eq 1)) 'out/V03d'

$r = V3 'V03d2' @($Kh, (In $kr 'device_disconnected'), (In $kr 'release_all'))
$dp = Same-Seq ($r.trace.p) ($rd.trace.p); $dh = Same-Seq (Get-Hash $r) (Get-Hash $rd)
Add-Result 'V-03' 'd2' 'device_disconnected + release_all in one tick: p and H bitwise identical to (d)' "p: $(if($dp){$dp}else{'identical'}); H: $(if($dh){$dh}else{'identical'})" 'exact' (PF (-not $dp -and -not $dh)) 'out/V03d2'

$r = V3 'V03d3' @($Kh, (In $kr 'focus_lost'))
$dp = Same-Seq ($r.trace.p) ($rd.trace.p); $dh = Same-Seq (Get-Hash $r) (Get-Hash $rd)
Add-Result 'V-03' 'd3' 'focus_lost alone: p and H bitwise identical to (d)' "p: $(if($dp){$dp}else{'identical'}); H: $(if($dh){$dh}else{'identical'})" 'exact' (PF (-not $dp -and -not $dh)) 'out/V03d3'

$eIns = @($Kh, (In $kr 'release_all'), (In 2500 'focus_regained'), (In 3000 'in.key_w' 0), (In 3200 'in.key_w' 1))
$re = V3 'V03e' $eIns
$p = Get-P $re; $z = Test-PRange $p $kr 3200 0
$ok = $z[0] -and [math]::Abs($p[3200] - $rup) -le 1e-12
Add-Result 'V-03' 'e' 'p=0 over [1500,3200); p(3200)=r_up (ramp restarts from 0)' "p==0: $($z[0]); p(3200)=$(F $p[3200])" 'exact; r_up 1e-12' (PF $ok) 'out/V03e'

$e2 = @($Kh, (In $kr 'release_all'), (In 2500 'focus_regained')); for ($tt = 2500; $tt -lt 3000; $tt += 33) { $e2 += In $tt 'in.key_w' 1 }; $e2 += @((In 3000 'in.key_w' 0), (In 3200 'in.key_w' 1))
$r = V3 'V03e2' $e2
$dp = Same-Seq ($r.trace.p) ($re.trace.p); $dh = Same-Seq (Get-Hash $r) (Get-Hash $re)
Add-Result 'V-03' 'e2' 'as (e) with auto-repeat 2500-2999: p identical to (e)' "p: $(if($dp){$dp}else{'identical'}); H (info): $(if($dh){$dh}else{'identical'})" 'exact' (PF (-not $dp)) 'out/V03e2'

$r = V3 'V03f' @($Ah, (In $kr 'release_all'), (In 2500 'in.accelerator_analog' 0.04), (In 2600 'in.accelerator_analog' 0.6))
$p = Get-P $r; $z1 = Test-PRange $p $kr 2500 0; $z2 = Test-PRange $p 2500 2600 0.04; $z3 = Test-PRange $p 2600 $TEnd 0.6
Add-Result 'V-03' 'f' 'p=0 [1500,2500); 0.04 [2500,2600); 0.6 from 2600' "segments ok: $($z1[0]) $($z2[0]) $($z3[0])" 'exact' (PF ($z1[0] -and $z2[0] -and $z3[0])) 'out/V03f'

$r = V3 'V03h1' @((In $kr 'in.accelerator_analog' 0.9), (In $kr 'release_all'), (In $kr 'in.accelerator_analog' 0.03), (In $kr 'in.accelerator_analog' 0.8), (In $kr 'in.accelerator_analog' 0.5))
$p = Get-P $r
$ok = $p[$kr] -eq 0 -and $p[$kr + 1] -eq 0.5 -and (Test-PRange $p 0 $kr 0)[0]
Add-Result 'V-03' 'h1' 'p(k_r)=0; p(k_r+1)=0.5 (last value, not peak 0.8)' "p(1500)=$(F $p[$kr]); p(1501)=$(F $p[$kr+1])" 'exact' (PF $ok) 'out/V03h1'

$r = V3 'V03h2' @((In $kr 'release_all'), (In $kr 'in.key_w' 1))
$p = Get-P $r
$ok = $p[$kr] -eq 0 -and [math]::Abs($p[$kr + 1] - $rup) -le 1e-12
Add-Result 'V-03' 'h2' 'p(k_r)=0; p(k_r+1)=r_up (raw false->true is an edge)' "p(1500)=$(F $p[$kr]); p(1501)=$(F $p[$kr+1])" 'exact; r_up 1e-12' (PF $ok) 'out/V03h2'

$r = V3 'V03h3' @($Kh, (In $kr 'release_all'), (In $kr 'in.key_w' 1))
$p = Get-P $r; $z = Test-PRange $p $kr $TEnd 0
Add-Result 'V-03' 'h3' 'held key, release_all then auto-repeat true: p=0 from k_r (no edge)' "p==0 over [1500,4000): $($z[0])" 'exact' (PF $z[0]) 'out/V03h3'


# ---------- draft 2.5 additions (V-03 d4, h4); frozen file validation/ENG-001_cases.md manifest ENG-001-V6, review pending ----------
$r = V3 'V03d4' @((In $kr 'in.accelerator_analog' 0.9), (In $kr 'device_disconnected'), (In $kr 'in.accelerator_analog' 0.03), (In $kr 'in.accelerator_analog' 0.5))
$p = Get-P $r
$ok = $p[$kr] -eq 0 -and $p[$kr + 1] -eq 0.5 -and (Test-PRange $p 0 $kr 0)[0]
Add-Result 'V-03' 'd4 (d2.5)' 'analog 0.9, device_disconnected, 0.03, 0.5 in one tick: p(k_r)=0, p(k_r+1)=0.5, p=0 before' "p(1500)=$(F $p[$kr]); p(1501)=$(F $p[$kr+1])" 'exact' (PF $ok) 'out/V03d4'
$ign0 = [int]$ra.trace[$kr - 1].ignition; $ignNew = if ($ign0 -eq 0) { 2 } else { 0 }
$r = V3 'V03h4' @($Kh, (In $kr 'in.ignition' $ignNew), (In $kr 'in.accelerator_analog' 0.6), (In $kr 'release_all'))
$p = Get-P $r; $z = Test-PRange $p $kr $TEnd 0
$ig = [int]$r.trace[$kr].ignition; $igEnd = [int]$r.trace[$TEnd - 1].ignition
$dh = Same-Seq (Get-Hash $r) (Get-Hash $ra)
$ok = $z[0] -and $ig -eq $ignNew -and $igEnd -eq $ignNew -and [bool]$dh
Add-Result 'V-03' 'h4 (d2.5)' 'ignition then analog 0.6 then release_all in one tick: p=0 from k_r (analog discarded); ignition applies from k_r; H differs from (a)' "p==0 over [1500,4000): $($z[0]); ignition before $ign0, at 1500 $ig, at end $igEnd (submitted $ignNew); H vs (a): $(if($dh){$dh}else{'identical'})" 'exact' (PF $ok) 'out/V03h4' 'I1a part only; the dyno part runs in I1b.'
$script:Results | ConvertTo-Json -Depth 5 | Set-Content -Encoding utf8 "$RunDir\results_pedals.json"
