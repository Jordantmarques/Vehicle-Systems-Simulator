# ENG-001-E2 | Steady-state and plenum-Jacobian calculator for the mean-value model in
# engineering/ENG-001_engine_spec.md rev 2 (§4). Independent of the implementation: written by
# vehicle_engineer to check calibration residuals and stiffness. Not production code.
# Usage:  pwsh -File ENG-001_steady_state.ps1 [-Tune] [-rlin 0.98] [-ev4400 x] [-ev6800 y]
#   -Tune       re-fits eta_v at 4,400 and 6,800 rpm so steady WOT brake torque hits the N1 anchors
#   -rlin       start of the linear (regularised) band of the flow function; 0.9999999 ~ unregularised
# Output columns: lam_thr, lam_cyl = throttle and cylinder terms of d(dp_m/dt)/dp_m [1/s];
#   lam_unreg = same point evaluated with the unregularised flow-function slope; tau_ms = -1000/lam.
# Steady boost uses the lag model's steady value (§4.2); idle bypass area is solved for zero net torque at 950 rpm.
# Note: PowerShell [math]::Min/Max need double literals (1.0, 0.0) or they pick the integer overload.
param([double]$ev4400 = 0.881, [double]$ev6800 = 0.746, [switch]$Tune, [double]$rlin = 0.98)
$g = 1.4; $R = 287.0; $Tc = 313.0; $pamb = 101325.0; $Vd = 2.568e-3; $Vm = 2.5e-3
$Amax = 6.0e-3; $Q = 44.0e6; $dpwg = 0.69e5; $mref = 0.122
$sRT = [math]::Sqrt($R*$Tc)
$rc = [math]::Pow(2/($g+1), $g/($g-1))
function PsiIs([double]$r){ if ($r -le $rc) { $r = $rc }; [math]::Sqrt(2*$g/($g-1)*([math]::Pow($r,2/$g)-[math]::Pow($r,($g+1)/$g))) }
$PsiL = PsiIs $rlin
function Psi([double]$r){ if ($r -ge $rlin) { return $PsiL*(1-$r)/(1-$rlin) }; PsiIs $r }
function dPsi([double]$r){ # dPsi/dr (regularised)
  if ($r -ge $rlin) { return -$PsiL/(1-$rlin) }; if ($r -le $rc) { return 0.0 }
  $h=1e-7; ((PsiIs ($r+$h)) - (PsiIs ($r-$h)))/(2*$h) }
function dPsiRaw([double]$r){ if ($r -le $rc) { return 0.0 }; $h=[math]::Min(1e-7,(1-$r)/10); ((PsiIs ($r+$h)) - (PsiIs ($r-$h)))/(2*$h) }
$rpmK = @(600,1500,2500,3500,4400,5500,6800,8000)
function EtaV([double]$n){ $e=@(0.70,0.78,0.84,0.87,$script:ev4400,0.83,$script:ev6800,0.66)
  if ($n -le $rpmK[0]) {return $e[0]}; for($i=1;$i -lt 8;$i++){ if ($n -le $rpmK[$i]) { $f=($n-$rpmK[$i-1])/($rpmK[$i]-$rpmK[$i-1]); return $e[$i-1]+$f*($e[$i]-$e[$i-1]) } }; $e[7] }
function Fmep([double]$n){ $k=$n/1000; 0.97e5+0.15e5*$k+0.05e5*$k*$k }
function Afr([double]$a){ if ($a -le 0.7){14.7} elseif ($a -ge 1){12.0} else {14.7+($a-0.7)/0.3*(12.0-14.7)} }
function EtaI([double]$pm){ $x=[math]::Max(0.0,[math]::Min(1.0,($pm-30000)/($pamb-30000))); 0.30+0.06*$x }
function Mcyl([double]$pm,[double]$n){ (EtaV $n)*$pm*$Vd*$n/(120*$R*$Tc) }
function Mthr([double]$A,[double]$pb,[double]$pm){ if ($pm -le $pb) { $A*$pb/$sRT*(Psi ($pm/$pb)) } else { -$A*$pm/$sRT*(Psi ($pb/$pm)) } }
function Tind([double]$pm,[double]$n,[double]$a){ $mcyc=(EtaV $n)*$pm*$Vd/($R*$Tc); (EtaI $pm)*$mcyc*$Q/((Afr $a)*4*[math]::PI) }
function Tfric([double]$n){ (Fmep $n)*$Vd/(4*[math]::PI) }
function Tpump([double]$pm){ [math]::Max(0.0,$pamb-$pm)*$Vd/(4*[math]::PI) }
function SolvePm([double]$A,[double]$pb,[double]$n){ $lo=1000.0; $hi=$pb
  for($i=0;$i -lt 200;$i++){ $m=($lo+$hi)/2; if ((Mthr $A $pb $m) - (Mcyl $m $n) -gt 0) {$lo=$m} else {$hi=$m} }; ($lo+$hi)/2 }
function Steady([double]$A,[double]$n){ $pb=$pamb; for($it=0;$it -lt 200;$it++){ $pm=SolvePm $A $pb $n; $mc=Mcyl $pm $n; $pb2=$pamb+$dpwg*[math]::Min(1.0,[math]::Pow($mc/$mref,2)); if([math]::Abs($pb2-$pb) -lt 1e-6){break}; $pb=$pb2 }; @{pm=$pm;pb=$pb;mc=$mc} }
function Lam([double]$A,[double]$pb,[double]$pm,[double]$n,[switch]$raw){ $r=$pm/$pb; $d= if($raw){dPsiRaw $r}else{dPsi $r}
  $lt=$sRT*$A/$Vm*$d; $lc=-(EtaV $n)*$Vd*$n/(120*$Vm); @{lt=$lt;lc=$lc;l=$lt+$lc} }
function Point([string]$name,[double]$A,[double]$n,[double]$al){ $s=Steady $A $n; $tb=(Tind $s.pm $n $al)-(Tfric $n)-(Tpump $s.pm)
  $L=Lam $A $s.pb $s.pm $n; $Lr=Lam $A $s.pb $s.pm $n -raw
  [pscustomobject]@{case=$name;rpm=$n;alpha=$al;A_m2=$A;pb_kPa=[math]::Round($s.pb/1000,2);pm_kPa=[math]::Round($s.pm/1000,3);r=[math]::Round($s.pm/$s.pb,5);mdot=[math]::Round($s.mc,4);Tbrake=[math]::Round($tb,2);lam_thr=[math]::Round($L.lt,1);lam_cyl=[math]::Round($L.lc,1);lam=[math]::Round($L.l,1);lam_unreg=[math]::Round($Lr.l,1);tau_ms=[math]::Round(-1000/$L.l,4)} }
if ($Tune) {
  foreach ($pt in @(@(4400,392.0,'ev4400'),@(6800,(206000/(6800*2*[math]::PI/60)),'ev6800'))) {
    $lo=0.6;$hi=1.0; for($i=0;$i -lt 60;$i++){ $m=($lo+$hi)/2; Set-Variable -Scope script -Name $pt[2] -Value $m; $s=Steady $Amax $pt[0]; $tb=(Tind $s.pm $pt[0] 1)-(Tfric $pt[0])-(Tpump $s.pm); if($tb -lt $pt[1]){$lo=$m}else{$hi=$m} }
    Set-Variable -Scope script -Name $pt[2] -Value ([math]::Round(($lo+$hi)/2,4)) }
  "tuned ev4400=$ev4400 ev6800=$ev6800"
}
"rlin=$rlin Psi(rlin)=$PsiL slope=$($PsiL/(1-$rlin)) rc=$rc"
$res=@()
# idle: find bypass area giving zero net torque at 950 rpm (alpha=0)
$lo=1e-6;$hi=5e-4; for($i=0;$i -lt 80;$i++){ $m=($lo+$hi)/2; $s=Steady $m 950; $tb=(Tind $s.pm 950 0)-(Tfric 950)-(Tpump $s.pm); if($tb -lt 0){$lo=$m}else{$hi=$m} }
$Aidle=($lo+$hi)/2; "idle bypass area for zero net torque at 950 rpm = $Aidle m2"
$res += Point 'idle' $Aidle 950 0
$res += Point 'part load a=0.10' (0.10*$Amax+$Aidle) 3000 0.10
$res += Point 'part load a=0.03' (0.03*$Amax+$Aidle) 3000 0.03
$res += Point 'part load a=0.30' (0.30*$Amax+$Aidle) 3000 0.30
$res += Point 'part load a=0.10' (0.10*$Amax+$Aidle) 1500 0.10
foreach($n in 4400,6800,7999){ $res += Point 'WOT' ($Amax+$Aidle) $n 1 }
$res | Select-Object case,rpm,alpha,A_m2,pb_kPa,pm_kPa,r,mdot,Tbrake,lam_thr,lam_cyl,lam,lam_unreg,tau_ms | ConvertTo-Csv -NoTypeInformation
$t44=392.0; $t68=206000/(6800*2*[math]::PI/60)
$w=$res | Where-Object {$_.case -eq 'WOT'}
"residual 4400: $([math]::Round(100*($w[0].Tbrake-$t44)/$t44,3)) %   residual 6800: $([math]::Round(100*($w[1].Tbrake-$t68)/$t68,3)) %   (target 6800 = $([math]::Round($t68,3)) N m)"
