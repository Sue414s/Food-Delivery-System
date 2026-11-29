function Get-QtRoot {
    if ($env:QT_ROOT) {
        return (Resolve-Path -LiteralPath $env:QT_ROOT).Path
    }
    $qmake = Get-Command qmake6 -ErrorAction SilentlyContinue
    if (-not $qmake) {
        $qmake = Get-Command qmake -ErrorAction SilentlyContinue
    }
    if (-not $qmake) {
        throw "Qt not found. Add the Qt bin directory to PATH or set QT_ROOT."
    }
    return (& $qmake.Source -query QT_INSTALL_PREFIX).Trim()
}

function Get-BuildDir([string]$SourceDir) {
    if ($env:BUILD_DIR) {
        return [System.IO.Path]::GetFullPath($env:BUILD_DIR)
    }
    $sha = [System.Security.Cryptography.SHA1]::Create()
    $bytes = [System.Text.Encoding]::UTF8.GetBytes($SourceDir)
    $hash = [System.BitConverter]::ToString($sha.ComputeHash($bytes)).Replace("-", "").Substring(0, 8).ToLowerInvariant()
    $sha.Dispose()
    return (Join-Path ([System.IO.Path]::GetTempPath()) "food-delivery-build-$hash")
}

function Set-QtEnvironment {
    $qtRoot = Get-QtRoot
    $qtBin = Join-Path $qtRoot "bin"
    $qtPlugins = Join-Path $qtRoot "share\qt6\plugins"
    $env:PATH = $qtBin + ";" + $env:PATH
    $env:QT_PLUGIN_PATH = $qtPlugins
    return $qtRoot
}
