# ENG-001 dyno constant_speed PI: gain sizing and anti-windup check (vehicle_engineer, independent of the implementation)
# Plant: J dω/dt = T_e(N) − T_fric(N) − T_load. T_e is a constant WOT torque per run (no boost lag: worst case for overshoot,
# because the engine arrives at the setpoint with the largest acceleration). Controller: discrete PI at dt = 1 ms, ZOH,
# reading ω at the end of the previous tick (spec §4.5 rev 3). Plant integrated with 8 RK4 substeps per tick.
# Run: pwsh -File engineering/calc/ENG-001_dyno_pi.ps1   (optional: -Kp 21.6 -Ki 720 -J 0.20 -NoAW)
param([double]$Kp = 21.6, [double]$Ki = 720.0, [double]$J = 0.20, [switch]$NoAW)
$dt = 0.001; $nsub = 8; $Tmax = 600.0
$c0 = 0.97e5; $c1 = 0.15e5; $c2 = 0.05e5; $Vd = 2.568e-3   # FMEP coefficients in Pa (params record), N_k = N/1000
function Tfric([double]$w) { $N = $w*60.0/(2.0*[math]::PI); $Nk = $N/1000.0; $fade = [math]::Min(1.0, [math]::Max($N, 0.0)/30.0); return $fade*($c0 + $c1*$Nk + $c2*$Nk*$Nk)*$Vd/(4.0*[math]::PI) }
function Run([double]$Nset, [double]$Te) {
  $wset = $Nset*2.0*[math]::PI/60.0; $w = 950.0*2.0*[math]::PI/60.0; $I = 0.0
  $peak = 0.0; $tSettle = -1.0; $zeroHeld = 0; $maxI = 0.0; $minI = 0.0
  for ($k = 0; $k -lt 5000; $k++) {
    $e = $w - $wset; $u = $Kp*$e + $I; $T = [math]::Min($Tmax, [math]::Max(0.0, $u))
    if ($NoAW) { $I = $I + $Ki*$e*$dt }
    else {
      $sat = (($u -ge $Tmax) -and ($e -gt 0.0)) -or (($u -le 0.0) -and ($e -lt 0.0))
      if (-not $sat) { $I = [math]::Min($Tmax, [math]::Max(0.0, $I + $Ki*$e*$dt)) }
    }
    $maxI = [math]::Max($maxI, $I); $minI = [math]::Min($minI, $I)
    $h = $dt/$nsub
    for ($s = 0; $s -lt $nsub; $s++) {
      $k1 = ($Te - (Tfric $w) - $T)/$J; $k2 = ($Te - (Tfric ($w+0.5*$h*$k1)) - $T)/$J
      $k3 = ($Te - (Tfric ($w+0.5*$h*$k2)) - $T)/$J; $k4 = ($Te - (Tfric ($w+$h*$k3)) - $T)/$J
      $w = $w + $h*($k1 + 2.0*$k2 + 2.0*$k3 + $k4)/6.0
    }
    $N = $w*60.0/(2.0*[math]::PI); $peak = [math]::Max($peak, $N - $Nset)
    if ([math]::Abs($N - $Nset) -le 20.0) { if ($tSettle -lt 0) { $tSettle = ($k+1)*$dt } } else { $tSettle = -1.0 }
    if ($N -gt 9000.0) { return "{0,6} rpm  Te {1,5} N·m  GUARD 9000 rpm tripped at t = {2:F3} s" -f $Nset, $Te, (($k+1)*$dt) }
  }
  $Nend = $w*60.0/(2.0*[math]::PI)
  return "{0,6} rpm  Te {1,5} N·m  overshoot {2,7:F1} rpm  settled(±20 rpm, stays) {3}  N(5 s) {4,8:F2}  I range [{5:F1}, {6:F1}] N·m" -f $Nset, $Te, $peak, ($(if ($tSettle -ge 0) { "{0:F3} s" -f $tSettle } else { "no" })), $Nend, $minI, $maxI
}
"Dyno PI: Kp = $Kp N·m/(rad/s), Ki = $Ki N·m/(rad/s·s), Tmax = $Tmax N·m, anti-windup = $(-not $NoAW)"
"Linear closed loop (J s² + Kp s + Ki): ωn = {0:F1} rad/s, ζ = {1:F3}; discrete P pole 1 − Kp·dt/J = {2:F3}" -f ([math]::Sqrt($Ki/$J)), ($Kp/(2.0*[math]::Sqrt($Ki*$J))), (1.0 - $Kp*$dt/$J)
foreach ($c in @(@(4400, 392.0), @(6800, 289.3), @(8000, 260.0), @(4400, 450.0), @(3000, 250.0))) { Run $c[0] $c[1] }

# Rev 4 (R3b E-low-1): setpoint step after settling. The engine runs at N1 for 3 s, then N_set steps to N2 and runs 3 s more.
# Keep = bumpless (I carried across the setpoint change, spec rev 4); Reset = I := 0 on the change (rev 3 rule, for comparison).
# Overshoot is the largest excursion past N2 in the direction of travel; for a down step, an undershoot below N2.
function Step([double]$N1, [double]$N2, [double]$Te, [bool]$reset) {
  $w1 = $N1*2.0*[math]::PI/60.0; $w2 = $N2*2.0*[math]::PI/60.0; $w = 950.0*2.0*[math]::PI/60.0; $I = 0.0; $wset = $w1
  $peak = 0.0; $tSettle = -1.0; $maxI = 0.0; $minI = 0.0; $Ipre = 0.0; $h = $dt/$nsub; $up = ($N2 -gt $N1)
  for ($k = 0; $k -lt 6000; $k++) {
    if ($k -eq 3000) { $Ipre = $I; $wset = $w2; if ($reset) { $I = 0.0 } }
    $e = $w - $wset; $u = $Kp*$e + $I; $T = [math]::Min($Tmax, [math]::Max(0.0, $u))
    $sat = (($u -ge $Tmax) -and ($e -gt 0.0)) -or (($u -le 0.0) -and ($e -lt 0.0))
    if (-not $sat) { $I = [math]::Min($Tmax, [math]::Max(0.0, $I + $Ki*$e*$dt)) }
    if ($k -ge 3000) { $maxI = [math]::Max($maxI, $I) ; $minI = [math]::Min($minI, $I) }
    for ($s = 0; $s -lt $nsub; $s++) {
      $k1 = ($Te - (Tfric $w) - $T)/$J; $k2 = ($Te - (Tfric ($w+0.5*$h*$k1)) - $T)/$J
      $k3 = ($Te - (Tfric ($w+0.5*$h*$k2)) - $T)/$J; $k4 = ($Te - (Tfric ($w+$h*$k3)) - $T)/$J
      $w = $w + $h*($k1 + 2.0*$k2 + 2.0*$k3 + $k4)/6.0
    }
    if ($k -ge 3000) {
      $N = $w*60.0/(2.0*[math]::PI); $d = $(if ($up) { $N - $N2 } else { $N2 - $N }); $peak = [math]::Max($peak, $d)
      if ([math]::Abs($N - $N2) -le 20.0) { if ($tSettle -lt 0) { $tSettle = ($k+1-3000)*$dt } } else { $tSettle = -1.0 }
      if ($N -gt 9000.0) { return "{0,5} -> {1,5} rpm  {2}  GUARD tripped" -f $N1, $N2, $(if ($reset) {"reset"} else {"keep "}) }
    }
  }
  return "{0,5} -> {1,5} rpm  Te {2,5} N·m  {3}  I before step {4,6:F1}  past-setpoint {5,6:F1} rpm  settled {6}  I range after [{7:F1}, {8:F1}]" -f $N1, $N2, $Te, $(if ($reset) {"reset"} else {"keep "}), $Ipre, $peak, $(if ($tSettle -ge 0) { "{0:F3} s" -f $tSettle } else { "no" }), $minI, $maxI
}
""
"Setpoint steps after 3 s at N1 (anti-windup on):"
foreach ($c in @(@(4400, 6800, 289.3), @(6800, 4400, 289.3), @(4400, 8000, 260.0), @(8000, 4400, 260.0), @(3000, 4400, 392.0))) { Step $c[0] $c[1] $c[2] $false; Step $c[0] $c[1] $c[2] $true }
