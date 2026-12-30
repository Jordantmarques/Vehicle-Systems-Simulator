# ENG-001 V-13 dyno mode entry (cases draft 2.9 / ENG-001-V10, C2.18, C2.20; R10v M-1, L-1). validation_engineer. Not production code.
. "$PSScriptRoot\lib1b.ps1"
$Kp = 21.6; $wRef = 2 * [math]::PI * 4400 / 60; $dt = 0.001
function Col($run, $c) { @($run.trace | ForEach-Object { D $_.$c }) }
function Hs($run) { @($run.trace | ForEach-Object { $_.hash }) }
$al = @(0.0, 'in.accelerator_analog', 0.3); $ke = 1000    # mode changes at t = 1.0 s -> tick 1000
# a: setpoint before mode
$A = Invoke-B 'V13_a_A' @{ duration_s = 3; inputs = (New-Inputs @($al, @(1.0, 'in.dyno_setpoint', 100), @(1.0, 'in.dyno_mode', 1))) }
$B = Invoke-B 'V13_a_B' @{ duration_s = 3; inputs = (New-Inputs @($al, @(1.0, 'in.dyno_mode', 1))) }
$C = Invoke-B 'V13_a_C' @{ duration_s = 3; inputs = (New-Inputs @($al, @(1.0, 'in.dyno_mode', 1), @(1.0, 'in.dyno_setpoint', 100))) }
$pre = $B.trace[0]; $preOk = ([int]$pre.dyno_mode -eq 0) -and ((D $pre.T_load_Nm) -eq 0)
Add-Result 'V-13' 'pre' 'FX-IDLE precondition: dyno mode none and T_load 0 on the first trace row' "dyno_mode $($pre.dyno_mode), T_load $($pre.T_load_Nm)" 'exact' $(if ($preOk) { 'PASS' } else { 'INCONCLUSIVE' }) 'out/V13_a_B'
$hA = Hs $A; $hB = Hs $B; $hC = Hs $C; $tlA = Col $A 'T_load_Nm'; $tlB = Col $B 'T_load_Nm'; $tlC = Col $C 'T_load_Nm'
$okA = (($hA -join ',') -eq ($hB -join ',')) -and @($tlA | Where-Object { $_ -ne 0 }).Count -eq 0 -and @($tlB | Where-Object { $_ -ne 0 }).Count -eq 0
$diffC = @(($ke + 1)..($hB.Count - 1) | Where-Object { $hC[$_] -eq $hB[$_] }).Count; $posC = @(($ke + 1)..($tlC.Count - 1) | Where-Object { $tlC[$_] -le 0 }).Count
Add-Result 'V-13' 'a' 'setpoint-then-mode == mode-only in H every tick, T_load 0; control mode-then-setpoint differs from k_e+1, T_load>0' "A==B H: $(($hA -join ',') -eq ($hB -join ',')); nonzero T_load A $(@($tlA|?{$_ -ne 0}).Count), B $(@($tlB|?{$_ -ne 0}).Count); C: ticks with H equal to B after k_e $diffC, ticks T_load<=0 $posC" 'exact' (PF ($okA -and $diffC -eq 0 -and $posC -eq 0)) 'out/V13_a_*'
# b: constant_speed re-entry, I := 0
$k1 = 3000; $kb = $k1 + 1
$Bb = Invoke-B 'V13_b' @{ duration_s = 7; inputs = (New-Inputs @($al, @(0.5, 'in.dyno_mode', 2), @(0.5, 'in.dyno_setpoint', 1500), @(3.0, 'in.dyno_mode', 0), @(3.001, 'in.dyno_mode', 2))) }
$tl = Col $Bb 'T_load_Nm'; $w = Col $Bb 'omega_rad_s'; $rpm = Col $Bb 'rpm'
$exp1 = [math]::Min(600.0, [math]::Max(0.0, $Kp * ($w[$kb] - $w[$kb - 1])))
$hold = @(($kb + 1000)..($kb + 3000) | Where-Object { [math]::Abs($rpm[$_] - $rpm[$kb - 1]) -gt 20 }).Count
$okB = $tl[$kb] -eq 0 -and [math]::Abs($tl[$kb + 1] - $exp1) -le 1e-9 -and $hold -eq 0
Add-Result 'V-13' 'b' 'constant_speed re-entry: T_load(k_e)==0; T_load(k_e+1)=clamp(Kp*dw) within 1e-9; |RPM-RPM(k_e-1)|<=20 over [k_e+1 s, k_e+3 s]' "T_load(k_e) $($tl[$kb]); T_load(k_e+1) $($tl[$kb+1]) vs $exp1; holding torque before switch $($tl[$k1-1]); ticks outside 20 rpm $hold" 'exact; 1e-9 N m; 20 rpm' (PF $okB) 'out/V13_b'
# c: fan default
$Cc = Invoke-B 'V13_c' @{ duration_s = 2; inputs = (New-Inputs @($al, @(1.0, 'in.dyno_mode', 3))) }
$tl = Col $Cc 'T_load_Nm'; $w = Col $Cc 'omega_rad_s'
$devK = (@($ke..($tl.Count - 1) | ForEach-Object { [math]::Abs($tl[$_] * $wRef * $wRef / ($w[$_] * $w[$_]) / 392 - 1) }) | Measure-Object -Maximum).Maximum
$dev = (@($ke..($tl.Count - 1) | ForEach-Object { [math]::Abs($tl[$_] * $wRef * $wRef / ($w[$_ - 1] * $w[$_ - 1]) / 392 - 1) }) | Measure-Object -Maximum).Maximum
Add-Result 'V-13' 'c' 'fan with no setpoint: T_load(k)*w_ref^2/w(k-1)^2 = 392 N m within 1e-9 relative, every tick from k_e (ZOH)' "max relative deviation $dev (informative, d2.8 form with w(k): $devK)" '1e-9 rel' (PF ($dev -le 1e-9)) 'out/V13_c'
# d: constant_torque entry 0, ramp from entry, restart on re-entry
$ks = $ke + 50; $k2 = $ke + 500; $kr = $k2 + 1
$Dd = Invoke-B 'V13_d' @{ duration_s = 3; inputs = (New-Inputs @($al, @(1.0, 'in.dyno_mode', 1), @(1.05, 'in.dyno_setpoint', 40), @(1.5, 'in.dyno_mode', 0), @(1.501, 'in.dyno_mode', 1), @(1.501, 'in.dyno_setpoint', 40))) }
$tl = Col $Dd 'T_load_Nm'; $tolR = 40 * $dt / 0.2 + 1e-9
$devP1 = (@($ks..($k2 - 1) | ForEach-Object { [math]::Abs($tl[$_] - 40 * [math]::Min(1.0, ($_ - $ke + 1) * $dt / 0.2)) }) | Measure-Object -Maximum).Maximum
$devP0 = (@($ks..($k2 - 1) | ForEach-Object { [math]::Abs($tl[$_] - 40 * [math]::Min(1.0, ($_ - $ke) * $dt / 0.2)) }) | Measure-Object -Maximum).Maximum
$z = @($ke..($ks - 1) | Where-Object { $tl[$_] -ne 0 }).Count
$rampBad = @($ks..($k2 - 1) | Where-Object { $r = [math]::Min(1.0, ($_ - $ke + 1) * $dt / 0.2); [math]::Abs($tl[$_] - 40 * $r) -gt $tolR }).Count
$okD = $z -eq 0 -and $rampBad -eq 0 -and $tl[$kr] -le $tolR -and [math]::Abs($tl[$kr + 200] - 40) -le 1e-9
Add-Result 'V-13' 'd' 'constant_torque: T_load 0 before setpoint; then 40*r(k), r = min(1,(k-k_e+1) dt/0.2), within 40 dt/0.2 + 1e-9 N m; re-entry restarts ramp (<= 40 dt/0.2 at k_r) and reaches 40 by k_r+N(0.2 s)' "nonzero before setpoint $z; ramp ticks off by > one tick $rampBad; T_load(k_r) $($tl[$kr]); T_load(k_r+200) $($tl[$kr+200]); max deviation from convention k-k_e+1: $devP1, from k-k_e: $devP0" 'one tick + 1e-9 N m; 1e-9' (PF $okD) 'out/V13_d'
# e: same-mode no-op (C2.20)
$sp = @($al, @(0.5, 'in.dyno_mode', 2), @(0.5, 'in.dyno_setpoint', 1500))
$E0 = Invoke-B 'V13_e_speed_ref' @{ duration_s = 4; inputs = (New-Inputs $sp) }
$E1 = Invoke-B 'V13_e_speed_rep' @{ duration_s = 4; inputs = (New-Inputs ($sp + , @(2.0, 'in.dyno_mode', 2))) }
$tq = @($al, @(1.0, 'in.dyno_mode', 1), @(1.0, 'in.dyno_setpoint', 40))
$E2 = Invoke-B 'V13_e_torque_ref' @{ duration_s = 2; inputs = (New-Inputs $tq) }
$E3 = Invoke-B 'V13_e_torque_rep' @{ duration_s = 2; inputs = (New-Inputs ($tq + , @(1.1, 'in.dyno_mode', 1))) }
$s1 = ((Hs $E0) -join ',') -eq ((Hs $E1) -join ','); $s2 = ((Hs $E2) -join ',') -eq ((Hs $E3) -join ',')
Add-Result 'V-13' 'e' 'repeat of the current dyno_mode is a no-op: H identical every tick to the run without it' "constant_speed repeat identical $s1; constant_torque mid-ramp repeat identical $s2" 'exact' (PF ($s1 -and $s2)) 'out/V13_e_*'
Save-Results 'results_v13.json'
