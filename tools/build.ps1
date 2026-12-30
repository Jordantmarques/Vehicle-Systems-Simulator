# Configure, build and test the headless core from PowerShell.
# Usage: pwsh -File tools/build.ps1 [-Config Release] [-BuildDir build/test] [-TestComponents ON|OFF] [-NoTest]
param(
    [string]$Config = "Release",
    [string]$BuildDir = "build/test",
    [ValidateSet("ON", "OFF")][string]$TestComponents = "ON",
    [switch]$NoTest
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot

# Enter the VS 2022 x64 developer environment if cl.exe is not already on PATH.
if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
    $vs = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
    Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
    Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments "-arch=x64 -host_arch=x64" 2>$null | Out-Null
}
foreach ($p in @("C:\Program Files\CMake\bin",
                 "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\Ninja-build.Ninja_Microsoft.Winget.Source_8wekyb3d8bbwe")) {
    if ((Test-Path $p) -and ($env:Path -notlike "*$p*")) { $env:Path = "$p;$env:Path" }
}

$bd = Join-Path $root $BuildDir
cmake -S $root -B $bd -G Ninja "-DCMAKE_BUILD_TYPE=$Config" "-DVSS_TEST_COMPONENTS=$TestComponents"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmake --build $bd
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
if (-not $NoTest -and $TestComponents -eq "ON") {
    ctest --test-dir $bd --output-on-failure
    exit $LASTEXITCODE
}
