$ErrorActionPreference = "Stop"

$root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
Set-Location $root

& .\build.ps1

& .\build\module_tests.exe *> build\module_tests_output.log
if ($LASTEXITCODE -ne 0) {
    Get-Content build\module_tests_output.log
    throw "Module tests failed."
}

& .\build\shield_mc.exe --auto *> build\auto_run_output.log
if ($LASTEXITCODE -ne 0) {
    Get-Content build\auto_run_output.log
    throw "Automatic demonstration failed."
}

$requiredFiles = @(
    "transmit_result.csv",
    "converge.csv",
    "lcg_report.txt"
)

foreach ($file in $requiredFiles) {
    if (-not (Test-Path $file)) {
        throw "M11 output check failed: $file is missing."
    }
}

$transmitRows = (Get-Content transmit_result.csv).Count - 1
$convergeRows = (Get-Content converge.csv).Count - 1
if ($transmitRows -lt 1) {
    throw "M11 output check failed: transmit_result.csv has no data."
}
if ($convergeRows -ne 10) {
    throw "M11 output check failed: converge.csv must contain 10 batches."
}

$forbidden = rg -n "\brand\s*\(|\bsrand\s*\(" src include 2>$null
if ($LASTEXITCODE -eq 0) {
    throw "Forbidden rand()/srand() call detected: $forbidden"
}

$passes = Select-String -Path build\module_tests_output.log -Pattern "^PASS " |
    Measure-Object

Write-Host "PASS M11 result files: transmit_result.csv ($transmitRows data rows)"
Write-Host "PASS M11 result files: converge.csv ($convergeRows data rows)"
Write-Host "PASS M11 result files: lcg_report.txt"
Write-Host "PASS global rule: no rand()/srand()"
Write-Host "All checks passed. Grouped module test groups: $($passes.Count)."
