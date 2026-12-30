# ENG-001 V-01 (neutral tap and hold) and V-10 [CAL] (rated points) on BNR34, I1b (cases draft 2.10 / ENG-001-V11).
# validation_engineer. Not production code.
. "$PSScriptRoot\lib1b.ps1"
$Nidle = D (Get-Param 'idle_speed_target'); $Nlim = D (Get-Param 'rev_limit_fuel_cut')
$tap = @(@(0.0, 'in.accelerator_analog', 0.0), @(0.5, 'in.accelerator_analog', 1.0), @(0.6, 'in.accelerator_analog', 0.0), @(2.0, 'in.accelerator_analog', 0.3), @(4.0, 'in.accelerator_analog', 0.0))
$r = Invoke-B 'V01' @{ duration_s = 10; inputs = (New-Inputs $tap) }
$t = $r.trace; $n = $t.Count; $dt = 0.001
$rpm = @($t | ForEach-Object { D $_.rpm }); $w = @($t | ForEach-Object { D $_.omega_rad_s }); $p = @($t | ForEach-Object { D $_.p })
function Get-T0([int]$k) { [math]::Round([int]$t[$k].tick * $dt, 9) }   # tick start time: row k = tick k, [k dt, (k+1) dt)
# a: vehicle.speed via a per-tick snapshot run (vehicle.speed is not a trace column); no wheel/driveline signals exist
$ops = @(); for ($k = 0; $k -lt 10000; $k++) { $ops += @{ op = 'advance'; ticks = 1 }; $ops += @{ op = 'snapshot' } }
$ra = Invoke-B 'V01_a_snap' @{ inputs = (New-Inputs $tap); ops = $ops }
$snaps = @($ra.ops | Where-Object { $_.op -eq 'snapshot' })
$vs = @($snaps | ForEach-Object { $_.snapshot.signals.'vehicle.speed' }); $vsBad = @($vs | Where-Object { $_ -ne 0 }).Count
$drv = @($snaps[0].snapshot.signals.PSObject.Properties.Name | Where-Object { $_ -match 'wheel|driveline|vehicle\.' -and $_ -ne 'vehicle.speed' })
$hSame = (@($ra.ops | Where-Object { $_.op -eq 'snapshot' } | ForEach-Object { $_.hash }) -join ',') -eq (($t | ForEach-Object { $_.hash }) -join ',')
Add-Result 'V-01' 'a' 'vehicle.speed == 0 every tick; same for any wheel/driveline speed (regression guard only, R1b m1)' "snapshots $($snaps.Count), nonzero vehicle.speed $vsBad; other vehicle/wheel/driveline signals: $($drv -join ',')$(if (-not $drv) { 'none' }); snapshot-run H equals the trace run H: $hSame" 'exact' (PF ($snaps.Count -eq 10000 -and $vsBad -eq 0 -and $drv.Count -eq 0)) 'out/V01_a_snap' 'Holds by construction (vehicle.static_stub@1); not evidence of decoupling.'
# a2: ignition run, T_start = 0
$ign = @($t | Where-Object { [int]$_.ignition -ne 2 }).Count; $ts = @($t | Where-Object { (D $_.T_start_Nm) -ne 0 }).Count
Add-Result 'V-01' 'a2' 'ignition == run and T_start == 0 every tick' "ticks not run $ign; ticks T_start != 0 $ts" 'exact' (PF ($ign -eq 0 -and $ts -eq 0)) 'out/V01'
# b, d: applied analog
$bBad = @(0..($n - 1) | Where-Object { $s0 = Get-T0 $_; $s0 -ge 0.5 -and $s0 -lt 0.6 -and $p[$_] -ne 1.0 }).Count; $bN = @(0..($n - 1) | Where-Object { $s0 = Get-T0 $_; $s0 -ge 0.5 -and $s0 -lt 0.6 }).Count
$dBad = @(0..($n - 1) | Where-Object { $s0 = Get-T0 $_; $s0 -ge 2.0 -and $s0 -lt 4.0 -and $p[$_] -ne 0.3 }).Count; $dN = @(0..($n - 1) | Where-Object { $s0 = Get-T0 $_; $s0 -ge 2.0 -and $s0 -lt 4.0 }).Count
Add-Result 'V-01' 'b' 'p == 1.0 on every tick in [0.5, 0.6) s' "ticks $bN, wrong $bBad" 'exact' (PF ($bN -eq 100 -and $bBad -eq 0)) 'out/V01'
Add-Result 'V-01' 'd' 'p == 0.3 on every tick in [2.0, 4.0) s' "ticks $dN, wrong $dBad" 'exact' (PF ($dN -eq 2000 -and $dBad -eq 0)) 'out/V01'
# c: response to the tap
$mean0 = ($rpm[0..499] | Measure-Object -Average).Average; $max1 = ($rpm[500..999] | Measure-Object -Maximum).Maximum
Add-Result 'V-01' 'c' 'max RPM in 0.5-1.0 s >= mean RPM in 0-0.5 s + 100' "mean 0-0.5 s $([math]::Round($mean0, 3)); max 0.5-1.0 s $([math]::Round($max1, 1)); rise $([math]::Round($max1 - $mean0, 1))" '100 rpm' (PF ($max1 -ge $mean0 + 100)) 'out/V01'
# e: sign consistency
$Tn = @($t | ForEach-Object { (D $_.T_ind_Nm) - (D $_.T_fric_Nm) - (D $_.T_pump_Nm) - (D $_.T_load_Nm) }); $cl = @($t | ForEach-Object { [int]$_.clamped_substeps })
$elig = 0; $dead = 0; $excl = 0; $eval = 0; $viol = 0
for ($k = 0; $k -lt $n - 1; $k++) {
    $a0 = $Tn[$k]; $a1 = $Tn[$k + 1]
    if ([math]::Abs($a0) -le 0.5 -or [math]::Abs($a1) -le 0.5) { $dead++; continue }
    $elig++
    if ([math]::Sign($a0) -ne [math]::Sign($a1) -or $cl[$k + 1] -gt 0 -or $w[$k + 1] -eq 0) { $excl++; continue }
    $eval++; if ([math]::Sign($w[$k + 1] - $w[$k]) -ne [math]::Sign($a1)) { $viol++ }
}
$frac = if ($elig) { $excl / $elig } else { 1 }
$resE = if ($eval -lt 1000 -or $frac -gt 0.10) { 'INCONCLUSIVE' } else { PF ($viol -eq 0) }
Add-Result 'V-01' 'e' 'sign(omega(k+1)-omega(k)) == sign of net torque at both ends; >= 1,000 evaluated; exclusions <= 10 % of eligible' "evaluated $eval, violations $viol; eligible $elig, excluded $excl ($([math]::Round(100 * $frac, 2)) %); dead band $dead" '0 violations; 1,000; 10 %' $resE 'out/V01'
# f: return to idle; g: limits and finiteness; h: steadiness
$k6 = @(0..($n - 1) | Where-Object { (Get-T0 $_) -ge 0.6 }); $low = @($k6 | Where-Object { $rpm[$_] -lt 0.8 * $Nidle }).Count
Add-Result 'V-01' 'f' '|RPM(10 s) - N_idle| <= 50; RPM >= 0.8 N_idle every tick after 0.6 s' "RPM(10 s) $([math]::Round($rpm[-1], 3)) (N_idle $Nidle); ticks below 0.8 N_idle after 0.6 s $low; min after 0.6 s $([math]::Round((($k6 | ForEach-Object { $rpm[$_] }) | Measure-Object -Minimum).Minimum, 1))" '50 rpm; 0.8 N_idle' (PF ([math]::Abs($rpm[-1] - $Nidle) -le 50 -and $low -eq 0)) 'out/V01'
$nonfin = 0; foreach ($row in $t) { foreach ($pp in $row.PSObject.Properties) { if ($pp.Name -eq 'hash') { continue }; $v = $pp.Value; if ($v -match '(?i)nan|inf') { $nonfin++ } } }
$maxR = ($rpm | Measure-Object -Maximum).Maximum
Add-Result 'V-01' 'g' 'RPM <= 1.01 N_lim; no NaN or Inf in any signal' "max RPM $([math]::Round($maxR, 1)) (1.01 N_lim $(1.01 * $Nlim)); NaN/Inf fields $nonfin" 'as stated' (PF ($maxR -le 1.01 * $Nlim -and $nonfin -eq 0)) 'out/V01'
function Get-Sd($a) { $m = ($a | Measure-Object -Average).Average; [math]::Sqrt((($a | ForEach-Object { ($_ - $m) * ($_ - $m) }) | Measure-Object -Sum).Sum / $a.Count) }
$sd0 = Get-Sd $rpm[0..499]; $sd8 = Get-Sd $rpm[8000..9999]
Add-Result 'V-01' 'h' 'RPM standard deviation <= 25 rpm over 0-0.5 s and 8-10 s' "sd 0-0.5 s $([math]::Round($sd0, 6)); sd 8-10 s $([math]::Round($sd8, 6))" '25 rpm' (PF ($sd0 -le 25 -and $sd8 -le 25)) 'out/V01'
# V-10 [CAL]: FX-DYNO(n): constant_speed at n rpm with accelerator 1 (mode before setpoint), hold 5 s, mean over the last 2 s
foreach ($pt in @(@{ n = 4400; q = 'T'; exp = 392.0 }, @{ n = 6800; q = 'P'; exp = 206000.0 })) {
    $rv = Invoke-B "V10_$($pt.n)" @{ duration_s = 5; inputs = (New-Inputs @(@(0.0, 'in.dyno_mode', 2), @(0.0, 'in.dyno_setpoint', $pt.n), @(0.0, 'in.accelerator_analog', 1.0))) }
    $last = $rv.trace[3000..4999]; $Tm = ($last | ForEach-Object { D $_.T_brake_Nm } | Measure-Object -Average).Average; $Pm = ($last | ForEach-Object { D $_.P_brake_W } | Measure-Object -Average).Average
    $Nm = ($last | ForEach-Object { D $_.rpm } | Measure-Object -Average).Average
    $cons = @($rv.trace | Where-Object { $P = D $_.P_brake_W; [math]::Abs($P - (D $_.T_brake_Nm) * (D $_.omega_rad_s)) -gt 1e-9 * [math]::Abs($P) }).Count
    $val = if ($pt.q -eq 'T') { $Tm } else { $Pm }; $err = ($val - $pt.exp) / $pt.exp
    Add-Result 'V-10' "$($pt.n) [CAL]" "$(if ($pt.q -eq 'T') { 'brake torque 392 N m' } else { 'brake power 206 kW' }) +- 1 % (mean of the last 2 s of 5 s); |P - T w| <= 1e-9 |P| every tick" "mean rpm $([math]::Round($Nm, 3)); T $([math]::Round($Tm, 3)) N m; P $([math]::Round($Pm / 1000, 3)) kW; error $([math]::Round(100 * $err, 3)) %; P-T*w violations $cons" '1 % [INT]; 1e-9' (PF ([math]::Abs($err) -le 0.01 -and $cons -eq 0)) "out/V10_$($pt.n)" 'CALIBRATION, not validation (C2.20 Q4b).'
}
Save-Results 'results_engine.json'
