$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "scripts\qt-env.ps1")
$qtRoot = Get-QtRoot
$build = Get-BuildDir $PSScriptRoot

cmake -S $PSScriptRoot -B $build -G Ninja `
    "-DCMAKE_PREFIX_PATH=$qtRoot" `
    -DCMAKE_BUILD_TYPE=Debug
cmake --build $build
Write-Host "Built: $(Join-Path $build 'FoodDelivery.exe')"
