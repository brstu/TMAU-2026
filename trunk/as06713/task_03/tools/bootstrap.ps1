param(
    [Parameter(Mandatory = $true)]
    [string]$Cache
)

$ErrorActionPreference = 'Stop'
$windowsTools = Join-Path $env:SystemRoot 'System32'
$tar = Join-Path $windowsTools 'tar.exe'
$curl = Join-Path $windowsTools 'curl.exe'
$release = 'https://github.com/ssashkll/TMAU-2026/releases/download/lab02-variant20'
$winlibs = 'https://github.com/brechtsanders/winlibs_mingw/releases/download/15.2.0posix-13.0.0-ucrt-r2'

function Read-ArchiveHash([string]$Path) {
    $stream = [IO.File]::OpenRead($Path)
    $algorithm = [Security.Cryptography.SHA256]::Create()
    try {
        return [BitConverter]::ToString($algorithm.ComputeHash($stream)).Replace('-', '')
    } finally {
        $algorithm.Dispose()
        $stream.Dispose()
    }
}

function Assert-ArchiveHash([string]$Path, [string]$Hash) {
    if ((Read-ArchiveHash $Path) -ne $Hash) {
        throw "SHA-256 mismatch for $Path"
    }
}

function Get-DependencyArchive([string]$File, [string]$Url, [string]$Hash) {
    $saved = Join-Path $Cache $File
    if (Test-Path -LiteralPath $saved -PathType Leaf) {
        if ((Read-ArchiveHash $saved) -eq $Hash) {
            return $saved
        }
        Write-Information "Replacing invalid cached archive $File" -InformationAction Continue
    }

    $partial = "$saved.partial"
    Write-Information "Downloading $File ..." -InformationAction Continue
    & $curl --fail --location --retry 2 --connect-timeout 20 --progress-bar --output $partial $Url
    if ($LASTEXITCODE -ne 0) { throw "Download failed for $File ($Url)" }
    Assert-ArchiveHash $partial $Hash
    Move-Item -LiteralPath $partial -Destination $saved -Force
    return $saved
}

function Expand-Dependency([string]$File, [string]$Directory) {
    & $tar -xf $File -C $Directory
    if ($LASTEXITCODE -ne 0) { throw "Cannot extract $File" }
}

function Install-Dependency($Item) {
    $marker = Join-Path $Cache $Item.Probe
    if (Test-Path -LiteralPath $marker -PathType Leaf) { return }

    $bundled = Join-Path $PSScriptRoot $Item.Bundle
    $folder = $Item.Root
    if (Test-Path -LiteralPath $bundled -PathType Leaf) {
        Assert-ArchiveHash $bundled $Item.BundleHash
        $archive = $bundled
        $folder = $Item.BundleRoot
    } else {
        $archive = Get-DependencyArchive $Item.File $Item.Url $Item.Hash
    }

    $stage = Join-Path $Cache ([Guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $stage | Out-Null
    Expand-Dependency $archive $stage
    foreach ($directory in $folder.Keys) {
        $source = $stage
        if ($folder[$directory] -ne '.') {
            $source = Join-Path $stage $folder[$directory]
        }
        $target = Join-Path $Cache $directory
        if (-not (Test-Path -LiteralPath $target)) {
            Move-Item -LiteralPath $source -Destination $target
        }
    }
    if (-not (Test-Path -LiteralPath $marker -PathType Leaf)) {
        throw "Missing $marker after extracting $archive"
    }
}

$dependencies = @(
    @{
        Probe = 'gcc/bin/g++.exe'
        Bundle = 'kit.tar.gz'
        BundleHash = 'bcf194fc296ae25647d1f28b8c63bd412ee5b8e4ac673d8d27a86bdd7d276c72'
        BundleRoot = @{ gcc = 'gcc'; gtest = 'gtest' }
        File = 'winlibs-x64.7z'
        Url = "$winlibs/winlibs-x86_64-posix-seh-gcc-15.2.0-mingw-w64ucrt-13.0.0-r2.7z"
        Hash = 'fe1883101dd00cdec3d4def8b7684f7ee9bd5a4300e5280b82650e638e86904c'
        Root = @{ gcc = 'mingw64' }
    },
    @{
        Probe = 'gtest/src/gtest-all.cc'
        Bundle = 'kit.tar.gz'
        BundleHash = 'bcf194fc296ae25647d1f28b8c63bd412ee5b8e4ac673d8d27a86bdd7d276c72'
        BundleRoot = @{ gtest = 'gtest' }
        File = 'googletest-1.16.0.tar.gz'
        Url = 'https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.16.0'
        Hash = '78c676fc63881529bf97bf9d45948d905a66833fbfa5318ea2cd7478cb98f399'
        Root = @{ gtest = 'googletest-1.16.0/googletest' }
    },
    @{
        Probe = 'python/python.exe'
        Bundle = 'python.tar.gz'
        BundleHash = '463a365a96884f4fb40ec4412c1c64c05d8621a32bedee500a5ddf5b1df278c4'
        BundleRoot = @{ python = 'python' }
        File = 'python.tar.gz'
        Url = "$release/python.tar.gz"
        Hash = '463a365a96884f4fb40ec4412c1c64c05d8621a32bedee500a5ddf5b1df278c4'
        Root = @{ python = 'python' }
    },
    @{
        Probe = 'doxygen/doxygen.exe'
        Bundle = 'doxygen.tar.gz'
        BundleHash = 'c8371d600924cbbca75fae64d3c02c8f36cc5f3dce38316cb4c13488209aa733'
        BundleRoot = @{ doxygen = 'doxygen' }
        File = 'doxygen-1.13.2.zip'
        Url = 'https://www.doxygen.nl/files/doxygen-1.13.2.windows.x64.bin.zip'
        Hash = 'dedbcf1d05911afc003989d33194ab95539e2ef4535cc00143b5917c22614406'
        Root = @{ doxygen = '.' }
    }
)

New-Item -ItemType Directory -Force -Path $Cache | Out-Null
foreach ($item in $dependencies) { Install-Dependency $item }
