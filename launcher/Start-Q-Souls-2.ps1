#Requires -PSEdition Desktop
param([switch]$CheckOnly, [ValidateSet('Auto', 'Enabled', 'Disabled')][string]$CoopMode = 'Auto', [ValidatePattern('^[a-zA-Z0-9]{1,120}$')][string]$SaveExtension)

$ErrorActionPreference = 'Stop'

try {
    $steamPath = (Get-ItemProperty -LiteralPath 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue).SteamPath
    if (-not $steamPath) {
        $steamPath = (Get-ItemProperty -LiteralPath 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam' -ErrorAction SilentlyContinue).InstallPath
    }
    if (-not $steamPath -or -not (Test-Path -LiteralPath $steamPath -PathType Container)) {
        throw 'Steam was not found in its installation records. Install Steam and sign in first.'
    }

    $libraries = @($steamPath)
    $libraryFile = Join-Path $steamPath 'steamapps\libraryfolders.vdf'
    if (Test-Path -LiteralPath $libraryFile -PathType Leaf) {
        $libraryText = Get-Content -LiteralPath $libraryFile -Raw
        foreach ($match in [regex]::Matches($libraryText, '"path"\s+"([^"]+)"')) {
            $libraries += $match.Groups[1].Value.Replace('\\', '\')
        }
    }

    $gamePath = $null
    foreach ($library in ($libraries | Select-Object -Unique)) {
        $manifest = Join-Path $library 'steamapps\appmanifest_335300.acf'
        if (-not (Test-Path -LiteralPath $manifest -PathType Leaf)) { continue }
        $manifestText = Get-Content -LiteralPath $manifest -Raw
        $installDir = [regex]::Match($manifestText, '"installdir"\s+"([^"]+)"')
        if (-not $installDir.Success) { continue }
        $candidate = Join-Path (Join-Path (Join-Path $library 'steamapps\common') $installDir.Groups[1].Value) 'Game'
        if (Test-Path -LiteralPath (Join-Path $candidate 'DarkSoulsII.exe') -PathType Leaf) {
            $gamePath = $candidate
            break
        }
    }

    if (-not $gamePath) {
        throw 'Dark Souls II: Scholar of the First Sin was not found in Steam installation records. Install it through Steam or provide its correct path.'
    }
    Write-Host "Steam: $steamPath"
    Write-Host "Game:  $gamePath"
    if (-not (Get-Process -Name steam -ErrorAction SilentlyContinue)) {
        if ($CheckOnly) { Write-Host 'Steam is not running; start it and sign in before playing.' }
        else { throw 'Start Steam and sign in, then run this launcher again.' }
    }
    if (-not $CheckOnly -and (Get-Process -Name DarkSoulsII -ErrorAction SilentlyContinue)) {
        throw 'Close Dark Souls II: Scholar of the First Sin before using this launcher.'
    }
    $repository = Split-Path -Parent $PSScriptRoot
    $runtime = Join-Path $repository 'runtime\QSoulsRuntime.dll'
    $dlls = @($runtime)
    $optionalRoot = Join-Path $repository 'SeamlessCoop_here'
    $packageFiles = @(Get-ChildItem -LiteralPath $optionalRoot -Force -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -ne '.gitkeep' })
    $useSeamless = $CoopMode -eq 'Enabled' -or ($CoopMode -eq 'Auto' -and $packageFiles.Count -gt 0)
    if ($useSeamless) {
        foreach ($required in @('SeamlessCoop\ds2sc.dll', 'SeamlessCoop\ds2sc_settings.ini', 'SeamlessCoop\locale\english.json')) {
            if (-not (Test-Path -LiteralPath (Join-Path $optionalRoot $required) -PathType Leaf)) {
                throw "Incomplete Seamless Co-op package: missing $required. Extract the entire Nexus download into SeamlessCoop_here."
            }
        }
        $dlls += Join-Path $optionalRoot 'SeamlessCoop\ds2sc.dll'
        Write-Host 'Mode: Q-Souls-2 + Seamless Co-op'
    }
    else { Write-Host 'Mode: Q-Souls-2' }
    $controllerHelper = $false
    $eldenRingInputs = $true
    $properFullscreen = $false
    $helperSettingsPath = Join-Path $repository '.local\launcher.xml'
    if (Test-Path -LiteralPath $helperSettingsPath -PathType Leaf) {
        [xml]$helperSettings = Get-Content -LiteralPath $helperSettingsPath -Raw
        $controllerHelper = $helperSettings.LauncherSettings.ControllerHelper -eq 'true'
        $eldenRingInputs = $helperSettings.LauncherSettings.EldenRingInputs -ne 'false'
        $properFullscreen = $helperSettings.LauncherSettings.ProperFullscreen -eq 'true'
    }
    if (-not $SaveExtension) {
        $SaveExtension = 'sl2'
        $settingsPath = Join-Path $repository '.local\launcher.xml'
        if (Test-Path -LiteralPath $settingsPath -PathType Leaf) {
            [xml]$settings = Get-Content -LiteralPath $settingsPath -Raw
            if ($settings.LauncherSettings.SaveMode -eq 'co2') { $SaveExtension = 'co2' }
            elseif ($settings.LauncherSettings.SaveMode -eq 'custom') { $SaveExtension = [string]$settings.LauncherSettings.CustomSaveExtension }
        }
    }
    if ($SaveExtension -notmatch '^[a-zA-Z0-9]{1,120}$') { throw 'Enter a save extension using 1 to 120 letters or numbers after the dot.' }
    if ($useSeamless) {
        $ini = Get-Content -LiteralPath (Join-Path $optionalRoot 'SeamlessCoop\ds2sc_settings.ini') -Raw
        $saveSection = [regex]::Match($ini, '(?ims)^\s*\[SAVE\][^\r\n]*\r?\n(?<body>.*?)(?=^\s*\[|\z)')
        $extensionMatch = [regex]::Match($saveSection.Groups['body'].Value, '(?im)^[ \t]*save_file_extension[ \t]*=[ \t]*([a-z0-9]{1,120})[ \t]*\r?$')
        if (-not $extensionMatch.Success -or $extensionMatch.Groups[1].Value -cne $SaveExtension.ToUpperInvariant()) {
            if ($CheckOnly) { Write-Host "Seamless save extension needs to be saved as .$($SaveExtension.ToUpperInvariant()) in the launcher." }
            else { throw 'Save the selected extension in the launcher before playing.' }
        }
    }
    Write-Host "Save file: DS2SOFS0000.$SaveExtension"
    foreach ($required in @($runtime, (Join-Path $repository 'VERSION.txt'), (Join-Path $repository 'assets\audio\title-theme.wav'))) {
        if (-not (Test-Path -LiteralPath $required -PathType Leaf)) { throw "Missing required mod file: $required" }
    }
    if ($CheckOnly) { Write-Host 'Checks passed; game not launched.'; exit 0 }

    Add-Type -Path (Join-Path $PSScriptRoot 'ExternalModLauncher.cs')
    $workingDirectory = $gamePath
    if ($useSeamless) {
        $runtimeRoot = Join-Path $repository '.local\game'
        . (Join-Path $PSScriptRoot 'Initialize-SeamlessRuntime.ps1')
        Initialize-SeamlessRuntime -OptionalRoot $optionalRoot -RuntimeRoot $runtimeRoot
        $assetDirectories = @(Get-ChildItem -LiteralPath $gamePath -Directory |
            Where-Object { $_.Name -ne 'SeamlessCoop' })
        foreach ($directory in $assetDirectories) {
            $linkPath = Join-Path $runtimeRoot $directory.Name
            if (Test-Path -LiteralPath $linkPath) {
                $existing = Get-Item -LiteralPath $linkPath -Force
                if ($existing.LinkType -ne 'Junction' -or
                    [IO.Path]::GetFullPath([string]$existing.Target[0]) -ne [IO.Path]::GetFullPath($directory.FullName)) {
                    throw "Unexpected runtime asset path: $linkPath. Move .local aside and retry."
                }
            }
            else { New-Item -ItemType Junction -Path $linkPath -Target $directory.FullName | Out-Null }
        }
        $sameVolume = [IO.Path]::GetPathRoot([IO.Path]::GetFullPath($runtimeRoot)) -ieq [IO.Path]::GetPathRoot([IO.Path]::GetFullPath($gamePath))
        $assetFiles = @(Get-ChildItem -LiteralPath $gamePath -File |
            Where-Object { $_.Extension -in @('.bdt', '.bhd', '.pem', '.dcx') })
        $trySymlink = -not $sameVolume
        foreach ($file in $assetFiles) {
            $linkPath = Join-Path $runtimeRoot $file.Name
            if (Test-Path -LiteralPath $linkPath) {
                $existing = Get-Item -LiteralPath $linkPath -Force
                if ($existing.LinkType -notin @('HardLink', 'SymbolicLink')) {
                    throw "Unexpected runtime asset file: $linkPath. Move .local aside and retry."
                }
                Remove-Item -LiteralPath $linkPath -Force
            }
            if ($sameVolume) {
                New-Item -ItemType HardLink -Path $linkPath -Target $file.FullName | Out-Null
            }
            elseif ($trySymlink) {
                try { New-Item -ItemType SymbolicLink -Path $linkPath -Target $file.FullName | Out-Null }
                catch {
                    $trySymlink = $false
                    Write-Host 'Note: cross-drive file symlinks are unavailable; relying on game executable path.'
                }
            }
        }
        $workingDirectory = $runtimeRoot
    }
    $previousAppId = $env:SteamAppId
    $previousGameId = $env:SteamGameId
    $previousSeamless = $env:QSOULS_SEAMLESS
    $previousExtension = $env:QSOULS_SAVE_EXTENSION
    $previousSaveRoot = $env:QSOULS_SAVE_ROOT
    $previousControllerHelper = $env:QSOULS_CONTROLLER_HELPER
    $previousEldenRing = $env:QSOULS_ELDEN_RING_INPUTS
    $previousProperFullscreen = $env:QSOULS_PROPER_FULLSCREEN
    try {
        $env:QSOULS_CONTROLLER_HELPER = if ($controllerHelper) { '1' } else { '0' }
        $env:QSOULS_ELDEN_RING_INPUTS = if ($eldenRingInputs) { '1' } else { '0' }
        $env:QSOULS_PROPER_FULLSCREEN = if ($properFullscreen) { '1' } else { '0' }
        $env:SteamAppId = '335300'
        $env:SteamGameId = '335300'
        $env:QSOULS_SEAMLESS = if ($useSeamless) { '1' } else { '0' }
        $env:QSOULS_SAVE_EXTENSION = $SaveExtension
        $env:QSOULS_SAVE_ROOT = Join-Path ([Environment]::GetFolderPath('ApplicationData')) 'DarkSoulsII'
        $gameId = [ExternalModLauncher]::Launch((Join-Path $gamePath 'DarkSoulsII.exe'), $workingDirectory, [string[]]$dlls)
        Write-Host "Mod loaded. Game process: $gameId"
    }
    finally {
        $env:SteamAppId = $previousAppId
        $env:SteamGameId = $previousGameId
        $env:QSOULS_SEAMLESS = $previousSeamless
        $env:QSOULS_SAVE_EXTENSION = $previousExtension
        $env:QSOULS_SAVE_ROOT = $previousSaveRoot
        $env:QSOULS_CONTROLLER_HELPER = $previousControllerHelper
        $env:QSOULS_ELDEN_RING_INPUTS = $previousEldenRing
        $env:QSOULS_PROPER_FULLSCREEN = $previousProperFullscreen
    }
    exit 0
}
catch {
    Write-Host $_.Exception.Message -ForegroundColor Red
    exit 1
}
