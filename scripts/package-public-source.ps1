param(
    [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\dist-source'),
    [switch]$Candidate,
    [switch]$Release
)

$ErrorActionPreference = 'Stop'
if ([bool]$Candidate -eq [bool]$Release) {
    throw 'Specify exactly one of -Candidate (local review) or -Release (maintainer-approved local release staging).'
}
$Root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$OutputDirectory = [IO.Path]::GetFullPath($OutputDirectory)
$Stage = Join-Path $OutputDirectory 'OptiLab-Core'

$cmakeText = Get-Content -Raw -LiteralPath (Join-Path $Root 'native\CMakeLists.txt')
$versionMatch = [regex]::Match($cmakeText, 'project\(optilab_core VERSION (?<version>\d+\.\d+\.\d+)')
if (-not $versionMatch.Success) { throw 'Could not read OptiLab Core version.' }
$Version = $versionMatch.Groups['version'].Value

# Never remove source, its parents, copied source folders, or unrelated output files.
$outputPrefix = $OutputDirectory.TrimEnd([char[]]'\/') + [IO.Path]::DirectorySeparatorChar
if ($Root.Equals($OutputDirectory, [StringComparison]::OrdinalIgnoreCase) -or
    $Root.StartsWith($outputPrefix, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Public-source output cannot be the source root or one of its parents.'
}
foreach ($folder in @('native','Effects','docs','Licenses','scripts','tests','maintainer')) {
    $inputPath = Join-Path $Root $folder
    if ($OutputDirectory.Equals($inputPath, [StringComparison]::OrdinalIgnoreCase) -or
        $OutputDirectory.StartsWith($inputPath + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
        throw 'Public-source output cannot be inside a source input directory.'
    }
}
# Never delete or overwrite an existing output tree, even if its names look familiar.
if (Test-Path -LiteralPath $OutputDirectory) {
    if (Get-ChildItem -LiteralPath $OutputDirectory -Force) {
        throw 'Public-source output must be empty; no existing files will be removed.'
    }
}
# Reject redirection through reparse points before creating any output.
$ancestor = $OutputDirectory
while ($ancestor) {
    if (Test-Path -LiteralPath $ancestor) {
        if ((Get-Item -LiteralPath $ancestor -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) {
            throw 'Public-source output cannot traverse a reparse point.'
        }
    }
    $ancestor = Split-Path -Path $ancestor -Parent
}

# Reviewed Recovery21 source boundary: explicit files, never recursive copies.
# Update this list only alongside source-boundary review and packaging tests.
$publicFiles = @(
    '.gitattributes',
    '.gitignore',
    'BUILD_MACOS.sh',
    'BUILD_WINDOWS.bat',
    'BUILD_WINDOWS.ps1',
    'CHANGELOG.md',
    'CONTRIBUTING.md',
    'Effects/optilab_core.jsfx',
    'LICENSE',
    'Licenses/CLAP_HELPERS_LICENSE.txt',
    'Licenses/CLAP_JUCE_EXTENSIONS_LICENSE.txt',
    'Licenses/CLAP_LICENSE.txt',
    'Licenses/JUCE_LICENSE.md',
    'Licenses/JUCE_NOTICE.txt',
    'Licenses/THIRD_PARTY_NOTICES.txt',
    'Licenses/VST3_SDK_LICENSE.txt',
    'NATIVE_BUILD_README.md',
    'NOTICE',
    'README.md',
    'RELEASE_NOTES.md',
    'RELEASING.md',
    'TESTING.md',
    'VALIDATE_JSFX.bat',
    'docs/BUILDING.md',
    'docs/BUILD_MANIFEST.txt',
    'docs/CLAP_ACCESSIBILITY.md',
    'docs/JSFX.md',
    'docs/JSFX_MEMORY_MAP.md',
    'docs/MACOS.md',
    'docs/MACOS_PORTING.md',
    'docs/REPOSITORY_LAYOUT.md',
    'docs/USER_GUIDE.md',
    'native/CMakeLists.txt',
    'native/cmake/OptiLabVersion.h.in',
    'native/core/OptiLabCore.cpp',
    'native/core/OptiLabCore.h',
    'native/engine/OptiLabAnalysis.cpp',
    'native/engine/OptiLabAnalysis.h',
    'native/engine/OptiLabCoreEngine.cpp',
    'native/engine/OptiLabCoreEngine.h',
    'native/engine/OptiLabCorePipeline.cpp',
    'native/engine/OptiLabCorePipeline.h',
    'native/engine/OptiLabCoreProfiles.h',
    'native/engine/OptiLabCrossover.h',
    'native/engine/OptiLabDenormalGuard.h',
    'native/engine/OptiLabInternalState.def',
    'native/engine/OptiLabInternalState.h',
    'native/engine/OptiLabLookaheadEnvelope.h',
    'native/engine/OptiLabParameterCatalog.h',
    'native/engine/OptiLabParameters.def',
    'native/engine/OptiLabStereoBandFilter.h',
    'native/engine/OptiLabStereoEnhancer.h',
    'native/engine/OptiLabStereoType.h',
    'native/engine/OptiLabUnifiedGainPlanner.h',
    'native/plugins/foobar2000/FoobarCoreParameterAdapter.h',
    'native/plugins/foobar2000/OptiLabFoobar2000.cpp',
    'native/plugins/foobar2000/OptiLabFoobar2000.rc',
    'native/plugins/foobar2000/resource.h',
    'native/plugins/juce/AccessibleParameterSlider.cpp',
    'native/plugins/juce/AccessibleParameterSlider.h',
    'native/plugins/juce/PluginEditor.cpp',
    'native/plugins/juce/PluginEditor.h',
    'native/plugins/juce/PluginProcessor.cpp',
    'native/plugins/juce/PluginProcessor.h',
    'native/plugins/winamp/OptiLabWinampDsp.cpp',
    'native/plugins/winamp/OptiLabWinampDsp.def',
    'native/plugins/winamp/OptiLabWinampDsp.rc',
    'native/plugins/winamp/WinampDelivery.h',
    'native/plugins/winamp/WinampDspApi.h',
    'native/plugins/winamp/WinampPcm.cpp',
    'native/plugins/winamp/WinampPcm.h',
    'native/plugins/winamp/resource.h',
    'native/tools/cli/StageTaps.cpp',
    'native/tools/cli/WavFile.cpp',
    'native/tools/cli/WavFile.h',
    'native/tools/cli/main.cpp',
    'scripts/fetch-juce-clap-deps.ps1',
    'scripts/fetch-macos-deps.py',
    'scripts/package-foobar2000.ps1',
    'scripts/package-public-source.ps1',
    'scripts/package_macos.py',
    'scripts/setup-foobar2000-sdk.ps1',
    'scripts/stage_macos.py',
    'scripts/validate-jsfx.ps1',
    'tests/CoreBehaviorRegression.cpp',
    'tests/CorePublicRegression.cpp',
    'tests/DELIVERY_TRUEPEAK.md',
    'tests/DeliveryAudit.cpp',
    'tests/ExperimentalHybridControls.cpp',
    'tests/ExperimentalPlannerTiming.cpp',
    'tests/JsfxLegacyStateTest.cpp',
    'tests/JsfxRegression.cpp',
    'tests/JuceWrapperTest.cpp',
    'tests/MacClapSmokeTest.cpp',
    'tests/WavFileTest.cpp',
    'tests/WinampDeliveryTest.cpp',
    'tests/WinampPcmTest.cpp',
    'tests/WinampWrapperTest.cpp',
    'tests/fixtures/PodcastLowerNumbered.inc',
    'tests/fixtures/PodcastMiddleNumbered.inc',
    'tests/fixtures/PodcastUpperNumbered.inc',
    'tests/fixtures/SmoothLow.inc',
    'tests/fixtures/SmoothMaximum.inc',
    'tests/fixtures/SmoothNinety.inc',
    'tests/jsfx/ysfx-integration.cmake',
    'tests/test_macos_packaging.py',
    'tests/validate_delivery_adversarial.py',
    'tests/validate_delivery_truepeak.py'
)
foreach ($name in $publicFiles) {
    $source = Join-Path $Root $name
    if (-not (Test-Path -LiteralPath $source -PathType Leaf)) { throw "Missing public-source file: $name" }
    $ancestor = $source
    while ($ancestor) {
        if ((Get-Item -LiteralPath $ancestor -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) {
            throw "Public-source input cannot traverse a reparse point: $name"
        }
        $ancestor = Split-Path -Path $ancestor -Parent
    }
}
New-Item -ItemType Directory -Force -Path $Stage | Out-Null
foreach ($name in $publicFiles) {
    $destination = Join-Path $Stage $name
    New-Item -ItemType Directory -Force -Path (Split-Path $destination -Parent) | Out-Null
    Copy-Item -LiteralPath (Join-Path $Root $name) -Destination $destination
}

$forbiddenNames = @('saturation-probe','maintainer','.git','.cache','dist','dist-source','dist-private','validation-logs','reference-jsfx','build-windows-x64','build-windows-x86','build-jsfx-validation','LegacyParameterIds.h','PRIVATE_PARAMETER_MAP.json','PRIVATE_LEGACY_ALIAS_MAP.json')
foreach ($name in $forbiddenNames) {
    if (Get-ChildItem -LiteralPath $Stage -Recurse -Force | Where-Object { $_.Name -eq $name }) {
        throw "Forbidden public-source payload found: $name"
    }
}
if (Get-ChildItem -LiteralPath $Stage -Recurse -File | Where-Object {
        $_.Extension -in @('.dll','.exe','.pdb','.lib','.obj','.zip') -or $_.Name -eq 'BUILD_WINDOWS_LOG.txt'
    }) {
    throw 'Generated binary, archive, or build transcript found in public-source stage.'
}

foreach ($requiredTest in @('CorePublicRegression.cpp','WavFileTest.cpp','WinampPcmTest.cpp','CoreBehaviorRegression.cpp','WinampDeliveryTest.cpp','WinampWrapperTest.cpp','JuceWrapperTest.cpp','JsfxRegression.cpp','JsfxLegacyStateTest.cpp')) {
    if (-not (Test-Path -LiteralPath (Join-Path $Stage ('tests\' + $requiredTest)))) {
        throw "Missing public regression test: $requiredTest"
    }
}

$forbiddenText = @(
    'BeefyStreamBroadcast',
    'EventMultibandLimiterClipper',
    'SmoothMasteringLimiter',
    'APPENDED FINAL HYBRID',
    'Candidate-distortion burden',
    'Orban algorithm',
    'JSFX uses the current'
)
foreach ($pattern in $forbiddenText) {
    $hit = Get-ChildItem -LiteralPath $Stage -Recurse -File |
        Where-Object { $_.Extension -in @('.cpp','.h','.def','.md','.txt','.jsfx') } |
        Select-String -SimpleMatch -Pattern $pattern -List
    if ($hit) { throw "Development-only source marker found in public package: $pattern" }
}

$forbiddenEngineText = @('OptiLabProducer','ProducerCore','Service+')
foreach ($pattern in $forbiddenEngineText) {
    $hit = Get-ChildItem -LiteralPath (Join-Path $Stage 'native') -Recurse -File |
        Where-Object { $_.Extension -in @('.cpp','.h','.def','.txt') } |
        Select-String -SimpleMatch -Pattern $pattern -List
    if ($hit) { throw "Non-Core engine marker found in public native source: $pattern" }
}

# The published catalogue is runtime-only. Core tuning must never be folded back
# into this registry, because doing so recreates a generic hidden control surface.
$catalogue = Get-Content -Raw -LiteralPath (Join-Path $Stage 'native\engine\OptiLabParameters.def')
if ($catalogue -match 'Exposure::Internal') { throw 'Core-private tuning leaked into the public parameter catalogue.' }
$entries = [regex]::Matches($catalogue, '(?m)^OP_PARAMETER\([^,]+,\s*(p\d{3}),\s*[^,]+,\s*"(p\d{3})"')
if ($entries.Count -ne 48) { throw 'Expected 48 public runtime parameter entries.' }
$seen = @{}
foreach ($entry in $entries) {
    if ($entry.Groups[1].Value -ne $entry.Groups[2].Value) { throw 'Public parameter member/key mismatch.' }
    if ($seen.ContainsKey($entry.Groups[1].Value)) { throw 'Duplicate public parameter ID.' }
    $seen[$entry.Groups[1].Value] = $true
}

$legacyInternalIds = @('p005','p007','p008','p011','p012','p013','p014','p015','p024','p025','p026','p045','p046','p047','p051','p056','p057','p058','p059','p060','p066','p067','p068','p070','p071','p072','p073','p074','p075','p076','p077','p078','p081','p082','p083','p084')
foreach ($id in $legacyInternalIds) {
    $hit = Get-ChildItem -LiteralPath (Join-Path $Stage 'native') -Recurse -File |
        Where-Object { $_.Extension -in @('.cpp','.h','.def') } | Select-String -SimpleMatch -Pattern $id -List
    if ($hit) { throw "Retired internal catalogue ID leaked into native source: $id" }
    $jsfx = Select-String -LiteralPath (Join-Path $Stage 'Effects\optilab_core.jsfx') -SimpleMatch -Pattern $id -List
    if ($jsfx) { throw "Retired internal catalogue ID leaked into JSFX source: $id" }
}

$hashLines = New-Object System.Collections.Generic.List[string]
Get-ChildItem -LiteralPath $Stage -Recurse -File | Sort-Object FullName | ForEach-Object {
    $relative = $_.FullName.Substring($Stage.Length + 1).Replace('\','/')
    $hashLines.Add(("{0}  {1}" -f (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant(), $relative))
}
$hashLines | Set-Content -Encoding ASCII (Join-Path $Stage 'SOURCE_MANIFEST.sha256')

$archive = Join-Path $OutputDirectory ("OptiLab-Core-{0}-Source.zip" -f $Version)
Compress-Archive -Path $Stage -DestinationPath $archive -CompressionLevel Optimal
# Read every archived byte back and compare SHA-256 to the staged manifest.
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip = [IO.Compression.ZipFile]::OpenRead($archive)
try {
    # Entry names keep the separator of the writing runtime (Windows PowerShell
    # 5.1 Compress-Archive stores backslashes; PowerShell 7 stores forward
    # slashes), so normalize keys before lookup instead of trusting one form.
    $entryMap = @{}
    foreach ($zipEntry in $zip.Entries) {
        $entryKey = $zipEntry.FullName.Replace('\', '/')
        if ($entryKey.EndsWith('/')) { continue }
        if ($entryMap.ContainsKey($entryKey)) { throw "Duplicate archive entry: $entryKey" }
        $entryMap[$entryKey] = $zipEntry
    }
    if ($entryMap.Count -ne $publicFiles.Count + 1) { throw 'Archive payload count mismatch.' }
    $sha256 = [Security.Cryptography.SHA256]::Create()
    try {
        foreach ($name in @($publicFiles) + @('SOURCE_MANIFEST.sha256')) {
            $entry = $entryMap['OptiLab-Core/' + $name]
            if ($null -eq $entry) { throw "Archive entry missing: $name" }
            $stream = $entry.Open()
            try { $actual = [BitConverter]::ToString($sha256.ComputeHash($stream)).Replace('-','').ToLowerInvariant() }
            finally { $stream.Dispose() }
            $expected = (Get-FileHash -LiteralPath (Join-Path $Stage $name) -Algorithm SHA256).Hash.ToLowerInvariant()
            if ($actual -ne $expected) { throw "Archive round-trip mismatch: $name" }
        }
    } finally { $sha256.Dispose() }
} finally { $zip.Dispose() }
$archiveHash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant()
("{0}  {1}" -f $archiveHash,[IO.Path]::GetFileName($archive)) |
    Set-Content -Encoding ASCII (Join-Path $OutputDirectory ("OptiLab-Core-{0}-Source-SHA256.txt" -f $Version))

Write-Host "Public source staged at: $Stage"
Write-Host "Archive: $archive"
