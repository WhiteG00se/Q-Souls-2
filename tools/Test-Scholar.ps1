#Requires -PSEdition Desktop
param([string]$Compiler = 'D:\AI\Tools\LLVM-MinGW\llvm-mingw-20260908-ucrt-x86_64\bin\clang.exe')
$ErrorActionPreference = 'Stop'
$temporary = "D:\AI\Temp\Q-Souls-2\$(Split-Path -Leaf (Split-Path -Parent $PSScriptRoot))\scholar-tests"
New-Item -ItemType Directory -Path $temporary -Force | Out-Null
$test = Join-Path $temporary 'Test-Scholar.exe'
$object = Join-Path $temporary 'Test-Scholar.o'
$cpp = Join-Path (Split-Path -Parent $Compiler) 'clang++.exe'
& $Compiler --target=x86_64-w64-mingw32 -O2 -Wall -Wextra -Werror (Join-Path $PSScriptRoot 'Test-Scholar.c') -c -o $object
if ($LASTEXITCODE) { throw 'Scholar test compilation failed.' }
$fpsSources = (Get-ChildItem (Join-Path $PSScriptRoot '..\third_party\ds2-fps-unlock\src\*.cpp')).FullName
& $cpp --target=x86_64-w64-mingw32 -std=c++17 -static -O2 -Wall -Wextra -Werror $object (Join-Path $PSScriptRoot 'Test-Overlay.cpp') -ld3d11 -include (Join-Path $PSScriptRoot ScholarImage.h) @fpsSources -lgdi32 -municode -o $test
if ($LASTEXITCODE) { throw 'Scholar test build failed.' }
foreach ($fullscreen in '0','1') {
    & $test 'D:\Games\Steam\steamapps\common\Dark Souls II Scholar of the First Sin\Game\DarkSoulsII.exe' (Split-Path -Parent $PSScriptRoot) $temporary $fullscreen
    if ($LASTEXITCODE) { throw "Scholar tests failed (fullscreen=$fullscreen)." }
}
