# ENG-001-E7 | Transient calculator for the idle PI on overrun and ignition off (finding I1b F-1).
# Independent of the implementation: written by vehicle_engineer from engineering/ENG-001_engine_spec.md
# (§4.1-§4.5) and data/BNR34.engine.params.json. Not production code.
# Usage:  pwsh -File ENG-001_idle_overrun.ps1 [-Amin 1.0e-5] [-J 0.20]
# Runs every scenario under rule "rev6" (spec rev 6 §4.4 as written), rule "rev7" (A_min floor plus clamping
# anti-windup, spec rev 7 §4.4) and three ablation variants, and cross-checks rev6 against the I1b build traces.
# Model: dt = 1 ms, 8 classical RK4 substeps on (omega, p_m, p_b),
# omega clamp at each substep end, controllers once per tick from the previous tick's end state (ZOH),
# limiter at tick boundaries, pedal alpha = accelerator fraction. A right-hand-side evaluation with
# p_m < 1 kPa is the plenum_floor fault: the run stops and the fault tick is reported.
param([double]$Amin = 1.0e-5, [double]$J = 0.20)
$src = @'
using System; using System.Collections.Generic;
public class Eng {
  const double g=1.4, R=287.0, Tc=313.0, pamb=101325.0, Vd=2.568e-3, Vm=2.5e-3, Amax=6.0e-3, Q=44.0e6;
  const double dpwg=0.69e5, mref=0.122, floorP=1000.0, rlin=0.98, Tstart=60.0;
  const double A0=1.87e-5, Aimax=1.2e-4, Kp=2.0e-7, Ki=4.0e-7, Ntgt=950.0, Nstall=300.0;
  const double dKp=21.6, dKi=720.0, dTmax=600.0;
  static readonly double sRT=Math.Sqrt(R*Tc), rc=Math.Pow(2/(g+1),g/(g-1));
  static readonly double[] rpmK={600,1500,2500,3500,4400,5500,6800,8000};
  static readonly double[] evK={0.70,0.78,0.84,0.87,0.8743,0.83,0.742,0.66};
  static double PsiIs(double r){ if(r<=rc) r=rc; return Math.Sqrt(2*g/(g-1)*(Math.Pow(r,2/g)-Math.Pow(r,(g+1)/g))); }
  static readonly double PsiL=PsiIs(rlin);
  static double Psi(double r){ return r>=rlin ? PsiL*(1-r)/(1-rlin) : PsiIs(r); }
  static double EtaV(double n){ if(n<=rpmK[0]) return evK[0]; for(int i=1;i<8;i++) if(n<=rpmK[i]){ double f=(n-rpmK[i-1])/(rpmK[i]-rpmK[i-1]); return evK[i-1]+f*(evK[i]-evK[i-1]); } return evK[7]; }
  static double Afr(double a){ return a<=0.7?14.7:(a>=1?12.0:14.7+(a-0.7)/0.3*(12.0-14.7)); }
  static double EtaI(double pm){ double x=Math.Max(0.0,Math.Min(1.0,(pm-30000)/(pamb-30000))); return 0.30+0.06*x; }
  public double J=0.20, Amin=1.0e-5, Band=200; public bool useAmin=true, useAW=true, useBand=true, useIgnReset=true; public string rule="rev7";
  // state
  public double w, pm, pb, I, Idyn, wset; public int ign=2, dmode=0; public bool on=true, cut=false, fault=false; public double alpha=0;
  public double Aidle=A0, Tload=0; public long nTick=0, faultTick=-1;
  static double ToRpm(double ww){ return ww*60/(2*Math.PI); }
  void Rhs(double ww,double p_m,double p_b,double Aeff,double fc,double Ts, out double dw,out double dpm,out double dpb){
    if(p_m<floorP) fault=true;
    double n=Math.Max(ww,0.0)*60/(2*Math.PI), nn=ww*60/(2*Math.PI);
    double ev=EtaV(n); double mcyc=ev*p_m*Vd/(R*Tc); double mcyl=mcyc*Math.Max(ww,0.0)/(4*Math.PI);
    double mthr = p_m<=p_b ? Aeff*p_b/sRT*Psi(p_m/p_b) : -Aeff*p_m/sRT*Psi(p_b/p_m);
    double Tind=EtaI(p_m)*mcyc*Q/(Afr(alpha)*4*Math.PI)*(1-fc);
    double k=nn/1000; double fade=Math.Min(1.0,Math.Max(nn,0.0)/30.0);
    double Tf=fade*(0.97e5+0.15e5*k+0.05e5*k*k)*Vd/(4*Math.PI);
    double Tp=Math.Max(0.0,pamb-p_m)*Vd/(4*Math.PI);
    dw=(Tind-Tf-Tp-Tload+Ts)/J; dpm=R*Tc/Vm*(mthr-mcyl);
    double x=Math.Min(1.0,mcyl/mref); double pbss=pamb+dpwg*Math.Min(1.0,x*x); double tau=1.5-1.1*x; dpb=(pbss-p_b)/tau;
  }
  public void SetDyno(int mode){ if(mode==dmode) return; dmode=mode; if(mode==2){ wset=w; Idyn=0; } }
  public void Tick(){
    double N=ToRpm(w); double dt=1e-3;
    // limiter at tick boundary
    if(N>=8000) cut=true; else if(N<=7850) cut=false;
    double fc=(!on||cut)?1.0:0.0;
    // idle PI (spec §4.4)
    // rev7 = useAmin + useAW + useBand + useIgnReset; rev6 = none of them. Each can be switched for ablation.
    bool low = N<Nstall && (ign==1||ign==2);
    bool active = on && alpha<0.02 && dmode==0 && N>=Nstall && N<Ntgt+500;
    double lo = useAmin?Amin:0.0, Ilo = useAmin?(Amin-A0):-A0, Ihi=Aimax-A0;
    if(useIgnReset && ign==0){ I=0; Aidle=Math.Max(lo,A0); }
    else if(low){ I=0; Aidle=Math.Max(lo,A0); }
    else if(active){ double e=Ntgt-N; double u=A0+Kp*e+I;
      bool satHi=u>=Aimax&&e>0, satLo=u<=lo&&e<0;
      bool hold = (useAW && (satHi||satLo)) || (useBand && N>Ntgt+Band);
      if(!hold) I=Math.Max(Ilo,Math.Min(Ihi,I+Ki*e*dt));
      Aidle=Math.Max(lo,Math.Min(Aimax,A0+Kp*e+I)); }
    else Aidle=Math.Max(lo,Math.Min(Aimax,A0+I));
    // dyno (spec §4.5)
    if(dmode==2){ double e=w-wset; double u=dKp*e+Idyn; Tload=Math.Max(0.0,Math.Min(dTmax,u));
      bool hold=(u>=dTmax&&e>0)||(u<=0&&e<0); if(!hold) Idyn=Math.Max(0.0,Math.Min(dTmax,Idyn+dKi*e*dt)); }
    else Tload=0; if(w<=0) Tload=0;
    double Ts=(ign==1&&N<400)?Tstart:0.0;
    double Aeff=alpha*Amax+Aidle; double h=dt/8;
    for(int s=0;s<8;s++){
      double a1,b1,c1,a2,b2,c2,a3,b3,c3,a4,b4,c4;
      Rhs(w,pm,pb,Aeff,fc,Ts,out a1,out b1,out c1);
      Rhs(w+h/2*a1,pm+h/2*b1,pb+h/2*c1,Aeff,fc,Ts,out a2,out b2,out c2);
      Rhs(w+h/2*a2,pm+h/2*b2,pb+h/2*c2,Aeff,fc,Ts,out a3,out b3,out c3);
      Rhs(w+h*a3,pm+h*b3,pb+h*c3,Aeff,fc,Ts,out a4,out b4,out c4);
      if(fault){ faultTick=nTick+1; return; }
      w+=h/6*(a1+2*a2+2*a3+a4); pm+=h/6*(b1+2*b2+2*b3+b4); pb+=h/6*(c1+2*c2+2*c3+c4);
      if(w<0) w=0;
    }
    nTick++;
  }
  public double Rpm(){ return ToRpm(w); }
}
'@
Add-Type -TypeDefinition $src -Language CSharp
$inv = [Globalization.CultureInfo]::InvariantCulture
function F([double]$x, [int]$d) { $x.ToString("F$d", $inv) }


# Rules: flag sets @(A_min floor, clamping anti-windup, band hold above N_target + Band, I := 0 at ignition off)
$Rules = [ordered]@{
  'rev6'          = @($false, $false, $false, $false)
  'Amin only'     = @($true,  $false, $false, $false)
  'AW only'       = @($false, $true,  $false, $false)
  'rev7'          = @($true,  $true,  $false, $false)
  'rev7+band+ign0' = @($true, $true,  $true,  $true)
}
function Set-Rule($e, [string]$r) { $f = $Rules[$r]; $e.useAmin = $f[0]; $e.useAW = $f[1]; $e.useBand = $f[2]; $e.useIgnReset = $f[3]; $e.rule = $r }

# idle_warm: engine_off + 1.5 s start, then run, 21.5 s in all (spec §4.6). Generated per rule.
function New-Idle([string]$r, [double]$am) {
  $e = [Eng]::new(); $e.J = $J; $e.Amin = $am; Set-Rule $e $r
  $e.w = 0; $e.pm = 101325; $e.pb = 101325; $e.I = 0; $e.ign = 1; $e.on = $true
  $peak = 0.0; $hb = $null
  for ($k = 0; $k -lt 21500; $k++) { if ($k -eq 1500) { $e.ign = 2 }; $n0 = $e.Rpm(); $e.Tick(); if ($e.Rpm() -gt $peak) { $peak = $e.Rpm() }
    if ($null -eq $hb -and $n0 -ge 300) { $hb = "hand-back tick $($k + 1) (start-of-tick N $(F $n0 1) rpm): I_idle $($e.I.ToString("0.000e0",$inv)) m2, A_idle $($e.Aidle.ToString("0.000e0",$inv)) m2" } }
  @{ e = $e; peak = $peak; hb = $hb }
}
function Copy-Eng($s) { $e = [Eng]::new(); foreach ($p in 'J','Amin','Band','useAmin','useAW','useBand','useIgnReset','rule','w','pm','pb','I','Idyn','wset','ign','dmode','on','cut','alpha','Aidle') { $e.$p = $s.$p }; $e }

# scenario: list of @(t_s, action, value); actions alpha | dyno (mode, setpoint rpm) | ign. Times are tick starts.
function Run-Case([string]$name, $idle, $acts, [double]$tend, $trace) {
  $e = Copy-Eng $idle
  $minPm = 1e9; $minPmN = 0; $minPmT = 0; $minN = 1e9; $minNT = 0; $minA = 1e9; $settle = $null; $last = $null
  $nT = [int]($tend * 1000)
  for ($k = 0; $k -lt $nT; $k++) {
    $t = $k / 1000.0
    foreach ($a in $acts) { if ([math]::Abs($a[0] - $t) -lt 1e-9) {
      switch ($a[1]) { 'alpha' { $e.alpha = $a[2] } 'ign' { $e.ign = $a[2]; if ($a[2] -eq 0) { $e.on = $false } elseif ($a[2] -eq 1) { $e.on = $true } }
        'dyno' { $e.SetDyno($a[2]); if ($a[2] -eq 2) { $e.wset = $a[3] * 2 * [math]::PI / 60 } } } } }
    $e.Tick()
    if ($e.fault) { break }
    $N = $e.Rpm(); $tt = ($k + 1) / 1000.0
    if ($null -ne $trace) { $trace.Add([pscustomobject]@{ tick = $k + 1; rpm = $N; pm = $e.pm; A = $e.Aidle }) }
    if ($e.pm -lt $minPm) { $minPm = $e.pm; $minPmN = $N; $minPmT = $tt }
    if ($e.on -and $N -lt $minN -and $tt -gt 0.5 -and $N -gt 1) { $minN = $N; $minNT = $tt }
    if ($e.Aidle -lt $minA) { $minA = $e.Aidle }
    if ([math]::Abs($N - 950) -le 50) { if ($null -eq $settle) { $settle = $tt } } else { $settle = $null }
  }
  [pscustomobject]@{
    rule = $e.rule; case = $name
    fault = $(if ($e.fault) { "plenum_floor tick $($e.faultTick)" } else { 'none' })
    min_pm_kPa = F ($minPm / 1000) 2; at_rpm = F $minPmN 0; at_s = F $minPmT 3
    min_rpm_on = $(if ($minN -lt 1e9) { F $minN 0 } else { '-' }); at_s2 = F $minNT 3
    min_A_m2 = $minA.ToString('0.00e0', $inv)
    end_rpm = F $e.Rpm() 1; end_pm_kPa = F ($e.pm / 1000) 2
    in950_from_s = $(if ($null -ne $settle -and $e.on) { F $settle 3 } else { '-' })
  }
}
$Cases = @(
  @('F1', @(@(0.5,'dyno',2,3000), @(0.5,'alpha',0.6), @(2.5,'alpha',0.0), @(3.0,'dyno',0), @(4.0,'ign',0)), 12.0),
  @('F1-noOff', @(@(0.5,'dyno',2,3000), @(0.5,'alpha',0.6), @(2.5,'alpha',0.0), @(3.0,'dyno',0)), 10.0),
  @('D1', @(@(0.5,'alpha',1.0), @(0.6,'alpha',0.0)), 6.0),
  @('D2', @(@(0.5,'alpha',0.3), @(2.5,'alpha',0.0)), 8.0),
  @('D3', @(@(0.5,'alpha',1.0), @(3.5,'alpha',0.0)), 10.0),
  @('D3-off', @(@(0.5,'alpha',1.0), @(3.5,'alpha',0.0), @(4.0,'ign',0)), 12.0),
  @('D5', @(@(0.5,'dyno',2,3000), @(0.5,'alpha',0.3), @(2.5,'alpha',0.0), @(2.5,'dyno',0), @(2.5,'ign',0)), 12.0),
  @('idle-off', @(@(0.5,'ign',0)), 6.0)
)

"ENG-001_idle_overrun.ps1 | A_min = $($Amin.ToString('0.00e0',$inv)) m2 (rev7), variant band hold above N_target + 200 rpm, J = $J kg m2"
"Rules: rev6 = spec rev 6 section 4.4 as written. rev7 = spec rev 7 section 4.4: A_min floor + clamping anti-windup. 'Amin only' and 'AW only' are its two parts alone."
"       rev7+band+ign0 adds two rules considered and not adopted: no integration above N_target + 200 rpm, and I := 0 at ignition off."
""
"== idle_warm per rule (engine_off, 1.5 s start, then run; 21.5 s) =="
$Idle = @{}
foreach ($r in $Rules.Keys) {
  $id = New-Idle $r $Amin; $i = $id.e; $Idle[$r] = $i
  "{0,-10} peak {1} rpm | N {2} rpm, p_m {3} kPa, p_b {4} kPa, I_idle {5} m2, A_idle {6} m2" -f $r, (F $id.peak 1), (F $i.Rpm() 3), (F ($i.pm/1000) 3), (F ($i.pb/1000) 3), $i.I.ToString('0.000e0',$inv), $i.Aidle.ToString('0.000e0',$inv)
  "{0,-10} {1}" -f "", $id.hb
}
""
"== scenarios (min_rpm_on: lowest speed while engine_on after 0.5 s; in950_from_s: time from which rpm stays within 950 +- 50) =="
"Cases (all from idle_warm; times are tick starts; a = accelerator = alpha; cs = dyno constant_speed):"
"  F1       I1b F-1 reproduction: cs 3000 rpm + a 0.6 at 0.5 s, a 0 at 2.5 s, dyno none at 3.0 s, ignition off at 4.0 s"
"  F1-noOff the same without ignition off (overrun into idle)"
"  D1       a 1 for 100 ms at 0.5 s;  D2  a 0.3 for 2 s at 0.5 s;  D3  a 1 from 0.5 to 3.5 s (limiter), then release"
"  D3-off   D3, then ignition off at 4.0 s"
"  D5       ignition off at 3,000 rpm: cs 3000 + a 0.3 at 0.5 s; at 2.5 s a 0, dyno none, ignition off"
"  idle-off ignition off at idle (0.5 s)"
$res = @()
foreach ($c in $Cases) { foreach ($r in $Rules.Keys) {
  $res += Run-Case $c[0] $Idle[$r] $c[1] $c[2] $null } }
$res | ConvertTo-Csv -NoTypeInformation

# Cross-check against the I1b build traces (vss-build, frozen build/i1b-clean), rule rev6, tick by tick.
# The probe scenarios: D1_tap.json (tap at t = 0 for 0.1 s, 5 s) and F1_repro.json (as the F-1 case above).
function Compare-Trace([string]$file, [string]$label, $acts, [double]$tend) {
  $tf = Join-Path $PSScriptRoot ("..\..\build\i1b\probe\" + $file)
  if (-not (Test-Path $tf)) { return "== cross-check $label skipped: build/i1b/probe/$file not found ==" }
  $tr = [Collections.Generic.List[object]]::new(); $o = Run-Case $label $Idle["rev6"] $acts $tend $tr
  $bt = Import-Csv $tf; $dN = 0.0; $dP = 0.0; $dA = 0.0; $n = [math]::Min($bt.Count, $tr.Count)
  for ($q = 0; $q -lt $n; $q++) { $dN = [math]::Max($dN, [math]::Abs([double]$bt[$q].rpm - $tr[$q].rpm)); $dP = [math]::Max($dP, [math]::Abs([double]$bt[$q].p_m_Pa - $tr[$q].pm)); $dA = [math]::Max($dA, [math]::Abs([double]$bt[$q].A_idle_m2 - $tr[$q].A)) }
  "== cross-check rev6 $label vs build/i1b/probe/${file}: build $($bt.Count) ticks, calculator $($tr.Count) ticks (fault: $($o.fault)); over $n ticks max |d rpm| = $(F $dN 4), max |d p_m| = $(F $dP 2) Pa, max |d A_idle| = $($dA.ToString(""0.00e0"",$inv)) m2 =="
}
Compare-Trace "F1_trace_D1_tap.csv" "D1 probe" @(@(0.0,"alpha",1.0), @(0.1,"alpha",0.0)) 5.0
Compare-Trace "F1_trace_F1_repro.csv" "F-1 repro" $Cases[0][1] 6.0
# A_min sizing sweep (rev7 rule): worst plenum pressure over the overrun cases, and idle settling
""
"== A_min sweep, rule rev7 =="
$sw = @()
foreach ($am in 0.4e-5, 0.6e-5, 0.8e-5, 1.0e-5, 1.2e-5, 1.4e-5) {
  $i = (New-Idle 'rev7' $am).e
  $worst = 1e9; $worstCase = ''; $slow = 0.0; $faults = 0; $under = 1e9
  foreach ($c in $Cases[0..4]) { $o = Run-Case $c[0] $i $c[1] $c[2] $null
    if ($o.fault -ne 'none') { $faults++ }
    if ([double]$o.min_pm_kPa -lt $worst) { $worst = [double]$o.min_pm_kPa; $worstCase = $c[0] }
    if ($c[0] -ne 'F1' -and $o.min_rpm_on -ne '-') { $under = [math]::Min($under, [double]$o.min_rpm_on) }
    if ($o.in950_from_s -ne '-' -and $c[0] -ne 'F1') { $slow = [math]::Max($slow, [double]$o.in950_from_s) } }
  $sw += [pscustomobject]@{ A_min_m2 = $am.ToString('0.0e0',$inv); A_min_over_A0 = F ($am/1.87e-5) 2; idle_rpm = F $i.Rpm() 2; idle_pm_kPa = F ($i.pm/1000) 2; worst_min_pm_kPa = F $worst 2; worst_case = $worstCase; faults = $faults; lowest_rpm_on = F $under 0; latest_in950_s = F $slow 3 }
}
$sw | ConvertTo-Csv -NoTypeInformation
