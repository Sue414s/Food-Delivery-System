$ErrorActionPreference = "Stop"

$env:PATH = "D:\msys2\mingw64\bin;$env:PATH"
$env:QT_PLUGIN_PATH = "D:\msys2\mingw64\share\qt6\plugins"
$exe = Join-Path $env:TEMP "food-delivery-build\FoodDelivery.exe"
if (-not (Test-Path -LiteralPath $exe)) {
    Write-Error "尚未构建，请先运行 .\build.ps1"
}
& $exe
