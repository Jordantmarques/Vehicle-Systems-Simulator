# ENG-001 V-14 I1b core rules (cases draft 2.10 / ENG-001-V11; C2.15 §7, C2.17, C2.20, C2.22, C2.23). validation_engineer. Not production code.
. "$PSScriptRoot\lib1b.ps1"
$neg = @{ no_speed_source = 'zero speed sources'; two_speed_sources = 'two speed sources'; declared_mismatch = 'capabilities disagree'; fault_writer = 'sim.fault writer' }
$lines = @()
foreach ($n in 'no_speed_source', 'two_speed_sources', 'declared_mismatch', 'fault_writer', 'dyno_without_mv') {
    $d = Get-Describe "$PkgDir/$n"; $lines += "$n exit $($d.exit): $($d.text)"
    $script:neg_res = $script:neg_res + @([pscustomobject]@{ pkg = $n; exit = $d.exit; msg = $d.text })
}
Write-LF "$RunDir\V14_refusals.txt" $lines
$r = $script:neg_res
$okA = @($r | Where-Object { $_.pkg -notin 'fault_writer', 'dyno_without_mv' -and $_.exit -eq 0 }).Count -eq 0
Add-Result 'V-14' 'a (CLI)' 'three speed-source negative packages refused with the cause named' (($r | Where-Object { $_.pkg -notin 'fault_writer', 'dyno_without_mv' } | ForEach-Object { "$($_.pkg) exit $($_.exit)" }) -join '; ') 'refusal' (PF $okA) 'V14_refusals.txt' 'Message wording checked by reading; the previous-package-kept half is the a (API) line (tool pkgkeep).'
$fw = $r | Where-Object { $_.pkg -eq 'fault_writer' }
Add-Result 'V-14' 'd (CLI)' 'package writing sim.fault refused, naming sim.fault and core.sched' "exit $($fw.exit); names sim.fault $("$($fw.msg)" -match 'sim\.fault'); names core.sched $("$($fw.msg)" -match 'core\.sched')" 'refusal' (PF ($fw.exit -ne 0 -and "$($fw.msg)" -match 'sim\.fault')) 'V14_refusals.txt'
# b: omega clamp
foreach ($x in @(@{ t = ''; a = @() }, @{ t = '_nsub1'; a = @('--n-sub', '1') })) {
    $c = Invoke-B "V14_b$($x.t)" @{ duration_s = 5; inputs = (New-Inputs @(@(0.5, 'in.ignition', 0), @(0.5, 'in.dyno_mode', 1), @(0.5, 'in.dyno_setpoint', 100))) } $x.a
    $neg = 0; $back = 0; $leave = 0; $stopped = $false
    for ($i = 0; $i -lt $c.trace.Count; $i++) { $w = D $c.trace[$i].omega_rad_s; if ($w -lt 0) { $neg++ }
        if ($i -gt 0) { $p = $c.trace[$i - 1]; $q = $c.trace[$i]; if ([int64]$q.theta_rev -lt [int64]$p.theta_rev -or ([int64]$q.theta_rev -eq [int64]$p.theta_rev -and (D $q.theta_frac) -lt (D $p.theta_frac))) { $back++ } }
        if ($stopped -and $w -ne 0) { $leave++ }; if ($w -eq 0) { $stopped = $true } }
    Add-Result 'V-14' "b$($x.t)" 'omega >= 0 every tick; theta non-decreasing; once omega = 0 it stays exactly 0' "omega<0 ticks $neg; theta decreases $back; stopped $stopped; ticks leaving 0 after stop $leave" 'exact' (PF ($neg -eq 0 -and $back -eq 0 -and $stopped -and $leave -eq 0)) "out/V14_b$($x.t)"
}
# c, f: describe
$dT = Get-Describe $PkgT; $dB = Get-Describe $PkgB
Write-LF "$RunDir\V14_describe.txt" @("test package: $($dT.text)", "BNR34: $($dB.text)")
$okC = $dT.json -and $dB.json -and $dT.json.lambda_max -eq 5 -and $dT.json.n_sub -eq 8 -and [math]::Abs($dB.json.lambda_max - 7325.4) -le 1 -and $dB.json.n_sub -eq 8
Add-Result 'V-14' 'c' 'lambda_max 5 s^-1, n_sub 8 (test); |lambda_max - 7325.4| <= 1, n_sub 8 (BNR34)' "test $($dT.json.lambda_max), n_sub $($dT.json.n_sub); BNR34 $($dB.json.lambda_max), n_sub $($dB.json.n_sub)" '1 s^-1' (PF $okC) 'V14_describe.txt'
$keys = 'package', 'components', 'signals', 'n_sub', 'n_sub_source', 'lambda_max', 'hash_layout'
$miss = @(foreach ($j in $dT.json, $dB.json) { $keys | Where-Object { $j.PSObject.Properties.Name -notcontains $_ } })
$okF = $miss.Count -eq 0 -and $dT.json.hash_layout -eq 1 -and $dB.json.hash_layout -eq 2
Add-Result 'V-14' 'f' 'describe parses as JSON with package, components, signals, n_sub, n_sub_source, lambda_max, hash_layout, test switches; layout 1 test, 2 BNR34 (C2.20)' "missing keys: $($miss -join ',') ; layouts $($dT.json.hash_layout)/$($dB.json.hash_layout); top-level keys BNR34: $(($dB.json.PSObject.Properties.Name) -join ',')" 'exact' (PF $okF) 'V14_describe.txt' 'Test-switch key name read from the output by hand.'
# e: pause keeps rate
$e = Invoke-B 'V14_e' @{ ops = @(@{ op = 'advance'; ticks = 100 }, @{ op = 'rate'; value = 0.25 }, @{ op = 'pause' }, @{ op = 'snapshot' }, @{ op = 'frames'; hz = 60; seconds = 1.6667 }, @{ op = 'snapshot' }, @{ op = 'resume' }, @{ op = 'frames'; hz = 60; seconds = 1.0 }, @{ op = 'snapshot' }) }
$s = @($e.ops | Where-Object { $_.op -eq 'snapshot' } | ForEach-Object { $_.snapshot })
$okE = $s.Count -eq 3 -and $s[0].signals.'sim.paused' -eq 1 -and $s[0].signals.'sim.rate' -eq 0.25 -and $s[1].tick -eq $s[0].tick -and $s[1].signals.'sim.rate' -eq 0.25 -and $s[2].signals.'sim.paused' -eq 0 -and $s[2].signals.'sim.rate' -eq 0.25 -and $s[2].tick -gt $s[1].tick
Add-Result 'V-14' 'e' 'paused: sim.paused 1, sim.rate 0.25, no tick; resumed: paused 0, rate 0.25, ticks run' (($s | ForEach-Object { "tick $($_.tick) paused $($_.signals.'sim.paused') rate $($_.signals.'sim.rate')" }) -join '; ') 'exact' (PF $okE) 'out/V14_e'
# g: snapshot set vs ADR §4 table, plus the implementation's ctest
$adr = Get-Content "$Root\architecture\ADR-001_core_architecture.md"
$inT = $false; $tab = [System.Collections.Generic.HashSet[string]]::new()
foreach ($l in $adr) { if ($l -match '^## 4\.') { $inT = $true } elseif ($l -match '^## 5\.') { $inT = $false }
    if ($inT -and $l -match '^\| `') { $cell = ($l -split '\|')[1]; $pre = $null
        # Expand the ADR's compact forms: `engine.W_ind`, `W_fric` (prefix inherited), `x[front, rear]`, `events.*`
        foreach ($m in [regex]::Matches($cell, '`([A-Za-z_][A-Za-z0-9_.]*(\*)?(\[[a-z, ]+\])?)`')) {
            $nm = $m.Groups[1].Value
            if ($nm -match '^([a-z_]+)\.') { $pre = $Matches[1] } elseif ($pre) { $nm = "$pre.$nm" } else { continue }
            if ($nm -match '^(.*)\[([a-z, ]+)\]$') { $b = $Matches[1]; foreach ($el in ($Matches[2] -split ',\s*')) { [void]$tab.Add("$b[$el]") } } else { [void]$tab.Add($nm) } } } }
$g = Invoke-B 'V14_g' @{ ops = @(@{ op = 'advance'; ticks = 10 }, @{ op = 'snapshot' }) }
$snapKeys = @(($g.ops | Where-Object { $_.op -eq 'snapshot' })[0].snapshot.signals.PSObject.Properties.Name)
$onlySnap = @($snapKeys | Where-Object { -not $tab.Contains($_) }); $onlyTab = @($tab | Where-Object { $snapKeys -notcontains $_ })
$ct = & "C:\Program Files\CMake\bin\ctest.exe" --test-dir "$Bld" -R "^test_bnr34$" --output-on-failure 2>&1; $ctOk = $LASTEXITCODE -eq 0
Write-LF "$RunDir\V14_g_ctest.txt" "$($ct -join "`n")"
Add-Result 'V-14' 'g' 'snapshot signal set == ADR §4 signal table; implementation snapshot ctest passes' "snapshot $($snapKeys.Count) signals, table $($tab.Count); only in snapshot: $($onlySnap -join ','); only in table: $($onlyTab -join ','); ctest pass $ctOk" 'exact' (PF ($onlySnap.Count -eq 0 -and $onlyTab.Count -eq 0 -and $ctOk)) 'out/V14_g, V14_g_ctest.txt' 'Table parsed from backticked signal names in the first column of ADR §4 tables.'
# i: C2.22 engine-side components need ice.mean_value
$dw = $r | Where-Object { $_.pkg -eq 'dyno_without_mv' }
$okI = $dw.exit -eq 2 -and "$($dw.msg)" -match 'dyno' -and "$($dw.msg)" -match 'ice\.mean_value'
Add-Result 'V-14' 'i' 'dyno without ice.mean_value refused (exit 2), naming the dyno component and ice.mean_value (C2.22)' "exit $($dw.exit); names dyno $("$($dw.msg)" -match 'dyno'); names ice.mean_value $("$($dw.msg)" -match 'ice\.mean_value')" 'refusal' (PF $okI) 'V14_refusals.txt'
# h: A_min load-time rule 0 < A_min < A0 < A_max (C2.23), through package + parameter copies in the run folder
$hDir = "$RunDir\V14h"; if (Test-Path $hDir) { Remove-Item -Recurse -Force $hDir }
$veh = Get-Content "$Src\packages\bnr34_vspec2_2000\vehicle.json" -Raw
$variants = [ordered]@{ i = @{ id = 'idle_bypass_area_min'; v = 1.87e-5 }; ii = @{ id = 'idle_bypass_area_min'; v = 2.0e-5 }; iii = @{ id = 'idle_bypass_area_min'; v = 0.0 }
    iv = @{ id = 'idle_bypass_area_min'; v = $null }; v = @{ id = $null }; vi = @{ id = 'idle_bypass_area_max'; v = 1.87e-5 } }
$hl = @(); $hres = @{}
foreach ($k in $variants.Keys) {
    $var = $variants[$k]; $pk = "$hDir\$k\packages\bnr34_vspec2_2000"; New-Item -ItemType Directory -Force "$pk\states", "$hDir\$k\data" | Out-Null
    Write-LF "$pk\vehicle.json" $veh; Copy-Item "$Src\packages\bnr34_vspec2_2000\states\*.json" "$pk\states\"
    $pj = Get-Content $Params -Raw | ConvertFrom-Json
    if ($var.id) {
        if ($null -eq $var.v) { $pj.parameters = @($pj.parameters | Where-Object { $_.id -ne $var.id }) }
        else { ($pj.parameters | Where-Object { $_.id -eq $var.id }).value = [double]$var.v }
        Write-LF "$hDir\$k\data\BNR34.engine.params.json" ($pj | ConvertTo-Json -Depth 30)
    } else { Copy-Item $Params "$hDir\$k\data\BNR34.engine.params.json" }
    $d = Get-Describe ($pk -replace '\\', '/'); $hres[$k] = $d; $hl += "($k) $($var.id) = $($var.v): exit $($d.exit): $($d.text)"
}
Write-LF "$RunDir\V14h_refusals.txt" $hl
$rule = { param($t) ($t -match 'idle_bypass_area_(min|base|max)|A_min|A0|A_max') }
$okRef = @('i', 'ii', 'iii', 'vi' | Where-Object { $hres[$_].exit -ne 2 -or -not (& $rule $hres[$_].text) }).Count -eq 0
$okMiss = $hres['iv'].exit -eq 2 -and $hres['iv'].text -match 'idle_bypass_area_min'
$okPos = $hres['v'].exit -eq 0 -and $hres['v'].json
$origHash = $dB.json.package.hash; $copyHash = if ($okPos) { $hres['v'].json.package.hash } else { '' }
Add-Result 'V-14' 'h' '(i) A_min=A0, (ii) A_min>A0, (iii) A_min=0, (vi) A_max=A0 refused (exit 2) naming the parameter and rule 0<A_min<A0<A_max; (iv) missing parameter refused; (v) unchanged copy loads' "$((('i','ii','iii','iv','v','vi') | ForEach-Object { "($_) exit $($hres[$_].exit)" }) -join ', '); messages name the parameter/rule: $okRef; missing named: $okMiss; copy hash $copyHash vs original $origHash (equal $($copyHash -eq $origHash), reported)" 'refusal' (PF ($okRef -and $okMiss -and $okPos)) 'V14h_refusals.txt, V14h/'
# a, d, i (API half): previous package kept after a refused load (tool pkgkeep, built per the header of pkgkeep.cpp)
$pk = "$RunDir\tools\pkgkeep.exe"
if (Test-Path $pk) {
    $pj = (& $pk $PkgDir $PkgB) -join "`n"; $pkCode = $LASTEXITCODE; Write-LF "$RunDir\V14_pkgkeep.json" $pj; $pjo = $pj | ConvertFrom-Json
    foreach ($grp in @(@{ sub = 'a (API)'; n = @('no_speed_source', 'two_speed_sources', 'declared_mismatch') }, @{ sub = 'd (API)'; n = @('fault_writer') }, @{ sub = 'i (API)'; n = @('dyno_without_mv') })) {
        $cs = @($pjo.cases | Where-Object { $grp.n -contains $_.negative })
        $okK = $cs.Count -eq 2 * $grp.n.Count -and @($cs | Where-Object { -not $_.pass }).Count -eq 0
        Add-Result 'V-14' $grp.sub 'after the refused load the previous package (test package and BNR34) stays loaded with the same id and package hash' "$(($cs | ForEach-Object { "$($_.negative) after $($_.previous_id): refused $($_.refused), id $($_.id_after), hash unchanged $($_.hash_unchanged)" }) -join '; ')" 'exact' (PF $okK) 'V14_pkgkeep.json, tools/pkgkeep.exe'
    }
} else { Add-Result 'V-14' 'a/d/i (API)' 'previous package kept' 'pkgkeep.exe not built' 'exact' 'NOT RUN' '' }
Save-Results 'results_v14.json'