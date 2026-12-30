# ENG-001 VR1b rev 4 (ENG-001-I1b-4): byte identity of freeze-4 code on the live package after E8c (params rev .8, text only),
# against the rev-2 and rev-3 outputs. Lead ruling after R15v F-1. validation_engineer, 2026-12-30. Not production code.
# Inputs (R15v F-3): the live package and params are copied into <run>/inputs/ (same relative layout, so vehicle.json's
# "../../data/..." resolves to the copy) and hashed in RUN.manifest. Binary: the freeze-4 snapshot build (lib1b $Cli).
# Each run reuses the rev-2/rev-3 scenario file with only "package" changed to the copy, and the same flags.
. "$PSScriptRoot\lib1b.ps1"
$In = "$RunDir\inputs"; $PkgL = "$In\packages\bnr34_vspec2_2000"
if (Test-Path $In) { throw "inputs exist: $In (C2.25: never rewrite a run folder)" }
New-Item -ItemType Directory -Force "$In\data", "$In\packages" | Out-Null
Copy-Item -Recurse "$Root\packages\bnr34_vspec2_2000" "$In\packages\"; Copy-Item "$Root\data\BNR34.engine.params.json" "$In\data\"
$desc = (& $Cli --describe --package $PkgL 2>&1) -join "`n"; $ph = [regex]::Match($desc, '"hash":\s*"([0-9a-f]{64})"').Groups[1].Value
Add-Result 'V-BI4' 'package' 'live package copy loads; package hash 945f606b... (lead, after E8c)' "describe package hash $ph; params revision $((Get-Content "$In\data\BNR34.engine.params.json" -Raw | ConvertFrom-Json).revision)" 'exact' (PF ($ph -eq '945f606b9dc46959a66782ade7175082bd6f8359895c3be3cb6bf95b237c9f5b')) 'inputs/'
$R2 = "$Root\validation\runs\ENG-001-I1b-2"; $R3 = "$Root\validation\runs\ENG-001-I1b-3"
$runs = @(
    @{ id = 'V01'; ref = $R2; flags = @() }, @{ id = 'V15_f4'; ref = $R2; flags = @() }, @{ id = 'V13_a_A'; ref = $R2; flags = @() },
    @{ id = 'FXIDLE_regen'; ref = $R2; flags = @(); state = $true },
    @{ id = 'V09B3_a0.05_dt1000us'; ref = $R3; flags = @('--freeze-idle-pi') }, @{ id = 'V09B3_a0.05_dt500us'; ref = $R3; flags = @('--freeze-idle-pi') }, @{ id = 'V09B3_a0.05_dt250us'; ref = $R3; flags = @('--freeze-idle-pi') })
function Get-Keys($a, $b) { $ja = Get-Content $a -Raw | ConvertFrom-Json; $jb = Get-Content $b -Raw | ConvertFrom-Json; $out = @(); foreach ($k in @($ja.PSObject.Properties.Name + $jb.PSObject.Properties.Name | Sort-Object -Unique)) { if (($ja.$k | ConvertTo-Json -Compress -Depth 10) -ne ($jb.$k | ConvertTo-Json -Compress -Depth 10)) { $out += $k } }; $out }
foreach ($x in $runs) {
    $sc = Get-Content "$($x.ref)\scenarios\$($x.id).json" -Raw | ConvertFrom-Json; $old = $sc.package; $sc.package = ($PkgL -replace '\\', '/')
    $f = "$ScenDir\$($x.id).json"; Write-LF $f ($sc | ConvertTo-Json -Depth 20); $o = "$OutDir\$($x.id)"
    $a = @('run', '--scenario', $f, '--out', $o, '--hash-every', '1') + $x.flags
    if ($x.state) { $a += @('--save-state', "$RunDir\FXIDLE_regen_state.json", '--state-id', 'idle_warm') }
    & $Cli @a 2>&1 | Out-Null; $code = $LASTEXITCODE
    $same = @(); $dif = @(); foreach ($n in 'trace.csv', 'hashes.csv', 'events.jsonl', 'ops.jsonl') { if ((Get-FileHash "$o\$n").Hash -eq (Get-FileHash "$($x.ref)\out\$($x.id)\$n").Hash) { $same += $n } else { $dif += $n } }
    $rk = Get-Keys "$($x.ref)\out\$($x.id)\run.json" "$o\run.json"
    $txt = "exit $code; identical: $($same -join ', '); differing: $(if ($dif) { $dif -join ', ' } else { 'none' }); run.json keys differing: $($rk -join ', ')"
    $ok = $code -eq 0 -and $dif.Count -eq 0
    if ($x.state) {
        $sk = Get-Keys "$R2\FXIDLE_regen_state.json" "$RunDir\FXIDLE_regen_state.json"; $st = Get-Content "$RunDir\FXIDLE_regen_state.json" -Raw | ConvertFrom-Json; $pk = Get-Content "$PkgL\states\idle_warm.json" -Raw | ConvertFrom-Json
        $pkKeys = @($st.PSObject.Properties.Name | Where-Object { $_ -notin 'package_hash', 'provenance', 'description', 'id', 'state_id', 'created', 'generator', 'package' -and (($st.$_ | ConvertTo-Json -Compress -Depth 10) -ne ($pk.$_ | ConvertTo-Json -Compress -Depth 10)) })
        $txt += "; regenerated state vs rev-2 regenerated state, keys differing: $($sk -join ', '); vs the packaged idle_warm, state fields differing (identity/provenance fields excluded): $(if ($pkKeys) { $pkKeys -join ', ' } else { 'none' })"
        $ok = $ok -and $pkKeys.Count -eq 0
    }
    Add-Result 'V-BI4' $x.id "freeze-4 code on the live package: trace, hashes, events, ops byte-identical to $(Split-Path $x.ref -Leaf); only run.json identity fields differ" $txt 'exact' (PF $ok) "out/$($x.id)" "scenario package $old -> inputs copy"
}
Save-Results 'results_byteid4.json'
