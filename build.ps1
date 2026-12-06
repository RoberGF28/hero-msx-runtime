# Builds hero.exe into .\bin using the WinLibs MinGW-w64 GCC toolchain and SDL2.
$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$sdl  = Join-Path $root "third_party\SDL2-2.32.10\x86_64-w64-mingw32"
$bin  = Join-Path $root "bin"

# Fetch the SDL2 MinGW development package on first build.
if (-not (Test-Path $sdl)) {
    $tp  = Join-Path $root "third_party"
    $tgz = Join-Path $tp "sdl2.tar.gz"
    New-Item -ItemType Directory -Force $tp | Out-Null
    Write-Host "Downloading SDL2 2.32.10..."
    Invoke-WebRequest "https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-devel-2.32.10-mingw.tar.gz" -OutFile $tgz
    tar -xzf $tgz -C $tp
    Remove-Item $tgz
}

$gpp = (Get-Command g++ -ErrorAction SilentlyContinue).Source
if (-not $gpp) {
    $gpp = Get-ChildItem "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\BrechtSanders.WinLibs*\mingw64\bin\g++.exe" |
           Select-Object -First 1 -ExpandProperty FullName
}
if (-not $gpp) { throw "g++ not found. Install it with: winget install BrechtSanders.WinLibs.POSIX.UCRT" }

New-Item -ItemType Directory -Force $bin | Out-Null
$src = Get-ChildItem (Join-Path $root "src\*.cpp") | ForEach-Object { $_.FullName }

& $gpp -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter `
    -I"$sdl\include\SDL2" @src `
    -L"$sdl\lib" -lmingw32 -lSDL2main -lSDL2 `
    -static-libgcc -static-libstdc++ '-Wl,-Bstatic' -lwinpthread '-Wl,-Bdynamic' -mwindows `
    -o (Join-Path $bin "hero.exe")
if ($LASTEXITCODE -ne 0) { throw "build failed" }

Copy-Item "$sdl\bin\SDL2.dll" $bin -Force
Write-Host "Built $bin\hero.exe"
