# ENG-001 I1b rerun shim (validation_engineer, 2026-12-30). Not production code.
# Lets copies of the committed I1a scripts (validation/scripts/I1a, unchanged) run on the frozen I1b snapshot (lib1b.ps1)
# for the I1b rerun of every I1a sub-case (cases V11 §3a): package BNR34 (layout 2), FX-IDLE for FX-PRESCRIBED and the
# package's engine_off state for FX-PRESCRIBED-STOPPED. Outputs go to out/rerun/ and scenarios/rerun/. The helper
# functions below lines "I1a lib" are verbatim copies of validation/scripts/I1a/lib.ps1 (lines 41-42 and 50-115),
# except Get-EventModel's default path (the snapshot's data/).
. "$PSScriptRoot\lib1b.ps1"
$ScenDir = "$RunDir\scenarios\rerun"; $OutDir = "$RunDir\out\rerun"; New-Item -ItemType Directory -Force $ScenDir, $OutDir | Out-Null
$Pkg = $PkgB; $Reuse = $false
$StateMap = @{ prescribed = 'idle_warm'; prescribed_stopped = 'engine_off' }
function D([object]$s) { $s = [string]$s; if ($s -eq '') { return [double]::NaN }; return [double]::Parse($s, $Inv) }
function F([double]$x) { return $x.ToString("R", $Inv) }
function Invoke-Scen([string]$id, [hashtable]$sc, [string[]]$extra = @(), [switch]$Record, [switch]$NoTrace) {
    if ($sc.ContainsKey('initial_state') -and $StateMap.ContainsKey($sc.initial_state)) { $sc.initial_state = $StateMap[$sc.initial_state] }
    Invoke-B $id $sc $extra -Record:$Record
}
# ---- I1a lib ----
function Get-Events($run) { return @(Get-Content "$($run.dir)\events.jsonl" | Where-Object { $_ } | ForEach-Object { $_ | ConvertFrom-Json }) }

function Get-P($run) { return [double[]]@($run.trace | ForEach-Object { D $_.p }) }
function Get-Col($run, [string]$c) { return [double[]]@($run.trace | ForEach-Object { D $_.$c }) }
function Get-Hash($run) { return [string[]]@($run.trace | ForEach-Object { $_.hash }) }

# Checks p == v (exact, or within tol) for ticks [a, b). Returns @(ok, first_bad_tick, value)
function Test-PRange([double[]]$p, [int]$a, [int]$b, [double]$v, [double]$tol = 0) {
    for ($k = $a; $k -lt $b; $k++) {
        $ok = if ($tol -eq 0) { $p[$k] -eq $v } else { [math]::Abs($p[$k] - $v) -le $tol }
        if (-not $ok) { return @($false, $k, $p[$k]) }
    }
    return @($true, -1, $null)
}
function Same-Seq([object[]]$x, [object[]]$y) {
    if ($x.Count -ne $y.Count) { return "length $($x.Count) vs $($y.Count)" }
    for ($i = 0; $i -lt $x.Count; $i++) { if ("$($x[$i])" -ne "$($y[$i])") { return "first difference at index $i" } }
    return ''
}
# unwrapped angle compare on (rev, frac); returns -1, 0, 1
function Cmp-Ang([long]$r1, [double]$f1, [long]$r2, [double]$f2) {
    if ($r1 -ne $r2) { return [math]::Sign($r1 - $r2) }
    if ($f1 -eq $f2) { return 0 }
    if ($f1 -lt $f2) { return -1 } else { return 1 }
}

# ---- Event model from data/ (V-05 f, C2.12). Nothing here is taken from the core's reported angles. ----
function Get-EventModel([string]$paramsPath = $Params) {
    $pj = Get-Content $paramsPath -Raw | ConvertFrom-Json
    $v = @{}; foreach ($q in $pj.parameters) { $v[$q.id] = $q.value }
    $fo = @($v['firing_order']); $pos = @{}; for ($i = 0; $i -lt $fo.Count; $i++) { $pos[[int]$fo[$i]] = $i }
    $off = @{}; foreach ($pp in $v['firing_tdc_offsets'].PSObject.Properties) { $off[[int]$pp.Name] = [double]$pp.Value }
    $ph = @{ TDC = @(0.0, 360.0); BDC = @(180.0, 540.0); EVO = @([double]$v['exhaust_open']); EVC = @([double]$v['exhaust_close'])
        IVO = @([double]$v['intake_open']); IVC = @([double]$v['intake_close']); spark = @((720.0 - [double]$v['spark_advance_idle']) % 720.0) }
    return [pscustomobject]@{ pos = $pos; off = $off; phase = $ph; kindOrder = @{ TDC = 0; BDC = 1; EVO = 2; EVC = 3; IVO = 4; IVC = 5; spark = 6 }; firing = $fo; source = $paramsPath }
}
# Groups events by their data-derived absolute nominal angle (720*m + (offset + phase) mod 720). The reported angle only
# selects m and the phase (for TDC/BDC) and must lie within 1e-6 deg of the derived value. Checks: same tick and bitwise
# fraction in a group; firing position then kind order inside it; contiguous seq; groups strictly ordered by (tick, frac).
function Test-EventGroups([object[]]$ev, $M, [string]$id) {
    $probs = [System.Collections.Generic.List[string]]::new(); $groups = [ordered]@{}
    foreach ($e in $ev) {
        $best = $null
        foreach ($p in $M.phase[[string]$e.kind]) {
            $c = ($M.off[[int]$e.cyl] + $p) % 720.0; $cyc = [math]::Round(([double]$e.angle_deg - $c) / 720.0); $abs = 720.0 * $cyc + $c
            if ([math]::Abs([double]$e.angle_deg - $abs) -le 1e-6) { $best = $abs }
        }
        if ($null -eq $best) { $probs.Add("$id seq $($e.seq) cyl $($e.cyl) $($e.kind) at $($e.angle_deg) deg matches no data-derived angle"); continue }
        $key = $best.ToString('R', $Inv)
        if (-not $groups.Contains($key)) { $groups[$key] = [System.Collections.Generic.List[object]]::new() }; $groups[$key].Add($e)
    }
    $sizes = @{ 1 = 0; 2 = 0; 3 = 0 }; $multi = 0; $unequal = 0; $prev = $null
    foreach ($kv in $groups.GetEnumerator()) {
        $g = $kv.Value; $sizes[$g.Count] = 1 + [int]$sizes[$g.Count]
        if ($g.Count -gt 1) { $multi++; $neq = $false
            for ($i = 1; $i -lt $g.Count; $i++) {
                if ($g[$i].tick -ne $g[0].tick -or ([double]$g[$i].frac) -ne ([double]$g[0].frac)) { $neq = $true; $probs.Add("$id simultaneous at $($kv.Key) deg: cyl $($g[$i].cyl) $($g[$i].kind) tick $($g[$i].tick) frac $($g[$i].frac) vs cyl $($g[0].cyl) $($g[0].kind) tick $($g[0].tick) frac $($g[0].frac)") }
                $a0 = $M.pos[[int]$g[$i - 1].cyl] * 10 + $M.kindOrder[[string]$g[$i - 1].kind]; $a1 = $M.pos[[int]$g[$i].cyl] * 10 + $M.kindOrder[[string]$g[$i].kind]
                if ($a1 -le $a0) { $probs.Add("$id tie order at $($kv.Key) deg: cyl $($g[$i-1].cyl) $($g[$i-1].kind) before cyl $($g[$i].cyl) $($g[$i].kind)") }
                if ([int]$g[$i].seq -ne [int]$g[$i - 1].seq + 1) { $probs.Add("$id group at $($kv.Key) deg not contiguous in the log") }
            }
            if ($neq) { $unequal++ } }
        if ($prev) { $c = if ($g[0].tick -ne $prev.tick) { [math]::Sign([int]$g[0].tick - [int]$prev.tick) } else { [math]::Sign([double]$g[0].frac - [double]$prev.frac) }
            if ($c -le 0) { $probs.Add("$id group at $($kv.Key) deg not after the previous group in (tick, frac)") } }
        $prev = $g[0]
    }
    return [pscustomobject]@{ singles = $sizes[1]; pairs = $sizes[2]; triples = $sizes[3]; multi = $multi; unequal = $unequal; problems = $probs }
}
