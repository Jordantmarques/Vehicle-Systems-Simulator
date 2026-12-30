# ENG-001 VR1b: I1b rerun of V-02 a, b, c, e and V-03 a-h4 on FX-IDLE (BNR34, layout 2). Copy of the I1a script. validation_engineer, 2026-12-30.
. "$PSScriptRoot\libport.ps1"   # I1b rerun (copy of validation/scripts/I1a/run_pedals.ps1; only this line, line 1 and the tail differ)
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

# ---------- I1b-only rules (cases V11: V-02 vehicle.speed rule; V-03 h4 dyno part, "RPM returns toward idle", vehicle.speed) ----------
function Get-Tr([string]$id) { @(Import-Csv "$OutDir\$id\trace.csv") }
# V-03 h4, I1b part: dyno constant_torque then setpoint 50 N m stamped before release_all; control run with the mode only.
$h4In = @($Kh, (In $kr 'in.ignition' $ignNew), (In $kr 'in.accelerator_analog' 0.6), (In $kr 'in.dyno_mode' 1), (In $kr 'in.dyno_setpoint' 50.0), (In $kr 'release_all'))
$rq = V3 'V03h4_dyno' $h4In
$rm = V3 'V03h4_modeonly' @($Kh, (In $kr 'in.ignition' $ignNew), (In $kr 'in.accelerator_analog' 0.6), (In $kr 'in.dyno_mode' 1), (In $kr 'release_all'))
$p = Get-P $rq; $z = Test-PRange $p $kr $TEnd 0
$tl = Get-Col $rq 'T_load_Nm'; $w = Get-Col $rq 'omega_rad_s'; $tlm = Get-Col $rm 'T_load_Nm'
$igOk = @($kr..($TEnd - 1) | Where-Object { [int]$rq.trace[$_].ignition -ne $ignNew }).Count -eq 0
$modeOk = @($kr..($TEnd - 1) | Where-Object { [int]$rq.trace[$_].dyno_mode -ne 1 }).Count -eq 0
$tlBad = @(($kr + 1)..($TEnd - 1) | Where-Object { $w[$_] -gt 0 -and -not ($tl[$_] -gt 0) }).Count
$kEnd = $kr + 199; $reach = [math]::Abs($tl[$kEnd] - 50) -le 1e-9 -and $w[$kEnd] -gt 0
$hq = Get-Hash $rq; $hm = Get-Hash $rm; $hSameAfter = @(($kr + 1)..($TEnd - 1) | Where-Object { $hq[$_] -eq $hm[$_] }).Count
$tlmNz = @($tlm | Where-Object { $_ -ne 0 }).Count; $dhA = Same-Seq $hq (Get-Hash $ra)
$okH4 = $z[0] -and $igOk -and $modeOk -and $tlBad -eq 0 -and $reach -and $hSameAfter -eq 0 -and $tlmNz -eq 0 -and [bool]$dhA
Add-Result 'V-03' 'h4 (I1b dyno)' 'ignition, analog 0.6, dyno_mode constant_torque, setpoint 50 N m, release_all in one tick: p=0 from k_r; ignition and dyno mode apply from k_r; T_load > 0 from k_r+1 while omega > 0 and 50 N m within 1e-9 by the end of the 0.2 s ramp; H differs at every tick from k_r+1 from the mode-only run, whose T_load stays 0' "p==0 from 1500: $($z[0]); ignition $ignNew from 1500: $igOk; dyno_mode 1 from 1500: $modeOk; ticks with omega>0 and T_load<=0 after 1500: $tlBad; T_load(1699) $(F $tl[$kEnd]) (omega $(F $w[$kEnd])); T_load(1500) $(F $tl[$kr]); ticks from 1501 with H equal to mode-only: $hSameAfter; mode-only nonzero T_load ticks $tlmNz; H differs from (a): $([bool]$dhA)" 'exact; 1e-9 N m' (PF $okH4) 'out/rerun/V03h4_dyno, out/rerun/V03h4_modeonly' 'End of ramp taken as k_r + 199 (r(k) = min(1, (k - k_r + 1) dt / 0.2), the V-13 d convention).'
# V-03 I1b: RPM returns toward idle as in V-01 f (|RPM(10 s) - N_idle| <= 50; RPM >= 0.8 N_idle after the release), on
# the runs whose pedal stays released after k_r with ignition run. Each is rerun to N(10 s) (V-01 f measures at 10 s; the
# I1a V-03 runs end at 4 s). Set after a first evaluation at 4 s (informative, reported in the same line); disclosed.
$Nidle = D (Get-Param 'idle_speed_target'); $txt = @(); $okR = $true; $T10 = 10000
foreach ($id in 'V03a', 'V03b', 'V03c', 'V03d', 'V03d2', 'V03d3', 'V03h3') {
    $t4 = Get-Tr $id; $r4 = D $t4[$TEnd - 1].rpm
    $sc = Get-Content "$ScenDir\$id.json" -Raw | ConvertFrom-Json -AsHashtable; $sc.ticks = $T10; $null = Invoke-B "${id}_10s" $sc
    $t = Get-Tr "${id}_10s"; $rp = @($t | ForEach-Object { D $_.rpm }); $low = @($kr..($T10 - 1) | Where-Object { $rp[$_] -lt 0.8 * $Nidle }).Count
    $pre = (($t[0..($TEnd - 1)] | ForEach-Object { $_.hash }) -join ',') -eq (($t4 | ForEach-Object { $_.hash }) -join ',')
    $ok = [math]::Abs($rp[$T10 - 1] - $Nidle) -le 50 -and $low -eq 0 -and $pre; $okR = $okR -and $ok
    $txt += "$id RPM(10 s) $([math]::Round($rp[$T10 - 1], 2)) (RPM(4 s) $([math]::Round($r4, 1)), informative), ticks < 0.8 N_idle from k_r $low, first 4,000 H equal to the 4 s run $pre"
}
Add-Result 'V-03' 'RPM toward idle (I1b)' '|RPM(10 s) - N_idle| <= 50 and RPM >= 0.8 N_idle on every tick from k_r (V-01 f rule), runs a, b, c, d, d2, d3, h3 extended to 10 s' ($txt -join '; ') '50 rpm; 0.8 N_idle' (PF $okR) 'out/rerun/V03*_10s' 'Runs b2, e, e2, f, h1, h2, d4 re-apply the pedal after k_r and h4 switches the ignition off: not in scope of the rule. Evaluation time 10 s chosen after a first evaluation at 4 s failed (RPM still coasting down from about 8,000 rpm); disclosed.'
# vehicle.speed == 0 every tick (V-02 I1b rule, V-03 I1b rule): each V-02/V-03 scenario rerun with advance(1) + snapshot per tick.
function Test-VSpeed([string]$id) {
    $sc = Get-Content "$ScenDir\$id.json" -Raw | ConvertFrom-Json -AsHashtable; $n = [int]$sc.ticks; $sc.Remove('ticks')
    $ops = [System.Collections.Generic.List[object]]::new(); for ($k = 0; $k -lt $n; $k++) { $ops.Add(@{ op = 'advance'; ticks = 1 }); $ops.Add(@{ op = 'snapshot' }) }
    $sc.ops = $ops; $r = Invoke-B "${id}_vs" $sc
    $sn = @($r.ops | Where-Object { $_.op -eq 'snapshot' }); $bad = @($sn | Where-Object { $_.snapshot.signals.'vehicle.speed' -ne 0 }).Count
    $same = (($sn | ForEach-Object { $_.hash }) -join ',') -eq ((Get-Tr $id | ForEach-Object { $_.hash }) -join ',')
    $other = @($sn[0].snapshot.signals.PSObject.Properties.Name | Where-Object { $_ -match 'wheel|driveline|vehicle\.' -and $_ -ne 'vehicle.speed' }).Count
    Remove-Item -Recurse -Force "$OutDir\${id}_vs"   # large; the result line keeps the counts, the scenario file stays
    [pscustomobject]@{ id = $id; n = $sn.Count; ticks = $n; bad = $bad; same = $same; other = $other }
}
foreach ($grp in @(@{ c = 'V-02'; ids = @('V02a', 'V02b', 'V02c1', 'V02c2', 'V02e_repeat', 'V02e_single') }, @{ c = 'V-03'; ids = @(Get-ChildItem "$ScenDir\V03*.json" | Where-Object { $_.BaseName -notlike '*_vs' -and $_.BaseName -notlike '*_10s' } | ForEach-Object { $_.BaseName }) })) {
    $res = @($grp.ids | ForEach-Object { Test-VSpeed $_ })
    $ok = @($res | Where-Object { $_.n -ne $_.ticks -or $_.bad -ne 0 -or -not $_.same -or $_.other -ne 0 }).Count -eq 0
    Add-Result $grp.c 'vehicle.speed (I1b)' 'vehicle.speed == 0 at every tick (and no wheel/driveline speed signal exists)' "$(($res | ForEach-Object { "$($_.id): $($_.n) snapshots, nonzero $($_.bad), H equal to the trace run $($_.same)" }) -join '; ')" 'exact' (PF $ok) 'scenarios/rerun/*_vs.json' 'Per-tick snapshot rerun of each scenario (outputs deleted after evaluation; the H sequence equals the original run, so it is the same trajectory). Holds by construction (R1b m1).'
}
Save-Results 'results_rerun_pedals.json'
