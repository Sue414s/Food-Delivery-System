$ErrorActionPreference = "Stop"

$env:PATH = "D:\msys2\mingw64\bin;$env:PATH"
$env:QT_PLUGIN_PATH = "D:\msys2\mingw64\share\qt6\plugins"
$env:QT_QPA_PLATFORM = "offscreen"
$build = Join-Path $env:TEMP "food-delivery-build"
ctest --test-dir $build --output-on-failure
