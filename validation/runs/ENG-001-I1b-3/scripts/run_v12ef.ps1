# ENG-001 V-12 e, f (cases draft 2.10 / ENG-001-V11; C2.15 §7, C2.20, C2.21). validation_engineer. Not production code.
. "$PSScriptRoot\lib1b.ps1"
$Ref = "$Root\validation\runs\ENG-001-I1a-2"
# f precondition: kinematic/event parameter values equal those of the VR1a-2 params file (1701f76e, commit b11dcc8)
$ids = 'cylinders', 'stroke', 'rod_length', 'firing_order', 'firing_tdc_offsets', 'cam_ratio', 'intake_open', 'intake_cam_duration', 'intake_valve_lift', 'exhaust_open', 'exhaust_cam_duration', 'exhaust_valve_lift', 'spark_advance_idle'
$old = (& git -C $Root show b11dcc8:data/BNR34.engine.params.json) -join "`n" | ConvertFrom-Json; $new = Get-Content $Params -Raw | ConvertFrom-Json
$diff = @($ids | Where-Object { $i = $_; (($old.parameters | ? id -eq $i).value | ConvertTo-Json -Compress) -ne (($new.parameters | ? id -eq $i).value | ConvertTo-Json -Compress) })
$pre = $diff.Count -eq 0
# f: rerun every VR1a-2 scenario run with its recorded options
$cmp = @(); $hdrBad = @()
$gate = 'format', 'package_id', 'initial_state_id', 'initial_state_hash', 'dt', 'seed', 'hash_layout', 'n_sub', 'n_sub_source', 'test_switches', 'start_tick'
foreach ($rj in Get-ChildItem "$Ref\out" -Recurse -Filter run.json) {
    $r0 = Get-Content $rj.FullName -Raw | ConvertFrom-Json; if (-not $r0.command_line -or $r0.command_line -notmatch ' run ') { continue }
    $id = $rj.Directory.Name; $o = "$OutDir\V12f\$id"; if (Test-Path $o) { Remove-Item -Recurse -Force $o }
    # Rebuild the command: the scenario is copied with its test-package path pointed at the frozen snapshot's
    # core/tests (the compiled test-package root), --out and --record go to this run folder; other options unchanged.
    $parts = @(($r0.command_line -split ' (?=--)') | Select-Object -Skip 1)
    $argl = @()
    foreach ($p in $parts) { $kv = $p -split ' ', 2; $k = $kv[0]; $v = if ($kv.Count -gt 1) { $kv[1] } else { $null }
        if ($k -eq '--scenario') { $sj = Get-Content $v -Raw | ConvertFrom-Json
            if ($sj.package -match 'core/tests/packages/(.+)$') { $sj.package = "$PkgDir/$($Matches[1])" }
            $v = "$ScenDir\V12f_$id.json"; Write-LF $v ($sj | ConvertTo-Json -Depth 30) }
        elseif ($k -eq '--out') { $v = $o } elseif ($k -eq '--record') { $v = "$o\recording.jsonl" }
        elseif ($k -eq '--package' -and $v -match 'core/tests/packages/(.+)$') { $v = "$PkgDir/$($Matches[1])" }
        $argl += $k; if ($null -ne $v) { $argl += $v } }
    $exe = if ($r0.test_components -eq 'OFF') { $CliOff } else { $Cli }
    $null = & $exe run @argl 2>&1; $code = $LASTEXITCODE
    $same = @('hashes.csv', 'events.jsonl') | Where-Object { (Test-Path "$($rj.DirectoryName)\$_") -and ((Get-FileHash "$($rj.DirectoryName)\$_").Hash -ne (Get-FileHash "$o\$_" -ErrorAction SilentlyContinue).Hash) }
    $tr0 = @(Get-Content "$($rj.DirectoryName)\trace.csv" | ForEach-Object { ($_ -split ',')[0..13] -join ',' }); $tr1 = @(Get-Content "$o\trace.csv" | ForEach-Object { ($_ -split ',')[0..13] -join ',' })
    $trOk = ($tr0 -join "`n") -eq ($tr1 -join "`n")
    $cmp += [pscustomobject]@{ id = $id; exit = $code; files_differ = ($same -join ','); trace_ok = $trOk }
    if (Test-Path "$($rj.DirectoryName)\recording.jsonl") {
        $h0 = Get-Content "$($rj.DirectoryName)\recording.jsonl" -TotalCount 1 | ConvertFrom-Json; $h1 = Get-Content "$o\recording.jsonl" -TotalCount 1 | ConvertFrom-Json
        foreach ($k in $gate) { if (($h0.$k | ConvertTo-Json -Compress) -ne ($h1.$k | ConvertTo-Json -Compress)) { $hdrBad += "$id $k" } }
        if ("$($h0.format_version)".Split('.')[0] -ne "$($h1.format_version)".Split('.')[0]) { $hdrBad += "$id format_version major" }
    }
}
Write-LF "$RunDir\V12f_compare.json" ($cmp | ConvertTo-Json -Depth 4)
$bad = @($cmp | Where-Object { $_.files_differ -or -not $_.trace_ok })
$res = if (-not $pre) { 'INCONCLUSIVE' } else { PF ($bad.Count -eq 0 -and $hdrBad.Count -eq 0) }
Add-Result 'V-12' 'f' 'every VR1a-2 run reproduced: per-tick H, trace (first 14 columns), events identical; gated header fields of both recordings identical' "precondition differing ids: $($diff -join ',') ; runs $($cmp.Count), differing $($bad.Count) ($(($bad | % id) -join ',')); header differences: $($hdrBad -join '; ')" 'exact' $res 'V12f_compare.json, out/V12f/' 'V-07 replay variants from the new recording: run_v07.ps1 (to be written from the I1a run_core.ps1 V-07 block).'
# e: header check order (C2.20)
$rec = "$Ref\out\V07_headless\recording.jsonl"; $lines = Get-Content $rec
$l2 = @(foreach ($ln in $lines) { $o = $ln | ConvertFrom-Json; if ($o.PSObject.Properties.Name -contains 'hash_layout') { $o.hash_layout = 2 }; $o | ConvertTo-Json -Compress -Depth 6 })
New-Item -ItemType Directory -Force "$OutDir\V12e" | Out-Null; Write-LF "$OutDir\V12e\recording_layout2.jsonl" $l2
$m1 = & $Cli replay --package $PkgB --replay $rec 2>&1; $c1 = $LASTEXITCODE
$m2 = & $Cli replay --package $PkgT --replay "$OutDir\V12e\recording_layout2.jsonl" 2>&1; $c2 = $LASTEXITCODE
$m3 = & $Cli replay --package $PkgT --replay $rec 2>&1; $c3 = $LASTEXITCODE
$dT = Get-Describe $PkgT; $dB = Get-Describe $PkgB
Write-LF "$OutDir\V12e\refusals.txt" @("(i) exit $c1 $m1", "(ii) exit $c2 $m2", "(iii) exit $c3 $m3", "(iv) layouts $($dT.json.hash_layout) $($dB.json.hash_layout)")
# C2.21: the refusal lists every failed check in C2.20 order; gate the first listed reason and the order.
$order = @(@{ k = 'format'; re = '^format (differs|is)' }, @{ k = 'format_version'; re = 'format.version' }, @{ k = 'core major'; re = 'core (major|version)' }, @{ k = 'package_id'; re = 'package.id' }, @{ k = 'hash_layout'; re = 'hash.layout' }, @{ k = 'package major'; re = 'package major' }, @{ k = 'package_hash'; re = 'package hash' })
function Get-Refused($m) { $t = "$m"; $a = $t.IndexOf('{'); try { @(($t.Substring($a) | ConvertFrom-Json).refused) } catch { @() } }
function Get-Idx([string]$reason) { for ($q = 0; $q -lt $order.Count; $q++) { if ($reason -match $order[$q].re) { return $q } }; return -1 }
function Test-Ref($m, [string]$first, [string[]]$names) {
    $l = @(Get-Refused $m); $idx = @($l | ForEach-Object { Get-Idx $_ }); $sorted = (($idx | Sort-Object) -join ',') -eq ($idx -join ',') -and $idx -notcontains -1
    $firstOk = $l.Count -gt 0 -and $order[$idx[0]].k -eq $first -and @($names | Where-Object { $l[0] -notmatch [regex]::Escape($_) }).Count -eq 0
    [pscustomobject]@{ ok = $firstOk -and $sorted; txt = "listed $($l.Count): [$(($l | ForEach-Object { $_ }) -join ' | ')]; first $(if ($l.Count) { $order[$idx[0]].k }); in C2.20 order $sorted" }
}
$h0 = Get-Content $rec -TotalCount 1 | ConvertFrom-Json
$e1 = Test-Ref $m1 'package_id' @('test_prescribed', 'bnr34_vspec2_2000')
$e2 = Test-Ref $m2 'hash_layout' @('2', '1')
$e3 = Test-Ref $m3 'package_hash' @($h0.package_hash, $dT.json.package.hash)
$ok = $c1 -eq 3 -and $c2 -eq 3 -and $c3 -eq 3 -and $e1.ok -and $e2.ok -and $e3.ok -and $dT.json.hash_layout -eq 1 -and $dB.json.hash_layout -eq 2
Add-Result 'V-12' 'e' 'exit 3; first listed reason (i) package_id naming both ids, (ii) hash_layout naming 2 and 1, (iii) package_hash naming both hashes; reasons in C2.20 order (C2.21); (iv) layouts 1 / 2' "(i) exit $c1, $($e1.txt); (ii) exit $c2, $($e2.txt); (iii) exit $c3, $($e3.txt); (iv) $($dT.json.hash_layout)/$($dB.json.hash_layout)" 'exact' (PF $ok) 'out/V12e/' 'The full reason list is reported, not gated (C2.21).'
Save-Results 'results_v12ef.json'
