#Requires -PSEdition Desktop
param([string]$Compiler = 'D:\AI\Tools\LLVM-MinGW\llvm-mingw-20260908-ucrt-x86_64\bin\clang.exe')
$ErrorActionPreference = 'Stop'
$temporary = "D:\AI\Temp\Q-Souls-2\$(Split-Path -Leaf (Split-Path -Parent $PSScriptRoot))\save-extension-tests"
New-Item -ItemType Directory -Path $temporary -Force | Out-Null
$fixture = Join-Path $temporary ([Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $fixture -Force | Out-Null
$test = Join-Path $temporary 'Test-SaveExtension.exe'
& $Compiler --target=x86_64-w64-mingw32 -O2 -Wall -Wextra -Werror (Join-Path $PSScriptRoot 'Test-SaveExtension.c') -municode -o $test
if ($LASTEXITCODE -ne 0) { throw 'Save extension test build failed.' }
& $test 'D:\Games\Steam\steamapps\common\Dark Souls II Scholar of the First Sin\Game\DarkSoulsII.exe' $fixture
if ($LASTEXITCODE -ne 0) { throw 'Save extension tests failed.' }
