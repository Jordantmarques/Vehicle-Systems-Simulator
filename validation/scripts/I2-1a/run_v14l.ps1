# V-14 l (I2-1a, I2 plan rev 2 §10.1): I1 regression of the I2-1a snapshot build. validation_engineer, 2026-12-30.
# l1: the I1b-4 byte-identity set (same package 945f606b) rerun with the I2-1a ON build, compared with the committed
#     validation/runs/ENG-001-I1b-4 outputs: trace, hashes, events, ops byte-identical; run.json keys that differ listed.
# l2: the implementer's CLI fixtures (core/tests/scenarios) and replay modes, run with the 0.2.0 binaries (freeze-4 snapshot
#     build/vr1b4-src, ON and OFF) and the I2-1a binaries; every output compared byte for byte, run.json/replay.json by key.
# Rev 2 (run ENG-001-I2-1a-3, after the void l run in -2): each binary runs its own snapshot's fixtures and test package (test-only types are refused outside the binary's own core/tests, R15v F-4); package.hash compared explicitly; saved_state compared without its output 'file' path.
# Usage (repo root): $env:VSS_SRC='build\vi2a-src'; $env:VSS_REF='build\vr1b4-src'; $env:VSS_VRUN='ENG-001-I2-1a-2'; pwsh -File validation/scripts/I2-1a/run_v14l.ps1
$ErrorActionPreference = 'Stop'
$Root = (Resolve-Path "$PSScriptRoot\..\..\..").Path; Set-Location $Root
$Src = $env:VSS_SRC; $Ref = $env:VSS_REF; $Run = "validation\runs\$env:VSS_VRUN"
if (Test-Path "$Run\out_l") { throw 'out_l exists (C2.25)' }; New-Item -ItemType Directory -Force "$Run\scripts", "$Run\inputs" | Out-Null
if (Test-Path "$Run\RUN.manifest") { throw 'run folder already sealed' }
New-Item -ItemType Directory -Force "$Run\out_l\l1", "$Run\out_l\l2", "$Run\inputs\l1_scenarios" | Out-Null; Copy-Item $PSCommandPath "$Run\scripts\"
$enc = [Text.UTF8Encoding]::new($false); function Write-LF([string]$p, [string]$t) { [IO.File]::WriteAllText((Join-Path $Root $p), $t.Replace("`r`n", "`n"), $enc) }
# the reference snapshot must still be the freeze-4 snapshot it was built from
$bad = 0; foreach ($ln in [IO.File]::ReadAllLines("$Root\$Ref\ENG-001-I1b.freeze4.manifest")) { if (-not $ln) { continue }; $h, $p, $b = $ln -split '  '; if ((Get-FileHash "$Ref\$p").Hash.ToLower() -ne $h) { $bad++ } }
$Results = [Collections.Generic.List[object]]::new()
function Add-Check([string]$sub, [string]$what, [bool]$pass, [string]$detail) { $Results.Add([pscustomobject]@{ sub = $sub; check = $what; result = $(if ($pass) { 'PASS' } else { 'FAIL' }); detail = $detail }) }
Add-Check 'setup' "reference snapshot $Ref matches the freeze-4 manifest" ($bad -eq 0) "$bad files differ"
function Get-Keys($a, $b) { $ja = Get-Content $a -Raw | ConvertFrom-Json; $jb = Get-Content $b -Raw | ConvertFrom-Json; $o = @(); foreach ($k in @($ja.PSObject.Properties.Name + $jb.PSObject.Properties.Name | Sort-Object -Unique)) { if (($ja.$k | ConvertTo-Json -Depth 30 -Compress) -ne ($jb.$k | ConvertTo-Json -Depth 30 -Compress)) { $o += $k } }; $o }
function Compare-Dir([string]$a, [string]$b, [string[]]$json) {
    $same = @(); $dif = @(); $keys = @()
    $names = @(Get-ChildItem $a -File -ErrorAction SilentlyContinue | ForEach-Object Name) + @(Get-ChildItem $b -File -ErrorAction SilentlyContinue | ForEach-Object Name) | Sort-Object -Unique
    foreach ($n in $names) {
        if (-not (Test-Path "$a\$n") -or -not (Test-Path "$b\$n")) { $dif += "$n(missing)"; continue }
        if ($n -in $json) { $k = Get-Keys "$a\$n" "$b\$n"; if ($k) { $keys += "$n[$($k -join ',')]" }; continue }
        if ((Get-FileHash "$a\$n").Hash -eq (Get-FileHash "$b\$n").Hash) { $same += $n } else { $dif += $n }
    }
    [pscustomobject]@{ same = $same; dif = $dif; keys = $keys }
}
$Allowed = 'command_line', 'core_build_id', 'wall_time_s', 'scenario', 'package', 'replay', 'out', 'initial_state_id', 'saved_state'   # package: hash checked separately; saved_state: checked without 'file'
function Test-Keys($k) { foreach ($e in $k) { $ks = [regex]::Match($e, '\[(.*)\]').Groups[1].Value.Split(','); if (@($ks | Where-Object { $_ -notin $Allowed }).Count) { return $false } }; $true }

# l1
$On = "$Src\bld\on\cli\vss_cli.exe"; $R4 = 'validation\runs\ENG-001-I1b-4'
$l1 = @(@{ id = 'V01'; f = @() }, @{ id = 'V15_f4'; f = @() }, @{ id = 'V13_a_A'; f = @() }, @{ id = 'FXIDLE_regen'; f = @(); st = $true },
    @{ id = 'V09B3_a0.05_dt1000us'; f = @('--freeze-idle-pi') }, @{ id = 'V09B3_a0.05_dt500us'; f = @('--freeze-idle-pi') }, @{ id = 'V09B3_a0.05_dt250us'; f = @('--freeze-idle-pi') })
$PkgS = "$Src\packages\bnr34_vspec2_2000"
foreach ($x in $l1) {
    $sc = Get-Content "$R4\scenarios\$($x.id).json" -Raw | ConvertFrom-Json; $sc.package = '../../../../../' + ($PkgS -replace '\\', '/')
    $f = "$Run\inputs\l1_scenarios\$($x.id).json"; Write-LF $f ($sc | ConvertTo-Json -Depth 20); $o = "$Run\out_l\l1\$($x.id)"
    $a = @('run', '--scenario', ($f -replace '\\', '/'), '--out', ($o -replace '\\', '/'), '--hash-every', '1') + $x.f
    if ($x.st) { $a += @('--save-state', "$Run/out_l/l1/FXIDLE_regen_state.json", '--state-id', 'idle_warm') }
    & $On @a *> "$o.log"; $code = $LASTEXITCODE
    $c = Compare-Dir "$R4\out\$($x.id)" $o @('run.json')
    $d = "exit $code; identical: $($c.same -join ', '); differing: $(if ($c.dif) { $c.dif -join ', ' } else { 'none' }); json keys differing: $($c.keys -join ' ')"
    $ok = ($code -eq 0) -and -not $c.dif -and ('trace.csv' -in $c.same) -and ('hashes.csv' -in $c.same) -and (Test-Keys $c.keys)
    if (Test-Path "$o\run.json") { $h4 = (Get-Content "$R4\out\$($x.id)\run.json" -Raw | ConvertFrom-Json).package.hash; $h2 = (Get-Content "$o\run.json" -Raw | ConvertFrom-Json).package.hash; $ok = $ok -and ($h4 -eq $h2); $d += "; package hash equal: $($h4 -eq $h2) ($($h2.Substring(0, 8)))" }
    if ($x.st) { $k = Get-Keys "$R4\FXIDLE_regen_state.json" "$Run\out_l\l1\FXIDLE_regen_state.json"; $d += "; regenerated state vs I1b-4 keys differing: $(if ($k) { $k -join ', ' } else { 'none' })"; $ok = $ok -and -not $k }
    Add-Check 'l1' "$($x.id): I2-1a build reproduces ENG-001-I1b-4" $ok $d
}

# l2
$FX = "$Src\core\tests\scenarios"
$fix = @(@{ id = 'tap_hold'; a = @() }, @{ id = 'short'; a = @() }, @{ id = 'step_cycle'; a = @() }, @{ id = 'bnr34_dyno'; a = @() },
    @{ id = 'bnr34_fault'; s = 'bnr34_dyno'; a = @('--inject-fault', '2000:overspeed'); on = $true },
    @{ id = 'tap_hold_nsub1'; s = 'tap_hold'; a = @('--n-sub', '1'); on = $true },
    @{ id = 'idle_warm_gen'; s = '../../../packages/bnr34_vspec2_2000/scenarios/idle_warm'; a = @(); save = $true })
foreach ($bld in 'on', 'off') {
    foreach ($x in $fix) {
        if ($x.on -and $bld -eq 'off') { continue }
        $s = if ($x.s) { $x.s } else { $x.id }; $outs = @()
        foreach ($side in @(@('ref', $Ref), @('i2', $Src))) {
            $o = "$Run\out_l\l2\$bld\$($side[0])\$($x.id)"; New-Item -ItemType Directory -Force (Split-Path $o) | Out-Null
            $sf = "$($side[1])\core\tests\scenarios\$s.json"; if ((Get-FileHash $sf).Hash -ne (Get-FileHash "$FX\$s.json").Hash) { throw "fixture differs between snapshots: $s" }; $a = @('run', '--scenario', ($sf -replace '\\', '/'), '--out', ($o -replace '\\', '/'), '--hash-every', '1') + $x.a
            if ($x.id -eq 'tap_hold') { $a += @('--record', "$o.replay.jsonl" -replace '\\', '/') }
            if ($x.save) { $a += @('--save-state', ("$o.state.json" -replace '\\', '/'), '--state-id', 'idle_warm') }
            & "$($side[1])\bld\$bld\cli\vss_cli.exe" @a *> "$o.log"; $outs += , @($o, $LASTEXITCODE)
        }
        $c = Compare-Dir $outs[0][0] $outs[1][0] @('run.json')
        $xtra = ''; if ((Test-Path "$($outs[0][0])\run.json") -and (Test-Path "$($outs[1][0])\run.json")) {
            $ja = Get-Content "$($outs[0][0])\run.json" -Raw | ConvertFrom-Json; $jb = Get-Content "$($outs[1][0])\run.json" -Raw | ConvertFrom-Json
            $ph = ($ja.package.hash -eq $jb.package.hash); $ss = $true
            if ($ja.saved_state) { $ja.saved_state.PSObject.Properties.Remove('file'); $jb.saved_state.PSObject.Properties.Remove('file'); $ss = (($ja.saved_state | ConvertTo-Json -Depth 9 -Compress) -eq ($jb.saved_state | ConvertTo-Json -Depth 9 -Compress)) }
            $xtra = "; package hash equal: $ph; saved_state equal without file: $ss"; if (-not ($ph -and $ss)) { $xtra += ' MISMATCH' } }
        $ok = ($outs[0][1] -eq $outs[1][1]) -and ($outs[0][1] -in 0, 7) -and -not $c.dif -and (Test-Keys $c.keys) -and ($xtra -notmatch 'MISMATCH')
        $d = "exits $($outs[0][1])/$($outs[1][1]); identical: $($c.same -join ', '); differing: $(if ($c.dif) { $c.dif -join ', ' } else { 'none' }); json keys differing: $($c.keys -join ' ')$xtra"
        if ($x.id -eq 'tap_hold' -and (Test-Path "$($outs[0][0]).replay.jsonl")) { $r1 = Get-Content "$($outs[0][0]).replay.jsonl" | Select-Object -Skip 1; $r2 = Get-Content "$($outs[1][0]).replay.jsonl" | Select-Object -Skip 1; $rb = (($r1 -join "`n") -eq ($r2 -join "`n")); $ok = $ok -and $rb; $d += "; replay body identical: $rb" }
        if ($x.save) { $k = Get-Keys "$($outs[0][0]).state.json" "$($outs[1][0]).state.json"; $ok = $ok -and -not $k; $d += "; saved state keys differing: $(if ($k) { $k -join ', ' } else { 'none' })" }
        Add-Check "l2-$bld" "$($x.id): 0.2.0 vs I2-1a" $ok $d
    }
    # replay modes of the tap_hold recording (each binary replays its own recording)
    foreach ($m in @(@('headless', @()), @('fps60', @('--fps', '60')), @('fps144', @('--fps', '144')), @('uncapped', @('--uncapped')), @('jitter', @('--jitter-ms', '5,50', '--jitter-seed', '1')))) {
        $outs = @()
        foreach ($side in @(@('ref', $Ref), @('i2', $Src))) {
            $rec = "$Run\out_l\l2\$bld\$($side[0])\tap_hold.replay.jsonl"; $o = "$Run\out_l\l2\$bld\$($side[0])\replay_$($m[0])"
            & "$($side[1])\bld\$bld\cli\vss_cli.exe" replay --package "$($side[1])/core/tests/packages/prescribed" --replay ($rec -replace '\\', '/') --out ($o -replace '\\', '/') --hash-every 1 @($m[1]) *> "$o.log"; $outs += , @($o, $LASTEXITCODE)
        }
        if ($bld -eq 'off') { Add-Check "l2-$bld" "replay $($m[0]): both builds give the same exit" ($outs[0][1] -eq $outs[1][1]) "exits $($outs[0][1])/$($outs[1][1]) (OFF has no prescribed test components)"; continue }
        $c = Compare-Dir $outs[0][0] $outs[1][0] @('replay.json')
        Add-Check "l2-$bld" "replay $($m[0]): 0.2.0 vs I2-1a" (($outs[0][1] -eq 0) -and ($outs[1][1] -eq 0) -and -not $c.dif -and (Test-Keys $c.keys)) "exits $($outs[0][1])/$($outs[1][1]); identical: $($c.same -join ', '); differing: $(if ($c.dif) { $c.dif -join ', ' } else { 'none' }); json keys differing: $($c.keys -join ' ')"
    }
}
Write-LF "$Run\results_v14l.json" (([ordered]@{ allowed_json_keys = $Allowed; checks = $Results } | ConvertTo-Json -Depth 5) + "`n")
$Results | Group-Object result | ForEach-Object { "$($_.Name) $($_.Count)" }
$Results | Where-Object result -ne 'PASS' | ForEach-Object { "FAIL $($_.sub) $($_.check) :: $($_.detail)" }
