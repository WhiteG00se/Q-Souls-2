#Requires -PSEdition Desktop
$ErrorActionPreference = 'Stop'
$repository = Split-Path -Parent $PSScriptRoot
$temporary = Join-Path 'D:\AI\Temp\Q-Souls-2\update-tests' ([Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $temporary -Force | Out-Null
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
[void][Reflection.Assembly]::LoadFrom((Join-Path $repository '_launch-Q-Souls-2.exe'))
function Assert($condition, $message) { if (-not $condition) { throw $message } }
function Write-Fixture($path, $text) {
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($path)) | Out-Null
    [IO.File]::WriteAllText($path, $text, (New-Object Text.UTF8Encoding($false)))
}
function Rejected($action, $message) {
    $rejected = $false
    try { & $action } catch { $rejected = $true }
    Assert $rejected $message
}
Assert ([RepositoryUpdates]::Newer('0.9', '0.10')) 'Version comparison is lexical.'
Assert (-not [RepositoryUpdates]::Newer('0.7', '0.4')) 'Version comparison allows downgrade.'
Assert (-not [RepositoryUpdates]::Newer('0.7', '0.7.0')) 'Equivalent versions differ.'
Assert ([RepositoryUpdates]::NormalizeCoopVersion("0.07 0`n>0.08 1`n") -eq '0.0.8') 'Seamless version code decoded incorrectly.'
$hashPath = Join-Path $temporary 'hash.txt'; Write-Fixture $hashPath 'abc'
Assert ([RepositoryUpdates]::BlobHash($hashPath) -eq 'f2ba8f84ab5c1bce84a7b441cb1959cfc7093b7f') 'Git blob hash is incorrect.'
foreach ($path in @('../escape', '/absolute', '.git/config', '.local/launcher.xml', 'SeamlessCoop_here/SeamlessCoop/ds2sc_settings.ini', 'bad:stream', 'CON.txt', 'folder/../escape', 'folder\escape')) {
    Rejected { [void][RepositoryUpdates]::Target($temporary, $path) } "Unsafe path accepted: $path"
}
function New-UpdateFixture($name) {
    $root = Join-Path $temporary $name
    $job = Join-Path $root ('.local\updates\' + [Guid]::NewGuid().ToString('N'))
    $stage = Join-Path $job 'files'
    $files = [Collections.Generic.List[RepoFile]]::new()
    $contents = [ordered]@{
        'data/new.txt' = 'new file'
        'data/old.txt' = 'new content'
        'launcher/Start-Q-Souls-2.ps1' = '# fixture, never executed'
        'runtime/QSoulsRuntime.dll' = 'fixture, never loaded'
        '_launch-Q-Souls-2.exe.config' = '<fixture />'
        '_launch-Q-Souls-2.exe' = 'fixture, never executed'
        'SeamlessCoop_here/.gitkeep' = ''
        'VERSION.txt' = '0.2'
    }
    foreach ($relative in $contents.Keys) {
        $path = Join-Path $stage $relative
        Write-Fixture $path $contents[$relative]
        $file = New-Object RepoFile
        $file.Path = $relative; $file.Sha = [RepositoryUpdates]::BlobHash($path); $file.Size = (Get-Item -LiteralPath $path).Length
        $files.Add($file)
    }
    Write-Fixture (Join-Path $root 'VERSION.txt') '0.1'
    Write-Fixture (Join-Path $root 'data/old.txt') 'original content'
    Write-Fixture (Join-Path $root 'launcher/Start-Q-Souls-2.ps1') '# original launcher'
    Write-Fixture (Join-Path $root '.local/launcher.xml') '<user-settings />'
    Write-Fixture (Join-Path $root 'SeamlessCoop_here/SeamlessCoop/ds2sc_settings.ini') 'user password and settings'
    Write-Fixture (Join-Path $root '.git/config') 'git metadata'
    Write-Fixture (Join-Path $root 'personal-notes.txt') 'user notes'
    $release = New-Object PublishedVersion
    $release.Version = '0.2'; $release.Commit = 'a' * 40; $release.Tree = 'b' * 40; $release.Files = $files
    $plan = New-Object UpdatePlan
    $plan.Repository = $root; $plan.Release = $release
    Write-Fixture (Join-Path $job 'plan.json') ([RepositoryUpdates]::Json().Serialize($plan))
    return @{ Root=$root; Job=$job; Stage=$stage; Release=$release }
}
$fixture = New-UpdateFixture 'success'
$result = [RepositoryUpdates]::Apply($fixture.Job)
Assert ($result.Contains('v0.2')) 'Update did not finish.'
Assert ([IO.File]::ReadAllText((Join-Path $fixture.Root 'data/old.txt')) -eq 'new content') 'Tracked file not updated.'
Assert ([IO.File]::ReadAllText((Join-Path $fixture.Root '.local/launcher.xml')) -eq '<user-settings />') 'Local settings overwritten.'
Assert ([IO.File]::ReadAllText((Join-Path $fixture.Root 'SeamlessCoop_here/SeamlessCoop/ds2sc_settings.ini')) -eq 'user password and settings') 'Optional mod overwritten.'
Assert ([IO.File]::ReadAllText((Join-Path $fixture.Root '.git/config')) -eq 'git metadata') 'Git metadata overwritten.'
Assert ([IO.File]::ReadAllText((Join-Path $fixture.Root 'personal-notes.txt')) -eq 'user notes') 'Untracked file overwritten.'
Assert ([IO.File]::ReadAllText((Join-Path $fixture.Job 'backup/data/old.txt')) -eq 'original content') 'Backup missing original content.'
Assert (Test-Path -LiteralPath (Join-Path $fixture.Root '.local/installed-release.json')) 'Installed snapshot not recorded.'
Assert ([RepositoryUpdates]::VerifySnapshot($fixture.Root, $fixture.Release).Contains('All files match.')) 'Clean verification failed.'
Write-Fixture (Join-Path $fixture.Root 'data/old.txt') 'tampered'
$verification = [RepositoryUpdates]::VerifySnapshot($fixture.Root, $fixture.Release)
Assert ($verification.Contains('Changed: data/old.txt')) 'Verification missed changed file.'
Assert ([IO.File]::ReadAllText((Join-Path $fixture.Root 'data/old.txt')) -eq 'tampered') 'Verification wrote to disk.'
Rejected { [void][RepositoryUpdates]::Apply($fixture.Job) } 'Updater allowed same version again.'
$fixture = New-UpdateFixture 'rollback'
$lock = [IO.File]::Open((Join-Path $fixture.Root 'launcher/Start-Q-Souls-2.ps1'), [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read)
try { Rejected { [void][RepositoryUpdates]::Apply($fixture.Job) } 'Locked-file update unexpectedly succeeded.' } finally { $lock.Dispose() }
Assert ([IO.File]::ReadAllText((Join-Path $fixture.Root 'data/old.txt')) -eq 'original content') 'Rollback did not restore changed file.'
Assert (-not (Test-Path -LiteralPath (Join-Path $fixture.Root 'data/new.txt'))) 'Rollback did not remove new file.'
Assert ([IO.File]::ReadAllText((Join-Path $fixture.Root 'VERSION.txt')) -eq '0.1') 'Failed update changed version.'
$fixture = New-UpdateFixture 'obsolete'
$oldRelease = New-Object PublishedVersion
$oldRelease.Version = '0.1'; $oldRelease.Files = New-Object 'Collections.Generic.List[RepoFile]'
foreach ($name in @('old-unchanged.txt', 'old-customized.txt')) {
    $oldFile = Join-Path $fixture.Root $name; Write-Fixture $oldFile 'published old content'
    $record = New-Object RepoFile; $record.Path = $name; $record.Sha = [RepositoryUpdates]::BlobHash($oldFile)
    $oldRelease.Files.Add($record)
}
Write-Fixture (Join-Path $fixture.Root 'old-customized.txt') 'local user changes'
Write-Fixture (Join-Path $fixture.Root '.local/installed-release.json') ([RepositoryUpdates]::Json().Serialize($oldRelease))
[void][RepositoryUpdates]::Apply($fixture.Job)
Assert (-not (Test-Path -LiteralPath (Join-Path $fixture.Root 'old-unchanged.txt'))) 'Obsolete unchanged tracked file retained.'
Assert ([IO.File]::ReadAllText((Join-Path $fixture.Job 'backup/old-unchanged.txt')) -eq 'published old content') 'Obsolete file not backed up.'
Assert ([IO.File]::ReadAllText((Join-Path $fixture.Root 'old-customized.txt')) -eq 'local user changes') 'Locally changed obsolete file removed.'
$fixture = New-UpdateFixture 'bad-hash'
Write-Fixture (Join-Path $fixture.Stage 'data/old.txt') 'tampered download'
Rejected { [void][RepositoryUpdates]::Apply($fixture.Job) } 'Staged checksum mismatch accepted.'
Assert ([IO.File]::ReadAllText((Join-Path $fixture.Root 'data/old.txt')) -eq 'original content') 'Invalid staged data changed install.'
$fixture = New-UpdateFixture 'zip'
$zipPath = Join-Path $temporary 'repository.zip'
[IO.Compression.ZipFile]::CreateFromDirectory($fixture.Stage, $zipPath, [IO.Compression.CompressionLevel]::Optimal, $true)
$extracted = Join-Path $temporary 'extracted'
[RepositoryUpdates]::Extract($zipPath, $extracted, $fixture.Release)
Assert ([RepositoryUpdates]::VerifySnapshot($extracted, $fixture.Release).Contains('All files match.')) 'Pinned archive extraction failed.'
$badZip = Join-Path $temporary 'bad.zip'
[IO.File]::Copy($zipPath, $badZip)
$archive = [IO.Compression.ZipFile]::Open($badZip, [IO.Compression.ZipArchiveMode]::Update)
try { [void]$archive.CreateEntry('files/../escape.txt') } finally { $archive.Dispose() }
Rejected { [RepositoryUpdates]::Extract($badZip, (Join-Path $temporary 'bad-extracted'), $fixture.Release) } 'Archive traversal accepted.'
# Version recording is tied to the installed DLL hash; replacing it invalidates the record.
$coopRoot = Join-Path $temporary 'coop-version'
Write-Fixture (Join-Path $coopRoot 'SeamlessCoop_here/SeamlessCoop/ds2sc.dll') 'fixture'
[RepositoryUpdates]::RecordCoopVersion($coopRoot, 'Dark Souls II SoTFS - Seamless Co-op v0.0.8 1468 0.0.8 2026-11-16T00-00Z QzM6K2Oz.zip')
Assert ([RepositoryUpdates]::CoopInstalled($coopRoot) -eq 'v0.0.8') 'Installed co-op version was not recorded from Nexus filename.'
Write-Fixture (Join-Path $coopRoot 'SeamlessCoop_here/SeamlessCoop/ds2sc.dll') 'different DLL'
Assert ([RepositoryUpdates]::CoopInstalled($coopRoot) -eq 'Unknown (installed)') 'Stale co-op version record was trusted.'
[RepositoryUpdates]::RecordCoopVersion($coopRoot, 'Seamless-Co-op-1468-0-0-9-123456.zip')
Assert ([RepositoryUpdates]::CoopInstalled($coopRoot) -eq 'v0.0.9') 'Installed co-op version was not recorded from hyphenated Nexus filename.'
# Embedded UTF-16LE DLL version strings are read without loading the DLL.
$embeddedRoot = Join-Path $temporary 'embedded-coop-version'
$embeddedDll = Join-Path $embeddedRoot 'SeamlessCoop_here/SeamlessCoop/ds2sc.dll'
[IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($embeddedDll)) | Out-Null
[IO.File]::WriteAllBytes($embeddedDll, [Text.Encoding]::Unicode.GetBytes("#c[FFFFFFFF]Dark Souls 2 Seamless Co-op v0.0.8 by Yui [ ALPHA VER. ]`0"))
Assert ([RepositoryUpdates]::CoopInstalled($embeddedRoot) -eq 'v0.0.8') 'Embedded DLL version was not detected.'
[IO.File]::WriteAllBytes($embeddedDll, [Text.Encoding]::Unicode.GetBytes("Dark Souls 2 Seamless Co-op v0.0.8 by Yui`0Dark Souls 2 Seamless Co-op v0.0.8 by Yui`0"))
Assert ([RepositoryUpdates]::CoopInstalled($embeddedRoot) -eq 'v0.0.8') 'Duplicate copies of one version were rejected.'
[IO.File]::WriteAllBytes($embeddedDll, [Text.Encoding]::Unicode.GetBytes("Dark Souls 2 Seamless Co-op v0.0.8 by Yui`0Dark Souls 2 Seamless Co-op v0.0.9 by Yui`0"))
Assert ([RepositoryUpdates]::CoopInstalled($embeddedRoot) -eq 'Unknown (installed)') 'Ambiguous embedded versions were guessed.'
[IO.File]::WriteAllBytes($embeddedDll, [Text.Encoding]::Unicode.GetBytes("Unrelated v0.0.8`0"))
Assert ([RepositoryUpdates]::CoopInstalled($embeddedRoot) -eq 'Unknown (installed)') 'Unidentified DLL supplied an embedded mod version.'
# Same-version repairs replace only damaged files, including missing files.
$fixture = New-UpdateFixture 'repair'
foreach ($file in $fixture.Release.Files) {
    $target = Join-Path $fixture.Root $file.Path
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target)) | Out-Null
    [IO.File]::Copy((Join-Path $fixture.Stage $file.Path), $target, $true)
}
Write-Fixture (Join-Path $fixture.Root 'data/old.txt') 'damaged content'
[IO.File]::Delete((Join-Path $fixture.Root 'data/new.txt'))
$plan = [RepositoryUpdates]::Json().Deserialize([IO.File]::ReadAllText((Join-Path $fixture.Job 'plan.json')), [UpdatePlan])
$plan.Repair = $true
Write-Fixture (Join-Path $fixture.Job 'plan.json') ([RepositoryUpdates]::Json().Serialize($plan))
Write-Fixture (Join-Path $fixture.Job 'repository.zip') 'fixture zip'
Assert ([RepositoryUpdates]::DamagedFiles($fixture.Root, $fixture.Release).Count -eq 2) 'Damaged-file detection failed.'
$lock = [IO.File]::Open((Join-Path $fixture.Root '_launch-Q-Souls-2.exe'), [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read)
try { $result = [RepositoryUpdates]::Apply($fixture.Job) } finally { $lock.Dispose() }
Assert ($result.StartsWith('Repaired Q Souls 2 v0.2')) 'Same-version repair not applied.'
Assert ([RepositoryUpdates]::DamagedFiles($fixture.Root, $fixture.Release).Count -eq 0) 'Repair left damaged files.'
Assert (-not (Test-Path -LiteralPath (Join-Path $fixture.Job 'backup/_launch-Q-Souls-2.exe'))) 'Repair replaced an unchanged launcher.'
Assert ([IO.File]::ReadAllText((Join-Path $fixture.Job 'backup/data/old.txt')) -eq 'damaged content') 'Repair did not back up the overwritten file.'
Assert (-not (Test-Path -LiteralPath (Join-Path $fixture.Job 'files'))) 'Staged files were not deleted after Apply.'
Assert (-not (Test-Path -LiteralPath (Join-Path $fixture.Job 'repository.zip'))) 'Downloaded archive was not deleted after Apply.'
Assert (Test-Path -LiteralPath (Join-Path $fixture.Job 'completed.txt')) 'Completed marker was not written after Apply.'
$inProgress = Join-Path $fixture.Root '.local/updates/aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa'
Write-Fixture (Join-Path $inProgress 'backup/keep.txt') 'keep'
$updateLock = [IO.File]::Open((Join-Path $fixture.Root '.local/update.lock'), [IO.FileMode]::OpenOrCreate, [IO.FileAccess]::ReadWrite, [IO.FileShare]::None)
try { [void][RepositoryUpdates]::CleanupUpdates($fixture.Root) } finally { $updateLock.Dispose() }
Assert (Test-Path -LiteralPath $fixture.Job) 'CleanupUpdates deleted a job while update.lock was held.'
Assert (-not [RepositoryUpdates]::CleanupUpdates($fixture.Root)) 'CleanupUpdates reported remaining completed jobs.'
Assert (-not (Test-Path -LiteralPath $fixture.Job)) 'CleanupUpdates did not delete finished update job directory.'
Assert (Test-Path -LiteralPath (Join-Path $inProgress 'backup/keep.txt')) 'CleanupUpdates deleted an uncompleted job directory.'
# Combined setup verification invokes only check-only mode.
$fixture = New-UpdateFixture 'verify-setup'
$stub = 'param([switch]$CheckOnly, [string]$CoopMode); if (-not $CheckOnly) { throw "Game launch forbidden in fixture" }; Write-Output "Game: fixture installation"'
Write-Fixture (Join-Path $fixture.Stage 'launcher/Start-Q-Souls-2.ps1') $stub
$entry = @($fixture.Release.Files | Where-Object { $_.Path -eq 'launcher/Start-Q-Souls-2.ps1' })[0]
$entry.Sha = [RepositoryUpdates]::BlobHash((Join-Path $fixture.Stage $entry.Path)); $entry.Size = (Get-Item -LiteralPath (Join-Path $fixture.Stage $entry.Path)).Length
foreach ($file in $fixture.Release.Files) {
    $target = Join-Path $fixture.Root $file.Path
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target)) | Out-Null
    [IO.File]::Copy((Join-Path $fixture.Stage $file.Path), $target, $true)
}
$result = [LauncherWindow]::VerifySetup($fixture.Root, $false, $fixture.Release)
Assert ($result[0] -eq 'setup' -and $result[2] -eq 'Passed') 'Combined setup verification failed.'
Assert ($result[1].Contains('Game: fixture installation') -and $result[1].Contains('All files match.')) 'Combined output omitted a check.'
$bullets = [LauncherWindow]::BulletOutput($result[1])
foreach ($line in ($bullets -split "`r?`n")) { Assert ($line.StartsWith([char]0x2022 + ' ')) 'Output line is not a bullet.' }
Assert (($bullets -split "`r?`n").Count -ge 3) 'Output collapsed onto one line.'
Write-Fixture (Join-Path $fixture.Root 'VERSION.txt') '0.3'
$result = [LauncherWindow]::VerifySetup($fixture.Root, $false, $fixture.Release)
Assert ($result[2] -eq 'Failed' -and $result[1].Contains('Game: fixture installation') -and $result[1].Contains('has not been published')) 'Unpublished version hid the game check results.'
Assert ([IO.File]::ReadAllText((Join-Path $fixture.Root 'VERSION.txt')) -eq '0.3') 'Verification downgraded an unpublished version.'
Write-Output 'PASS: numeric versions, author version mapping, Git blob hashes, protected paths, tracked-file update, backups, ignored/untracked preservation, verification, same-version refusal, locked-file rollback, checksum rejection, archive extraction/traversal, hash-bound co-op version metadata, embedded DLL version detection and ambiguity handling. Fixture files only; no game launched.'
