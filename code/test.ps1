$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "scripts\qt-env.ps1")
$null = Set-QtEnvironment
$env:QT_QPA_PLATFORM = "offscreen"
$build = Get-BuildDir $PSScriptRoot
ctest --test-dir $build --output-on-failure
