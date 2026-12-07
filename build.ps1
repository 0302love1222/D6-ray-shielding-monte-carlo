$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $root

New-Item -ItemType Directory -Force build | Out-Null

$appSources = Get-ChildItem src\*.c | ForEach-Object { $_.FullName }
$coreSources = Get-ChildItem src\*.c |
    Where-Object { $_.Name -ne "Stu_main.c" } |
    ForEach-Object { $_.FullName }

$commonFlags = @(
    "-std=c99",
    "-Wall",
    "-Wextra",
    "-Wpedantic",
    "-O2",
    "-Iinclude"
)

gcc @commonFlags @appSources -o build\shield_mc.exe -lm
if ($LASTEXITCODE -ne 0) {
    throw "Application build failed."
}

gcc @commonFlags tests\module_tests.c @coreSources -o build\module_tests.exe -lm
if ($LASTEXITCODE -ne 0) {
    throw "Test build failed."
}

Write-Host "Built build\shield_mc.exe"
Write-Host "Built build\module_tests.exe"
