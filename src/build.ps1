
param(
    [string]$Compiler = "zig.exe",
    [string]$BuildDir = (Join-Path $PSScriptRoot "build"),
    [string]$Output = (Join-Path $PSScriptRoot "..\Xyz Corp.exe"),
    [switch]$CoreOnly,
    [switch]$CleanBuild
)
$ErrorActionPreference = "Stop"
if (-not (Test-Path -LiteralPath $BuildDir)) {
    New-Item -ItemType Directory -Path $BuildDir | Out-Null
}
$BuildDir = (Resolve-Path -LiteralPath $BuildDir).Path
$Compiler = (Get-Command $Compiler -CommandType Application).Source
$Output = [IO.Path]::GetFullPath($Output)
$flags = @("-std=c++20","-O2","-g0",
    "-DIMGUI_IMPL_WIN32_DISABLE_GAMEPAD","-DIMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS",
    "-DIMGUI_DISABLE_OBSOLETE_FUNCTIONS","-DIMGUI_DISABLE_WIN32_DEFAULT_IME_FUNCTIONS",
    "-DUNICODE","-D_UNICODE","-DNOMINMAX","-D_WIN32_WINNT=0x0a00",
    "-Ivendor/imgui","-Ivendor/imgui/backends")
$vendor = @("imgui", "imgui_draw", "imgui_widgets", "imgui_tables", "backends/imgui_impl_win32", "backends/imgui_impl_dx11")
Push-Location -LiteralPath $PSScriptRoot
try {
    $units = @($vendor | ForEach-Object { "vendor/imgui/$_.cpp" })
    if (-not $CoreOnly) { $units += @("interface.cpp", "desktop.cpp") }
    $objects = @()
    $coreInputs = @((Get-Item -LiteralPath ".\build.ps1")) + @(Get-ChildItem -Path "vendor\imgui" -Recurse -Filter "*.h")
    foreach ($file in $units) {
        $obj = Join-Path $BuildDir (([IO.Path]::GetFileNameWithoutExtension($file)) + ".obj")
        $objects += $obj
        $inputs = $coreInputs + @((Get-Item -LiteralPath $file))
        if ($file -notlike "vendor/*") { $inputs += @(Get-ChildItem -Path . -Filter "*.hpp") }
        if ($CleanBuild -or !(Test-Path -LiteralPath $obj) -or ($inputs | Where-Object { $_.LastWriteTimeUtc -gt (Get-Item -LiteralPath $obj).LastWriteTimeUtc })) {
            Write-Host "Compiling $file"
            & $Compiler c++ @flags -c $file -o $obj
            if ($LASTEXITCODE -ne 0) { throw "Compilation failed for $file" }
        }
    }
    if (!$CoreOnly) {
        $res = Join-Path $BuildDir "assets.res"
        $resourceInputs = @((Get-Item -LiteralPath "assets.rc")) + @(Get-ChildItem -Path "assets")
        if ($CleanBuild -or !(Test-Path -LiteralPath $res) -or ($resourceInputs | Where-Object { $_.LastWriteTimeUtc -gt (Get-Item -LiteralPath $res).LastWriteTimeUtc })) {
            & $Compiler rc /fo $res assets.rc
            if ($LASTEXITCODE -ne 0) { throw "Resource compiler error" }
        }
        Write-Host "Linking $Output"
        & $Compiler c++ -O2 -g0 -s @objects $res "-Wl,--subsystem,windows" -ld3d11 -ld3dcompiler_47 -ldxgi -ldcomp -ldwmapi -luser32 -lgdi32 -lole32 -luuid -lwindowscodecs -limm32 -lwinhttp -o $Output
        if ($LASTEXITCODE -ne 0) { throw "Link failed" }
        Write-Host "Done."
    }
} finally { Pop-Location }
