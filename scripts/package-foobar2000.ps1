param(
    [string]$BuildDirectoryX64 = "$PSScriptRoot\..\native\build-foobar2000-x64",
    [string]$BuildDirectoryWin32 = "$PSScriptRoot\..\native\build-foobar2000-win32",
    [string]$Configuration = "Release",
    [string]$OutputDirectory = "$PSScriptRoot\..\dist"
)

$ErrorActionPreference = "Stop"
$repositoryRoot = (Resolve-Path "$PSScriptRoot\..").Path
$cmake = Get-Content -Raw -LiteralPath "$repositoryRoot\native\CMakeLists.txt"
$versionMatch = [regex]::Match($cmake, 'project\(optilab_core VERSION (?<version>\d+\.\d+\.\d+)')
if (-not $versionMatch.Success) {
    throw "Could not read the OptiLab Core version from native/CMakeLists.txt."
}
$version = $versionMatch.Groups['version'].Value

function Resolve-Component([string]$buildDirectory) {
    $buildRoot = [IO.Path]::GetFullPath($buildDirectory)
    $multiConfigPath = Join-Path $buildRoot "$Configuration\foo_optilab_core.dll"
    if (Test-Path -LiteralPath $multiConfigPath) {
        return $multiConfigPath
    }
    return Join-Path $buildRoot "foo_optilab_core.dll"
}

$x64Dll = Resolve-Component $BuildDirectoryX64
$win32Dll = Resolve-Component $BuildDirectoryWin32
foreach ($component in @($x64Dll, $win32Dll)) {
    if (-not (Test-Path -LiteralPath $component)) {
        throw "foobar2000 component not found: $component"
    }
}

# Directory names do not establish bitness. Reject swapped or stale binaries
# before modifying an existing release package.
function Assert-ComponentArchitecture([string]$path, [uint16]$expectedMachine) {
    $bytes = [IO.File]::ReadAllBytes($path)
    if ($bytes.Length -lt 64 -or [BitConverter]::ToUInt16($bytes, 0) -ne 0x5A4D) {
        throw "Not a Windows PE component: $path"
    }
    $peOffset = [BitConverter]::ToInt32($bytes, 0x3C)
    if ($peOffset -lt 64 -or $peOffset -gt ($bytes.Length - 24) -or
        [BitConverter]::ToUInt32($bytes, $peOffset) -ne 0x00004550) {
        throw "Invalid Windows PE header: $path"
    }
    $machine = [BitConverter]::ToUInt16($bytes, $peOffset + 4)
    if ($machine -ne $expectedMachine) {
        throw ('Wrong component architecture in {0}: expected 0x{1:X4}, found 0x{2:X4}. Rebuild for the correct platform.' -f $path, $expectedMachine, $machine)
    }
}

Assert-ComponentArchitecture $x64Dll 0x8664
Assert-ComponentArchitecture $win32Dll 0x014C

$outputRoot = [IO.Path]::GetFullPath($OutputDirectory)
$package = Join-Path $outputRoot "foo_optilab_core-$version.fb2k-component"
$checksums = Join-Path $outputRoot "foo_optilab_core-$version-SHA256.txt"
$entries = [ordered]@{
    'foo_optilab_core.dll' = $win32Dll
    'x64/foo_optilab_core.dll' = $x64Dll
    'LICENSE' = (Join-Path $repositoryRoot 'LICENSE')
    'NOTICE' = (Join-Path $repositoryRoot 'NOTICE')
    'AIRWINDOWS_LICENSE.txt' = (Join-Path $repositoryRoot 'Licenses\AIRWINDOWS_LICENSE.txt')
    'sdk-license.txt' = (Join-Path $repositoryRoot 'native\third_party\foobar2000-sdk\sdk-license.txt')
}
foreach ($file in $entries.Values) {
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing package input: $file" }
}
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
New-Item -ItemType Directory -Force -Path $outputRoot | Out-Null
$temp = Join-Path $outputRoot ([IO.Path]::GetRandomFileName())
try {
    $zip = [IO.Compression.ZipFile]::Open($temp, [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($entry in $entries.GetEnumerator()) {
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $entry.Value, $entry.Key, [IO.Compression.CompressionLevel]::Optimal) | Out-Null
        }
    } finally { $zip.Dispose() }
    $zip = [IO.Compression.ZipFile]::OpenRead($temp)
    try {
        if ($zip.Entries.Count -ne $entries.Count) { throw 'Wrong component ZIP entry count' }
        foreach ($entry in $entries.GetEnumerator()) {
            $item = $zip.GetEntry($entry.Key)
            if ($null -eq $item -or $item.FullName -cne $entry.Key) { throw "Missing canonical ZIP entry: $($entry.Key)" }
            $stream = $item.Open()
            try { $packedHash = (Get-FileHash -InputStream $stream -Algorithm SHA256).Hash }
            finally { $stream.Dispose() }
            if ($packedHash -ne (Get-FileHash -LiteralPath $entry.Value -Algorithm SHA256).Hash) { throw "ZIP data mismatch: $($entry.Key)" }
        }
    } finally { $zip.Dispose() }
    if (Test-Path -LiteralPath $checksums) { Remove-Item -LiteralPath $checksums -Force }
    Move-Item -LiteralPath $temp -Destination $package -Force
    $packageHash = (Get-FileHash -Algorithm SHA256 -LiteralPath $package).Hash
    "$packageHash  $([IO.Path]::GetFileName($package))" | Set-Content -LiteralPath $checksums -Encoding ascii
} finally {
    if (Test-Path -LiteralPath $temp) { Remove-Item -LiteralPath $temp -Force }
}
Write-Output $package
Write-Output $checksums
