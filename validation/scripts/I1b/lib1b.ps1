# ENG-001 I1b validation helpers (validation_engineer, 2026-12-30). Not production code. Every text file is written
# with LF (contract C2.19). Env: VSS_VRUN (run folder under
# validation/runs, default ENG-001-I1b-2; rev 1 = ENG-001-I1b-1). VSS_SRC: frozen snapshot copy of the I1b freeze (default build/vr1b4-src, I1b freeze 4; rev 1 used build/vr1b3-src, freeze 3); the
# CLI, the packages, the test packages and data/ are all taken from it (contract C2.24; the repo tree may move on).
$ErrorActionPreference = 'Stop'
$Inv = [Globalization.CultureInfo]::InvariantCulture
$Root = (Resolve-Path "$PSScriptRoot\..\..\..").Path
$RootF = $Root -replace '\\', '/'
$Src = "$Root\" + $(if ($env:VSS_SRC) { $env:VSS_SRC } else { "build\vr1b4-src" }); $SrcF = $Src -replace '\\', '/'
$Bld = "$Src\bld\on"
$Cli = "$Bld\cli\vss_cli.exe"
$CliOff = "$Src\bld\off\cli\vss_cli.exe"
# Run folder: rev 2 = ENG-001-I1b-2 (contract C2.25: one folder per run revision; rev 1 = ENG-001-I1b-1, never rewritten)
$RunDir = "$Root\validation\runs\" + $(if ($env:VSS_VRUN) { $env:VSS_VRUN } else { 'ENG-001-I1b-2' })
$ScenDir = "$RunDir\scenarios"; $OutDir = "$RunDir\out"
$PkgB = "$SrcF/packages/bnr34_vspec2_2000"; $PkgT = "$SrcF/core/tests/packages/prescribed"; $PkgDir = "$SrcF/core/tests/packages"
$Params = "$Src\data\BNR34.engine.params.json"
New-Item -ItemType Directory -Force $ScenDir, $OutDir | Out-Null
$script:Results = [System.Collections.Generic.List[object]]::new()

function Write-LF([string]$path, $text) {   # C2.19: LF only, UTF-8 without BOM, one final LF
    if ($text -is [array]) { $text = ($text -join "`n") }
    $s = ([string]$text).Replace("`r`n", "`n").TrimEnd("`n") + "`n"
    [IO.File]::WriteAllText($path, $s, [Text.UTF8Encoding]::new($false))
}
function Get-Param([string]$id) { ((Get-Content $Params -Raw | ConvertFrom-Json).parameters | Where-Object { $_.id -eq $id }).value }
# Inputs: list of @(t, channel, value) in submission order. dyno_mode must precede dyno_setpoint in a tick (C2.18).
function New-Inputs([object[]]$rows) { if ($rows.Count -gt 0 -and $rows[0] -isnot [array]) { $rows = @(,$rows) }; ,@($rows | ForEach-Object { [ordered]@{ t = [double]$_[0]; channel = $_[1]; value = $_[2] } }) }
function Invoke-B([string]$id, [hashtable]$sc, [string[]]$extra = @(), [switch]$Record, [switch]$Off, [int[]]$OkExit = @(0)) {
    if (-not $sc.ContainsKey('package')) { $sc.package = $PkgB }
    if (-not $sc.ContainsKey('dt')) { $sc.dt = 0.001 }
    if (-not $sc.ContainsKey('initial_state')) { $sc.initial_state = 'idle_warm' }
    $f = "$ScenDir\$id.json"; Write-LF $f ($sc | ConvertTo-Json -Depth 20)
    $o = "$OutDir\$id"; if (Test-Path $o) { Remove-Item -Recurse -Force $o }
    $exe = if ($Off) { $CliOff } else { $Cli }
    $a = @('run', '--scenario', $f, '--out', $o, '--hash-every', '1') + $extra
    if ($Record) { $a += @('--record', "$o\recording.jsonl") }
    $stdout = & $exe @a 2>&1; $code = $LASTEXITCODE
    if ($OkExit -notcontains $code) { throw "vss_cli failed for $id ($code): $stdout" }
    $r = [ordered]@{ id = $id; dir = $o; exit = $code; stdout = "$stdout"; args = ($a -join ' ') }
    $r.run = if (Test-Path "$o\run.json") { Get-Content "$o\run.json" -Raw | ConvertFrom-Json } else { $null }
    $r.trace = if (Test-Path "$o\trace.csv") { @(Import-Csv "$o\trace.csv") } else { @() }
    $r.ops = @(Get-Content "$o\ops.jsonl" -ErrorAction SilentlyContinue | Where-Object { $_ } | ForEach-Object { $_ | ConvertFrom-Json })
    return [pscustomobject]$r
}
function Get-Describe([string]$pkg, [string[]]$extra = @()) { $j = & $Cli describe --package $pkg @extra 2>&1; [pscustomobject]@{ exit = $LASTEXITCODE; text = "$j"; json = $(try { "$j" | ConvertFrom-Json } catch { $null }) } }
function Add-Result($case, $sub, $exp, $obs, $tol, $res, $evid, $note = '') {
    $script:Results.Add([pscustomobject]@{ case = $case; sub = $sub; expected = $exp; observed = $obs; tolerance = $tol; result = $res; evidence = $evid; note = $note })
    '{0,-6} {1,-8} {2,-12} {3}' -f $case, $sub, $res, $obs
}
function PF([bool]$ok) { if ($ok) { 'PASS' } else { 'FAIL' } }
function D([object]$x) { [double]::Parse([string]$x, $Inv) }
function Save-Results([string]$name) { Write-LF "$RunDir\$name" ($script:Results | ConvertTo-Json -Depth 6) }
