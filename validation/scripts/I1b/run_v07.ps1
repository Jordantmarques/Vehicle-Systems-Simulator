# ENG-001 V-07 replay variants in the I1b build (cases draft 2.10 / ENG-001-V11): V-12 f (L-2) on the test package
# from the new I1b recording of IN-TAP-HOLD (out/V12f/V07_headless, made by run_v12ef.ps1), and the I1b rerun of
# V-07 a2/b/c on FX-IDLE (BNR34, layout 2). Port of the I1a run_core.ps1 V-07 a2 block. validation_engineer.
. "$PSScriptRoot\lib1b.ps1"
$repVariants = @(@{ id = 'headless'; a = @() }, @{ id = 'fps30'; a = @('--fps', '30') }, @{ id = 'fps60'; a = @('--fps', '60') }, @{ id = 'fps144'; a = @('--fps', '144') },
    @{ id = 'uncapped'; a = @('--uncapped') }, @{ id = 'jitter'; a = @('--jitter-ms', '5,50', '--jitter-seed', '1') },
    @{ id = 'fps60_rate0.1'; a = @('--fps', '60', '--rate', '0.1') }, @{ id = 'jitter_rate0.1'; a = @('--jitter-ms', '5,50', '--jitter-seed', '1', '--rate', '0.1') })
function Test-Replays([string]$tag, [string]$pkg, [string]$headDir) {
    $head = @(Import-Csv "$headDir\trace.csv"); $headEv = @(Get-Content "$headDir\events.jsonl" | Where-Object { $_ })
    $rec = "$headDir\recording.jsonl"; $txt = @(); $okA = $true; $okB = $true; $okC = $true
    foreach ($v in $repVariants) {
        $od = "$OutDir\V07_${tag}_replay_$($v.id)"; if (Test-Path $od) { Remove-Item -Recurse -Force $od }
        $null = & $Cli replay --package $pkg --replay $rec --out $od --hash-every 1 @($v.a) 2>&1; $code = $LASTEXITCODE
        $j = Get-Content "$od\replay.json" -Raw | ConvertFrom-Json
        $tr = @(Import-Csv "$od\trace.csv"); $n = [math]::Min($tr.Count, $head.Count); $hb = -1; $tb = -1
        for ($i = 0; $i -lt $n; $i++) {
            if ($hb -lt 0 -and $tr[$i].hash -ne $head[$i].hash) { $hb = $i }
            if ($tb -lt 0 -and ($tr[$i].theta_rev -ne $head[$i].theta_rev -or $tr[$i].theta_frac -ne $head[$i].theta_frac -or $tr[$i].cycle_phase_deg -ne $head[$i].cycle_phase_deg -or [int]$tr[$i].tick -ne [int]$head[$i].tick)) { $tb = $i }
        }
        $ev = @(Get-Content "$od\events.jsonl" | Where-Object { $_ }); $lastTick = [int]$tr[$n - 1].tick
        $hev = @($headEv | Where-Object { ($_ | ConvertFrom-Json).tick -le $lastTick })
        $evb = -1; for ($i = 0; $i -lt [math]::Max($ev.Count, $hev.Count); $i++) { if ($ev[$i] -ne $hev[$i]) { $evb = $i; break } }
        $lenOk = if ($v.id -eq 'headless') { $tr.Count -eq $head.Count } else { $tr.Count -ge 1 }
        $ok = $code -eq 0 -and $hb -lt 0 -and $lenOk
        $okA = $okA -and $ok; $okB = $okB -and $evb -lt 0; $okC = $okC -and $tb -lt 0
        $txt += "$($v.id): exit $code, $($tr.Count) ticks (compared $n), hashes checked $($j.hashes_checked), mismatches $($j.mismatches), first H diff $hb, first theta diff $tb, first event diff $evb"
    }
    [pscustomobject]@{ okA = $okA; okB = $okB; okC = $okC; txt = ($txt -join '; ') }
}
# (1) V-12 f L-2: test package, new I1b recording (layout 1)
$hd = "$OutDir\V12f\V07_headless"
if (-not (Test-Path "$hd\recording.jsonl")) { throw 'run run_v12ef.ps1 first (out/V12f/V07_headless)' }
$t = Test-Replays 'f' $PkgT $hd
Add-Result 'V-12' 'f (V-07 replays)' 'V-07 replay variants (headless, 30/60/144 fps, uncapped, jitter, rate 0.1) of the new I1b IN-TAP-HOLD recording reproduce H, theta and events of its headless run' $t.txt 'exact' (PF ($t.okA -and $t.okB -and $t.okC)) 'out/V07_f_replay_*, out/V12f/V07_headless'
# (2) I1b rerun of V-07 a2, b, c on FX-IDLE (BNR34, layout 2), IN-TAP-HOLD
$tap = New-Inputs @(@(0.0, 'in.accelerator_analog', 0.0), @(0.5, 'in.accelerator_analog', 1.0), @(0.6, 'in.accelerator_analog', 0.0), @(2.0, 'in.accelerator_analog', 0.3), @(4.0, 'in.accelerator_analog', 0.0))
$h = Invoke-B 'V07_b_headless' @{ duration_s = 10; inputs = $tap } -Record
$t = Test-Replays 'b' $PkgB $h.dir
$lay = @($h.trace | Where-Object { $_.hash_layout -ne '2' }).Count
Add-Result 'V-07' 'a2 (I1b)' 'FX-IDLE IN-TAP-HOLD recording: replays (headless, 30/60/144 fps, uncapped, jitter, rate 0.1) reproduce H(k) at every tick; layout 2' "$($t.txt); trace rows not layout 2: $lay" 'exact' (PF ($t.okA -and $lay -eq 0)) 'out/V07_b_headless, out/V07_b_replay_*'
Add-Result 'V-07' 'b (I1b)' 'event logs identical in entries, crossing angles and order (replays vs headless)' "events identical in every replay: $($t.okB)" 'exact' (PF $t.okB) 'out/V07_b_replay_*'
Add-Result 'V-07' 'c (I1b)' 'unwrapped theta identical in every replay' "theta identical in every replay: $($t.okC)" 'exact' (PF $t.okC) 'out/V07_b_replay_*'
Save-Results 'results_v07.json'
