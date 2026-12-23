#Requires -PSEdition Desktop
param([string]$Compiler = 'D:\AI\Tools\LLVM-MinGW\llvm-mingw-20260908-ucrt-x86_64\bin\clang.exe')
$ErrorActionPreference = 'Stop'
$repository = Split-Path -Parent $PSScriptRoot
if (-not (Test-Path -LiteralPath $Compiler -PathType Leaf)) { throw 'Provide -Compiler with an x64 LLVM-MinGW clang.exe path.' }
$temporary = "D:\AI\Temp\Q-Souls-2\$(Split-Path -Leaf (Split-Path -Parent $PSScriptRoot))\runtime-build"
New-Item -ItemType Directory -Path $temporary -Force | Out-Null
$cppCompiler = Join-Path (Split-Path -Parent $Compiler) 'clang++.exe'
$startupObject = Join-Path $temporary 'RuntimeStartup.o'
& $Compiler --target=x86_64-w64-mingw32 -c -O2 -Wall -Wextra -Werror `
    (Join-Path $repository 'runtime\RuntimeStartup.c') -o $startupObject
if ($LASTEXITCODE -ne 0) { throw 'Runtime compilation failed: RuntimeStartup.c' }
$fpsSources = (Get-ChildItem (Join-Path $PSScriptRoot '..\third_party\ds2-fps-unlock\src\*.cpp')).FullName
& $cppCompiler --target=x86_64-w64-mingw32 -std=c++17 -shared -static -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Werror `
    $startupObject (Join-Path $repository 'runtime\ControllerHelper.cpp') `
    (Join-Path $repository 'runtime\TitleOverlay.cpp') @fpsSources -lgdi32 -ldxguid '-Wl,--no-insert-timestamp' -o (Join-Path $repository 'runtime\QSoulsRuntime.dll')
if ($LASTEXITCODE -ne 0) { throw 'Runtime build failed.' }
