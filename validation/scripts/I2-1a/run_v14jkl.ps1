# V-14 j-l (I2-1a: C2.26 load-time state check, hook 18, I1 regression part 1) on a snapshot of ENG-001-I2-1a.
# Plan: validation/ENG-001_I2-1a_validation_plan.md draft 2. Writes validation/runs/$env:VSS_VRUN (refuses if it exists).
# Rev 2 (run ENG-001-I2-1a-2): fixes three script bugs found in run -1 (j3/j5 calls bound '' to -scen by position; .NET 'E' exponent vs %.17g 'e'; run.json package hash path).
# Usage (repo root): $env:VSS_SRC='build\vi2a-src'; $env:VSS_VRUN='ENG-001-I2-1a-1'; pwsh -File validation/scripts/I2-1a/run_v14jkl.ps1
$ErrorActionPreference = 'Stop'
$Root = (Resolve-Path "$PSScriptRoot\..\..\..").Path; Set-Location $Root
$Src = $env:VSS_SRC; $Run = "validation\runs\$env:VSS_VRUN"
if (-not $Src -or -not $env:VSS_VRUN) { throw 'set VSS_SRC and VSS_VRUN' }
if (Test-Path $Run) { throw "run folder exists: $Run" }
$On = "$Src\bld\on\cli\vss_cli.exe"; $Off = "$Src\bld\off\cli\vss_cli.exe"
$Pkg = "$Src\packages\bnr34_vspec2_2000"; $PPkg = "$Src\core\tests\packages\prescribed"
New-Item -ItemType Directory -Force "$Run\inputs\states", "$Run\inputs\scen", "$Run\out", "$Run\scripts" | Out-Null
Copy-Item $PSCommandPath "$Run\scripts\"
Copy-Item 'validation\ENG-001_I2-1a_validation_plan.md' "$Run\inputs\"
$enc = [Text.UTF8Encoding]::new($false)
function Write-LF([string]$p, [string]$t) { [IO.File]::WriteAllText((Join-Path $Root $p), $t.Replace("`r`n", "`n"), $enc) }
function G17([double]$v) { if ($v -eq 0 -and [double]::IsNegative($v)) { return '-0.0' }; $v.ToString('G17', [Globalization.CultureInfo]::InvariantCulture).Replace('E', 'e') }   # %.17g style exponent
function Bits([double]$v) { [BitConverter]::DoubleToInt64Bits($v) }

# --- state editing: pretty-printed state files, one field per line; "sec.field" edits a field inside a section
$Base = [IO.File]::ReadAllText("$Root\$Pkg\states\idle_warm.json")
$PBase = [IO.File]::ReadAllText("$Root\$PPkg\states\prescribed.json")
function Set-Field([string]$txt, [string]$path, [string]$val) {
    $sec, $f = if ($path.Contains('.')) { $path.Split('.') } else { $null, $path }
    $lines = $txt.Split("`n"); $start = 0
    if ($sec) { $start = [Array]::FindIndex($lines, [Predicate[string]] { param($l) $l -match ('^\s*"' + $sec + '": \{') }); if ($start -lt 0) { throw "no section $sec" } }
    for ($i = $start; $i -lt $lines.Count; $i++) {
        if ($lines[$i] -match ('^(\s*"' + $f + '": )([^,]*)(,?)$')) { $lines[$i] = $Matches[1] + $val + $Matches[3]; return ($lines -join "`n") }
        if ($sec -and $i -gt $start -and $lines[$i] -match '^\s*\}') { break }
    }
    throw "no field $path"
}
function Set-Inline([string]$txt, [string]$f, [string]$val) {   # prescribed.json keeps top-level fields on one line each
    $m = [regex]::Matches($txt, '(?m)^(\s*"' + $f + '": )([^,\n]*)(,?)$'); if ($m.Count -ne 1) { throw "inline $f x$($m.Count)" }
    $txt.Remove($m[0].Index, $m[0].Length).Insert($m[0].Index, $m[0].Groups[1].Value + $val + $m[0].Groups[3].Value)
}
function New-State([string]$name, [string]$txt) { $p = "$Run\inputs\states\$name.json"; Write-LF $p $txt; $p.Replace('\', '/') }

# --- limits (oracle: data/ and the ADR, binary64)
$P = (Get-Content "$Pkg\..\..\data\BNR34.engine.params.json" -Raw | ConvertFrom-Json).parameters
function Par([string]$id) { [double](($P | Where-Object id -eq $id).value) }
$Wmax = 2 * [math]::PI * 9000 / 60; $Pf = Par 'plenum_pressure_floor'
$A0 = Par 'idle_bypass_area_base'; $Amin = Par 'idle_bypass_area_min'; $Amax = Par 'idle_bypass_area_max'
$Ilo = $Amin - $A0; $Ihi = $Amax - $A0

# --- scenario: 10 ticks, no inputs; package given on the command line
Write-LF "$Run\inputs\scen\ticks10.json" '{ "package": "../../../../../build/vi2a-src/packages/bnr34_vspec2_2000", "initial_state": "idle_warm", "dt": 0.001, "seed": 0, "ticks": 10, "inputs": [] }'
Write-LF "$Run\inputs\scen\p_ticks10.json" '{ "package": "../../../../../build/vi2a-src/core/tests/packages/prescribed", "initial_state": "prescribed", "dt": 0.001, "seed": 0, "ticks": 10, "inputs": [] }'
Write-LF "$Run\inputs\scen\m1_build.json" '{ "package": "../../../../../build/vi2a-src/packages/bnr34_vspec2_2000", "initial_state": "idle_warm", "dt": 0.001, "seed": 0, "ticks": 400, "inputs": [ { "tick": 0, "channel": "in.accelerator_analog", "value": 1.0 } ] }'
$Scen = "$Run/inputs/scen/ticks10.json".Replace('\', '/'); $PScen = "$Run/inputs/scen/p_ticks10.json".Replace('\', '/')

$Results = [Collections.Generic.List[object]]::new()
function Invoke-Cli([string]$exe, [string]$name, [string[]]$a) {
    $o = "$Run\out\$name"; $all = @('run', '--out', $o.Replace('\', '/'), '--hash-every', '1') + $a
    $so = & $exe @all 2>"$Run\out\$name.stderr.txt"; $code = $LASTEXITCODE
    Write-LF "$Run\out\$name.stdout.txt" (($so | Out-String)); $se = (Get-Content "$Run\out\$name.stderr.txt" -Raw); if ($null -eq $se) { $se = '' }
    Write-LF "$Run\out\$name.stderr.txt" $se
    $h = if (Test-Path "$o\hashes.csv") { (Get-Content "$o\hashes.csv" | Select-Object -Skip 1 -First 10) -join '|' } else { '' }
    [pscustomobject]@{ name = $name; exe = (Split-Path (Split-Path (Split-Path $exe))) ; code = $code; stderr = $se.Trim(); hashes = $h; out = $o }
}
function Add-Check([string]$sub, [string]$what, [bool]$pass, [string]$detail) { $Results.Add([pscustomobject]@{ sub = $sub; check = $what; result = $(if ($pass) { 'PASS' } else { 'FAIL' }); detail = $detail }) }
$Pre = 'vss_cli: state file refused by the load-time state check (C2.26): '

# reference runs (package states by id)
$refW = Invoke-Cli $On 'ref_idle_warm_on' @('--scenario', $Scen, '--package', $Pkg.Replace('\', '/'), '--state', 'idle_warm')
$refE = Invoke-Cli $On 'ref_engine_off_on' @('--scenario', $Scen, '--package', $Pkg.Replace('\', '/'), '--state', 'engine_off')
$refWoff = Invoke-Cli $Off 'ref_idle_warm_off' @('--scenario', $Scen, '--package', $Pkg.Replace('\', '/'), '--state', 'idle_warm')
$refP = Invoke-Cli $On 'ref_prescribed_on' @('--scenario', $PScen, '--package', $PPkg.Replace('\', '/'), '--state', 'prescribed')
$refPs = Invoke-Cli $On 'ref_prescribed_stopped_on' @('--scenario', $PScen, '--package', $PPkg.Replace('\', '/'), '--state', 'prescribed_stopped')
$pkgHash = (Get-Content "$($refW.out)\run.json" -Raw | ConvertFrom-Json).package.hash
Add-Check 'setup' 'package hash is the I2 binding 945f606b…' ($pkgHash -eq '945f606b9dc46959a66782ade7175082bd6f8359895c3be3cb6bf95b237c9f5b') $pkgHash
Add-Check 'setup' 'ON and OFF give the same idle_warm H (10 ticks)' ($refW.hashes -and $refW.hashes -eq $refWoff.hashes) ''

function Test-Accept([string]$sub, [string]$name, [string]$state, [object]$ref, [string[]]$extra, [string]$exe = $On, [string]$scen = $Scen, [string]$pkg = $Pkg) {
    $r = Invoke-Cli $exe $name (@('--scenario', $scen, '--package', $pkg.Replace('\', '/'), '--state-file', $state) + $extra)
    $ok = ($r.code -ne 2) -and ($r.stderr -notmatch 'refused')
    $d = "exit $($r.code)"; if ($ref) { $same = ($r.hashes -and $r.hashes -eq $ref.hashes); $ok = $ok -and $same; $d += "; H(1..10) equal to --state run: $same" }
    if ($r.stderr) { $d += "; stderr: $($r.stderr)" }
    Add-Check $sub "accepted: $name" $ok $d; $r
}
function Test-Refuse([string]$sub, [string]$name, [string]$state, [string[]]$must, [string[]]$extra, [string]$exe = $On, [string]$scen = $Scen, [string]$pkg = $Pkg, [string]$prefix = $Pre) {
    $r = Invoke-Cli $exe $name (@('--scenario', $scen, '--package', $pkg.Replace('\', '/'), '--state-file', $state) + $extra)
    $miss = @($must | Where-Object { -not $r.stderr.Contains($_) })
    $noTrace = -not (Test-Path "$($r.out)\trace.csv")
    $ok = ($r.code -eq 2) -and $noTrace -and ($miss.Count -eq 0) -and ((-not $prefix) -or $r.stderr.StartsWith($prefix))
    Add-Check $sub "refused: $name" $ok ("exit $($r.code); no trace: $noTrace; missing: [" + ($miss -join ' | ') + "]; stderr: $($r.stderr)"); $r
}

# j8 / j1 baseline: package states loaded from file
$null = Test-Accept 'j8' 'j8_idle_warm_file' "$Pkg/states/idle_warm.json".Replace('\', '/') $refW @()
$null = Test-Accept 'j8' 'j8_engine_off_file' "$Pkg/states/engine_off.json".Replace('\', '/') $refE @()
$null = Test-Accept 'j8' 'j8_idle_warm_file_off' "$Pkg/states/idle_warm.json".Replace('\', '/') $refWoff @() $Off
$null = Test-Accept 'j8' 'j8_prescribed_file' "$PPkg/states/prescribed.json".Replace('\', '/') $refP @() $On $PScen $PPkg
$null = Test-Accept 'j8' 'j8_prescribed_stopped_file' "$PPkg/states/prescribed_stopped.json".Replace('\', '/') $refPs @() $On $PScen $PPkg

# j1, j2: omega endpoints
foreach ($c in @(@('j1_omega_max', $Wmax), @('j1_omega_p0', 0.0), @('j1_omega_m0', -0.0))) {
    $t = G17 $c[1]; if ($c[0] -ne 'j1_omega_m0' -and (Bits ([double]::Parse($t, [Globalization.CultureInfo]::InvariantCulture))) -ne (Bits $c[1])) { throw "round trip $($c[0])" }
    foreach ($b in @(@($On, ''), @($Off, '_off'))) { $null = Test-Accept 'j1' ($c[0] + $b[1]) (New-State $c[0] (Set-Field $Base 'omega' $t)) $null @() $b[0] }
}
$wUp = [math]::BitIncrement($Wmax)
foreach ($b in @(@($On, ''), @($Off, '_off'))) { $null = Test-Refuse 'j2' ('j2_omega_next_up' + $b[1]) (New-State 'j2_omega_next_up' (Set-Field $Base 'omega' (G17 $wUp))) @('overspeed', (G17 $Wmax), (G17 $wUp)) @() $b[0] }
# j3: omega just below -0.0 (schema refusal, amendment)
$wDn = [math]::BitDecrement(-0.0)
foreach ($b in @(@($On, ''), @($Off, '_off'))) { $null = Test-Refuse 'j3' ('j3_omega_below_m0' + $b[1]) (New-State 'j3_omega_below_m0' (Set-Field $Base 'omega' (G17 $wDn))) @('/omega: below minimum 0') @() -exe $b[0] -prefix '' }
# j4: plenum floor
$pDn = [math]::BitDecrement($Pf)
foreach ($b in @(@($On, ''), @($Off, '_off'))) {
    $null = Test-Accept 'j4' ('j4_pm_floor' + $b[1]) (New-State 'j4_pm_floor' (Set-Field $Base 'p_m' (G17 $Pf))) $null @() $b[0]
    $null = Test-Refuse 'j4' ('j4_pm_below' + $b[1]) (New-State 'j4_pm_below' (Set-Field $Base 'p_m' (G17 $pDn))) @('p_m', (G17 $Pf), (G17 $pDn)) @() $b[0]
}
# j5: +-1e400 in the 11 numeric fields (parse refusal), shipped loader and hook 18
$F11 = 'dyno.integrator', 'dyno.ramp', 'dyno.setpoint', 'ecu.I_idle', 'omega', 'p_b', 'p_m', 'pedals.analog_applied', 'pedals.analog_carry', 'pedals.ramp', 'theta.frac'
foreach ($f in $F11) { foreach ($v in @('1e400', '-1e400')) {
    $nm = 'j5_' + $f.Replace('.', '_') + '_' + $(if ($v[0] -eq '-') { 'minf' } else { 'pinf' }); $st = New-State $nm (Set-Field $Base $f $v)
    $null = Test-Refuse 'j5' $nm $st @('number overflow') @() -prefix ''
    $null = Test-Refuse 'k3' ($nm + '_hook18') $st @('number overflow') @('--load-unchecked') -prefix ''
} }
# j6: I_idle range ends
$lo2 = [math]::BitDecrement($Ilo); $hi2 = [math]::BitIncrement($Ihi)
foreach ($b in @(@($On, ''), @($Off, '_off'))) {
    $null = Test-Accept 'j6' ('j6_I_lo' + $b[1]) (New-State 'j6_I_lo' (Set-Field $Base 'ecu.I_idle' (G17 $Ilo))) $null @() $b[0]
    $null = Test-Accept 'j6' ('j6_I_hi' + $b[1]) (New-State 'j6_I_hi' (Set-Field $Base 'ecu.I_idle' (G17 $Ihi))) $null @() $b[0]
    $null = Test-Refuse 'j6' ('j6_I_below' + $b[1]) (New-State 'j6_I_below' (Set-Field $Base 'ecu.I_idle' (G17 $lo2))) @('I_idle', (G17 $lo2)) @() $b[0]
    $null = Test-Refuse 'j6' ('j6_I_above' + $b[1]) (New-State 'j6_I_above' (Set-Field $Base 'ecu.I_idle' (G17 $hi2))) @('I_idle', (G17 $hi2)) @() $b[0]
}
# j7: overspeed + floor + I_idle in one state; order and separator
$t7 = Set-Field (Set-Field (Set-Field $Base 'omega' (G17 $wUp)) 'p_m' (G17 $pDn)) 'ecu.I_idle' (G17 $hi2)
$r7 = Test-Refuse 'j7' 'j7_three' (New-State 'j7_three' $t7) @('overspeed', 'p_m', 'I_idle') @()
$i1 = $r7.stderr.IndexOf('overspeed'); $i2 = $r7.stderr.IndexOf('p_m'); $i3 = $r7.stderr.IndexOf('I_idle')
Add-Check 'j7' 'order overspeed < p_m floor < I_idle, joined by "; "' (($i1 -ge 0) -and ($i1 -lt $i2) -and ($i2 -lt $i3) -and (([regex]::Matches($r7.stderr.Substring($Pre.Length), '; ')).Count -ge 2)) "positions $i1, $i2, $i3"

# k1: prescribed M-1 state
$pm1 = New-State 'k1_prescribed_m1' (Set-Inline $PBase 'omega' (G17 ($Wmax + 0.05)))
$null = Test-Refuse 'k1' 'k1_shipped' $pm1 @('overspeed') @() $On $PScen $PPkg
$rk1 = Invoke-Cli $On 'k1_hook18' @('--scenario', $PScen, '--package', $PPkg.Replace('\', '/'), '--state-file', $pm1, '--load-unchecked')
Add-Check 'k1' 'hook 18 accepts; run halts by overspeed at tick 0 (exit 7)' (($rk1.code -eq 7) -and ((Get-Content "$Run\out\k1_hook18.stdout.txt" -Raw) -match 'halted: fault overspeed at tick 0')) "exit $($rk1.code); stdout: $((Get-Content "$Run\out\k1_hook18.stdout.txt" -Raw).Trim())"
# k2: BNR34 M-1 state, built black-box
$m1o = "$Run\out\k2_build"; $m1s = "$Run\inputs\states\k2_wot400_saved.json"
& $On run --scenario "$Run/inputs/scen/m1_build.json".Replace('\', '/') --package $Pkg.Replace('\', '/') --out $m1o.Replace('\', '/') --no-limiter --save-state $m1s.Replace('\', '/') --state-id k2_wot400 *> "$Run\out\k2_build.log"
Add-Check 'k2' 'WOT 400-tick state saved' ($LASTEXITCODE -eq 0 -and (Test-Path $m1s)) "exit $LASTEXITCODE"
$k2t = Set-Field ([IO.File]::ReadAllText("$Root\$m1s")) 'omega' (G17 ($Wmax - 0.465)); $k2 = New-State 'k2_bnr34_m1' $k2t
$a = Test-Accept 'k2' 'k2_shipped' $k2 $null @('--no-limiter')
$b = Test-Accept 'k2' 'k2_hook18' $k2 $null @('--no-limiter', '--load-unchecked')
Add-Check 'k2' 'both loaders: same exit and same H(1..10)' (($a.code -eq $b.code) -and ($a.hashes -eq $b.hashes)) "exits $($a.code)/$($b.code); stdout: $((Get-Content "$Run\out\k2_shipped.stdout.txt" -Raw).Trim())"
# k3: hook 18 keeps layout, schema and I_idle; omega<0 refused by schema; overspeed and floor accepted
$null = Test-Refuse 'k3' 'k3_I_above_hook18' (New-State 'k3_I_above' (Set-Field $Base 'ecu.I_idle' (G17 $hi2))) @('I_idle') @('--load-unchecked') $On $Scen $Pkg ''
$null = Test-Refuse 'k3' 'k3_omega_neg_hook18' (New-State 'k3_omega_m1' (Set-Field $Base 'omega' '-1.0')) @('/omega: below minimum 0') @('--load-unchecked') $On $Scen $Pkg ''
$null = Test-Refuse 'k3' 'k3_layout_hook18' (New-State 'k3_layout' (Set-Field $Base 'hash_layout' '1')) @('layout') @('--load-unchecked') $On $Scen $Pkg ''
$null = Test-Refuse 'k3' 'k3_schema_hook18' (New-State 'k3_schema' (Set-Field $Base 'format' '"vss.nope"')) @('format') @('--load-unchecked') $On $Scen $Pkg ''
$rk3a = Invoke-Cli $On 'k3_pm_below_hook18' @('--scenario', $Scen, '--package', $Pkg.Replace('\', '/'), '--state-file', "$Run/inputs/states/j4_pm_below.json", '--load-unchecked')
Add-Check 'k3' 'hook 18 accepts p_m below the floor (load not refused)' (($rk3a.code -ne 2) -and ($rk3a.stderr -notmatch 'refused')) "exit $($rk3a.code); stdout: $((Get-Content "$Run\out\k3_pm_below_hook18.stdout.txt" -Raw).Trim())"
$rk3b = Invoke-Cli $On 'k3_overspeed_hook18' @('--scenario', $Scen, '--package', $Pkg.Replace('\', '/'), '--state-file', "$Run/inputs/states/j2_omega_next_up.json", '--load-unchecked')
Add-Check 'k3' 'hook 18 accepts omega just above the limit (load not refused)' (($rk3b.code -ne 2) -and ($rk3b.stderr -notmatch 'refused')) "exit $($rk3b.code); stdout: $((Get-Content "$Run\out\k3_overspeed_hook18.stdout.txt" -Raw).Trim())"
# k4: OFF build refuses --load-unchecked
$rk4 = Invoke-Cli $Off 'k4_off_flag' @('--scenario', $Scen, '--package', $Pkg.Replace('\', '/'), '--state-file', "$Pkg/states/idle_warm.json".Replace('\', '/'), '--load-unchecked')
Add-Check 'k4' 'OFF build: --load-unchecked refused, exit 2, no trace' (($rk4.code -eq 2) -and -not (Test-Path "$($rk4.out)\trace.csv")) "exit $($rk4.code); stderr: $($rk4.stderr)"
# --state-file with --state / --record refused
$rx = Invoke-Cli $On 'x_with_state' @('--scenario', $Scen, '--package', $Pkg.Replace('\', '/'), '--state-file', "$Pkg/states/idle_warm.json".Replace('\', '/'), '--state', 'idle_warm')
Add-Check 'x' '--state-file with --state refused (exit 2)' ($rx.code -eq 2) "stderr: $($rx.stderr)"
$ry = Invoke-Cli $On 'x_with_record' @('--scenario', $Scen, '--package', $Pkg.Replace('\', '/'), '--state-file', "$Pkg/states/idle_warm.json".Replace('\', '/'), '--record', "$Run/out/x.rec".Replace('\', '/'))
Add-Check 'x' '--state-file with --record refused (exit 2)' ($ry.code -eq 2) "stderr: $($ry.stderr)"

$lim = [ordered]@{ omega_max = G17 $Wmax; omega_next_up = G17 $wUp; omega_below_m0 = G17 $wDn; p_floor = G17 $Pf; p_floor_next_down = G17 $pDn; I_lo = G17 $Ilo; I_hi = G17 $Ihi; I_lo_out = G17 $lo2; I_hi_out = G17 $hi2 }
Write-LF "$Run\results_v14jk.json" (([ordered]@{ limits = $lim; checks = $Results } | ConvertTo-Json -Depth 5) + "`n")
$Results | Group-Object result | ForEach-Object { "$($_.Name) $($_.Count)" }
$Results | Where-Object result -ne 'PASS' | ForEach-Object { "FAIL $($_.sub) $($_.check) :: $($_.detail)" }
