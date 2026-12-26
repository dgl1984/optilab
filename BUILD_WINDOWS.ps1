param(
    [switch]$Incremental = $true,
    [switch]$Clean,
    [switch]$RequireMaintainerTests,
    [switch]$ReleasePackage
)
Import-Module Microsoft.PowerShell.Utility -ErrorAction Stop
Import-Module Microsoft.PowerShell.Archive -ErrorAction Stop
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
if ($Clean) { $Incremental = $false }
$Root = [IO.Path]::GetFullPath($PSScriptRoot)
$Log = Join-Path $Root 'BUILD_WINDOWS_LOG.txt'
$Dist = Join-Path $Root 'dist-native'
$ReleaseDist = Join-Path $Root 'dist-release'
$EngineFlag = '-UOPTILAB_EXPERIMENTAL_UNIFIED_FINAL'
$ExtraTargets = @('optilab-delivery-audit','optilab-foobar-engine-regression','optilab-experimental-hybrid-controls','optilab-experimental-planner-timing','optilab-foobar-engine-recipe')
$x64 = Join-Path $Root 'build-windows-x64'
$x86 = Join-Path $Root 'build-windows-x86'
$cmakeText = Get-Content -Raw -LiteralPath (Join-Path $Root 'native\CMakeLists.txt')
$versionMatch = [regex]::Match($cmakeText, 'project\(optilab_core VERSION (?<version>\d+\.\d+\.\d+)')
if (-not $versionMatch.Success) { throw 'Could not read OptiLab Core version from native/CMakeLists.txt.' }
$Version = $versionMatch.Groups['version'].Value
$LogHistory = Join-Path $Root 'validation-logs'
New-Item -ItemType Directory -Force -Path $LogHistory | Out-Null
if (Test-Path -LiteralPath $Log) {
    Copy-Item -LiteralPath $Log -Destination (Join-Path $LogHistory ((Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '-previous.log'))
}
Start-Transcript -Path $Log -Force | Out-Null
function Step([string]$s) { Write-Host "`n=== $s ===" }
function Run([string]$label,[string]$exe,[string[]]$commandArguments) {
    Step $label
    $savedPreference = $ErrorActionPreference
    try {
        $ErrorActionPreference = 'Continue'
        & $exe @commandArguments 2>&1 | ForEach-Object { Write-Host $_ }
        $exitCode = $LASTEXITCODE
    }
    finally { $ErrorActionPreference = $savedPreference }
    if ($exitCode -ne 0) { throw "$label failed with exit code $exitCode" }
}
try {
    Step 'OptiLab Core 2.0 validation'
    if ($ReleasePackage -and (Test-Path -LiteralPath $ReleaseDist)) {
        throw 'Move previous dist-release output aside before creating a release archive.'
    }
    Write-Host "Source: $Root"
    Write-Host "Engine: native 2.0 (single implementation)"
    if (Test-Path -LiteralPath $Dist) { Remove-Item -LiteralPath $Dist -Recurse -Force }
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $vs2022Path = $null
    $vsLatestPath = $null
    if (Test-Path -LiteralPath $vswhere) {
        $vs2022Path = (& $vswhere -version '[17.0,18.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1)
        $vsLatestPath = (& $vswhere -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1)
    }
    $vsPath = if ($vs2022Path) { $vs2022Path } else { $vsLatestPath }
    $Generator = 'Visual Studio 17 2022'
    if (-not $vs2022Path -and $vsLatestPath) {
        $vsMajor = (& $vswhere -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationVersion | Select-Object -First 1)
        if ($vsMajor -match '^18\.') { $Generator = 'Visual Studio 18 2026' }
    }
    $cmakeCmd = Get-Command cmake -ErrorAction SilentlyContinue
    $ctestCmd = Get-Command ctest -ErrorAction SilentlyContinue
    if ((-not $cmakeCmd -or -not $ctestCmd) -and $vsPath) {
        $vsCmakeBin = Join-Path $vsPath 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin'
        if (Test-Path -LiteralPath (Join-Path $vsCmakeBin 'cmake.exe')) {
            $env:PATH = "$vsCmakeBin;$env:PATH"
            $cmakeCmd = Get-Command cmake -ErrorAction SilentlyContinue
            $ctestCmd = Get-Command ctest -ErrorAction SilentlyContinue
        }
    }
    if (-not $cmakeCmd) { throw 'CMake was not found on PATH or inside Visual Studio.' }
    if (-not $ctestCmd) { throw 'CTest was not found on PATH or inside Visual Studio.' }
    $cmake = $cmakeCmd.Source
    $ctest = $ctestCmd.Source
    if (-not (Get-Command 7z -ErrorAction SilentlyContinue)) {
        foreach ($sevenZipDir in @('C:\Program Files\7-Zip', 'C:\Program Files (x86)\7-Zip')) {
            if (Test-Path -LiteralPath (Join-Path $sevenZipDir '7z.exe')) {
                $env:PATH = "$sevenZipDir;$env:PATH"
                break
            }
        }
    }
    Write-Host "CMake generator: $Generator"
    $MaintainerPresent = Test-Path -LiteralPath (Join-Path $Root 'maintainer\CoreRegression.cpp')
    if ($RequireMaintainerTests -and -not $MaintainerPresent) {
        throw 'Maintainer validation was requested, but maintainer/CoreRegression.cpp is absent.'
    }
    Write-Host ('Maintainer validation assets: ' + $(if ($MaintainerPresent) { 'present' } else { 'not present; public tests only' }))
    Step 'Fetch verified JUCE/CLAP dependencies'
    & (Join-Path $Root 'scripts\fetch-juce-clap-deps.ps1')
    Step 'Prepare foobar2000 SDK'
    & (Join-Path $Root 'scripts\setup-foobar2000-sdk.ps1')

    Step 'Normalize future-dated source timestamps'
    $now = [DateTime]::UtcNow
    Get-ChildItem -LiteralPath (Join-Path $Root 'native') -Recurse -File |
        Where-Object { $_.LastWriteTimeUtc -gt $now } |
        ForEach-Object { $_.LastWriteTimeUtc = $now }

    if (-not $Incremental -and (Test-Path $x64)) { Remove-Item -Recurse -Force $x64 }
    Run 'Configure x64 Release' $cmake @('-S',(Join-Path $Root 'native'),'-B',$x64,'-G',$Generator,'-A','x64','-DOPTILAB_BUILD_JUCE_PLUGINS=ON','-DOPTILAB_BUILD_WINAMP=OFF','-DOPTILAB_BUILD_FOOBAR2000=ON','-DBUILD_TESTING=ON',$EngineFlag,('-DOPTILAB_REQUIRE_MAINTAINER_TESTS=' + $(if ($RequireMaintainerTests) { 'ON' } else { 'OFF' })))
    Run 'Build x64 formats and public tests' $cmake (@('--build',$x64,'--config','Release','--target','OptiLabCoreJuce_VST3','OptiLabCoreJuce_CLAP','optilab-foobar2000','optilab-core-cli','optilab-core-public-regression','optilab-wav-file-test','optilab-winamp-pcm-test','optilab-core-behavior-regression','optilab-winamp-delivery-test','optilab-winamp-wrapper-test','optilab-juce-wrapper-test') + $ExtraTargets + @('--','/m'))
    if ($MaintainerPresent) {
        Run 'Build x64 maintainer validation' $cmake @('--build',$x64,'--config','Release','--target','optilab-core-regression','--','/m')
    }
    Run 'Run x64 validation' $ctest @('--test-dir',$x64,'-C','Release','--output-on-failure')

    if (-not $Incremental -and (Test-Path $x86)) { Remove-Item -Recurse -Force $x86 }
    Run 'Configure Win32 Release' $cmake @('-S',(Join-Path $Root 'native'),'-B',$x86,'-G',$Generator,'-A','Win32','-DOPTILAB_BUILD_JUCE_PLUGINS=OFF','-DOPTILAB_BUILD_WINAMP=ON','-DOPTILAB_BUILD_FOOBAR2000=ON','-DBUILD_TESTING=ON',$EngineFlag,('-DOPTILAB_REQUIRE_MAINTAINER_TESTS=' + $(if ($RequireMaintainerTests) { 'ON' } else { 'OFF' })))
    Run 'Build Winamp, Win32 foobar2000, and public tests' $cmake (@('--build',$x86,'--config','Release','--target','optilab-winamp-dsp','optilab-foobar2000','optilab-core-cli','optilab-core-public-regression','optilab-wav-file-test','optilab-winamp-pcm-test','optilab-core-behavior-regression','optilab-winamp-delivery-test','optilab-winamp-wrapper-test') + $ExtraTargets + @('--','/m'))
    if ($MaintainerPresent) {
        Run 'Build Win32 maintainer validation' $cmake @('--build',$x86,'--config','Release','--target','optilab-core-regression','--','/m')
    }
    Run 'Run Win32 validation' $ctest @('--test-dir',$x86,'-C','Release','--output-on-failure')

    Step 'Stage native development artifacts (JSFX excluded)'
    $Stage = Join-Path $Root 'dist-native-staging'
    if (Test-Path -LiteralPath $Stage) { Remove-Item -LiteralPath $Stage -Recurse -Force }
    New-Item -ItemType Directory -Force -Path $Stage | Out-Null
    $vst = Join-Path $x64 'OptiLabCoreJuce_artefacts\Release\VST3\OptiLab Core.vst3'
    $clap = Join-Path $x64 'OptiLabCoreJuce_artefacts\Release\CLAP\OptiLab Core.clap'
    $winamp = Join-Path $x86 'Release\dsp_optilab_core.dll'
    foreach ($file in @((Join-Path $vst 'Contents\x86_64-win\OptiLab Core.vst3'),$clap,$winamp)) {
        if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing native artifact: $file" }
    }
    foreach ($build in @($x64,$x86)) {
        if (-not (Select-String -LiteralPath (Join-Path $build 'CMakeCache.txt') -Pattern '^OPTILAB_NATIVE_ENGINE_REVISION:INTERNAL=2\.0$' -Quiet)) { throw "Wrong engine configuration in $build" }
    }
    Copy-Item -LiteralPath $vst -Destination $Stage -Recurse
    Copy-Item -LiteralPath $clap,$winamp -Destination $Stage
    Copy-Item -LiteralPath (Join-Path $Root 'LICENSE'),(Join-Path $Root 'NOTICE'),(Join-Path $Root 'NATIVE_BUILD_README.md'),(Join-Path $Root 'CHANGELOG.md'),(Join-Path $Root 'RELEASE_NOTES.md'),(Join-Path $Root 'README.md'),(Join-Path $Root 'TESTING.md'),(Join-Path $Root 'RELEASING.md') -Destination $Stage
    Copy-Item -LiteralPath (Join-Path $Root 'Licenses'),(Join-Path $Root 'docs') -Destination $Stage -Recurse
    $Juce = Join-Path $Root 'native\third_party\JUCE'
    Copy-Item -LiteralPath (Join-Path $Juce 'LICENSE.md') -Destination (Join-Path $Stage 'Licenses\JUCE_LICENSE.md')
    Copy-Item -LiteralPath (Join-Path $Juce 'modules\juce_audio_processors_headless\format_types\VST3_SDK\LICENSE.txt') -Destination (Join-Path $Stage 'Licenses\VST3_SDK_LICENSE.txt')
    & (Join-Path $Root 'scripts\package-foobar2000.ps1') -BuildDirectoryX64 $x64 -BuildDirectoryWin32 $x86 -Configuration 'Release' -OutputDirectory $Stage
    if (-not (Test-Path -LiteralPath (Join-Path $Stage ("foo_optilab_core-{0}.fb2k-component" -f $Version)))) { throw 'Missing foobar package' }
    @('OptiLab Core 2.0 native build','Single native 2.0 engine','x64 and Win32 native CTest suites passed','JSFX distributed separately; omitted','Nothing installed automatically') | Set-Content -LiteralPath (Join-Path $Stage 'BUILD_STATUS.txt') -Encoding ASCII
    $hashLines = Get-ChildItem -LiteralPath $Stage -Recurse -File | Sort-Object FullName | ForEach-Object {
        $rel = $_.FullName.Substring($Stage.Length + 1).Replace('\','/')
        "{0}  {1}" -f (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant(),$rel
    }
    $hashLines | Set-Content -Encoding ASCII -LiteralPath (Join-Path $Stage 'SHA256SUMS.txt')
    Move-Item -LiteralPath $Stage -Destination $Dist
    if ($ReleasePackage) {
        Step 'Stage versioned native release ZIP (maintainer-approved local staging)'
        New-Item -ItemType Directory -Path $ReleaseDist | Out-Null
        $archive = Join-Path $ReleaseDist ("OptiLab-Core-{0}-Windows.zip" -f $Version)
        Compress-Archive -Path (Join-Path $Dist '*') -DestinationPath $archive -CompressionLevel Optimal
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        $zip = [IO.Compression.ZipFile]::OpenRead($archive)
        try {
            $expected = @{}
            Get-ChildItem -LiteralPath $Dist -Recurse -File | ForEach-Object {
                $expected[$_.FullName.Substring($Dist.Length + 1).Replace('\','/')] = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash
            }
            $seen = @{}
            $sha = [Security.Cryptography.SHA256]::Create()
            try {
                foreach ($entry in $zip.Entries) {
                    $name = $entry.FullName.Replace('\','/')
                    if ($name.EndsWith('/')) { continue }
                    if ($seen.ContainsKey($name) -or -not $expected.ContainsKey($name)) { throw "Unexpected archive entry: $name" }
                    $stream = $entry.Open()
                    try { $actual = [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','') }
                    finally { $stream.Dispose() }
                    if ($actual -ne $expected[$name]) { throw "Archive hash mismatch: $name" }
                    $seen[$name] = $true
                }
                if ($seen.Count -ne $expected.Count) { throw 'Archive payload count mismatch.' }
            } finally { $sha.Dispose() }
        } finally { $zip.Dispose() }
        ("{0}  {1}" -f (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant(),[IO.Path]::GetFileName($archive)) | Set-Content -Encoding ASCII (Join-Path $ReleaseDist 'SHA256SUMS.txt')
        Write-Host "Release archive: $archive"
    }
    Write-Host '=== PASS: NATIVE BUILD ==='
    Write-Host "Native artifacts: $Dist"
    return

}
catch {
    Write-Host "=== FAIL ==="
    Write-Host $_.Exception.Message
    throw
}
finally { Stop-Transcript | Out-Null }
