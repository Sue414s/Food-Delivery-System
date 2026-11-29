$ErrorActionPreference = "Stop"

$build = Join-Path $env:TEMP "food-delivery-build"
cmake -S $PSScriptRoot -B $build -G Ninja `
    -DCMAKE_PREFIX_PATH=D:/msys2/mingw64 `
    -DCMAKE_BUILD_TYPE=Debug
cmake --build $build
Write-Host "Built: $build\FoodDelivery.exe"
