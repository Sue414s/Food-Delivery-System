$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "scripts\qt-env.ps1")
$null = Set-QtEnvironment
Remove-Item Env:QT_QPA_PLATFORM -ErrorAction SilentlyContinue
$exe = Join-Path (Get-BuildDir $PSScriptRoot) "FoodDelivery.exe"
if (-not (Test-Path -LiteralPath $exe)) {
    Write-Error "Not built yet. Run .\build.ps1 first."
}
& $exe
