<#
.SYNOPSIS
    Verified installer for Marrow (https://github.com/BigBellLab/marrow) on Windows x64.
.DESCRIPTION
    Downloads the requested (or latest) Marrow Windows release ZIP and SHA256SUMS.txt,
    verifies the SHA-256 digest before extracting, stages atomically into
    %LOCALAPPDATA%\Programs\Marrow\bin, and optionally adds it to user PATH.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File install.ps1
    powershell -ExecutionPolicy Bypass -File install.ps1 -Version 0.1.0
#>
param(
    [string]$Version = "",
    [string]$InstallDir = "$env:LOCALAPPDATA\Programs\Marrow\bin",
    [switch]$NoPathUpdate
)

$ErrorActionPreference = 'Stop'
$Repo = "BigBellLab/marrow"

if ([Environment]::Is64BitOperatingSystem -eq $false) {
    throw "Marrow prebuilt Windows binaries require 64-bit Windows (x86_64)."
}

if ([string]::IsNullOrWhiteSpace($Version)) {
    Write-Host "Checking latest Marrow release from github.com/$Repo..."
    $release = Invoke-RestMethod -Uri "https://api.github.com/repos/$Repo/releases/latest" -Headers @{ "User-Agent" = "marrow-installer" }
    $tag = $release.tag_name
    if ([string]::IsNullOrWhiteSpace($tag)) {
        throw "Could not determine latest release tag. Pass -Version <x.y.z> or build from source."
    }
    $Version = $tag.TrimStart('v')
}

$Tag = "v$Version"
$Archive = "marrow-$Version-windows-x86_64.zip"
$BaseUrl = "https://github.com/$Repo/releases/download/$Tag"

$TempDir = Join-Path ([System.IO.Path]::GetTempPath()) ("marrow-install-" + [Guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Force -Path $TempDir | Out-Null

try {
    $ArchivePath = Join-Path $TempDir $Archive
    $SumsPath = Join-Path $TempDir "SHA256SUMS.txt"

    Write-Host "Downloading $Archive ($Tag)..."
    Invoke-WebRequest -UseBasicParsing -Uri "$BaseUrl/$Archive" -OutFile $ArchivePath
    Invoke-WebRequest -UseBasicParsing -Uri "$BaseUrl/SHA256SUMS.txt" -OutFile $SumsPath

    $expectedLine = Get-Content $SumsPath | Where-Object { $_ -match "\s+\*?$([regex]::Escape($Archive))$" } | Select-Object -First 1
    if (-not $expectedLine) {
        throw "Archive '$Archive' not found in SHA256SUMS.txt."
    }
    $expectedHash = ($expectedLine.Trim() -split '\s+')[0].ToLowerInvariant()
    $actualHash = (Get-FileHash -Path $ArchivePath -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actualHash -ne $expectedHash) {
        throw "SHA-256 mismatch for $Archive! Expected $expectedHash, got $actualHash."
    }
    Write-Host "SHA-256 verified: $actualHash"

    $StageDir = Join-Path $TempDir "extract"
    Expand-Archive -Path $ArchivePath -DestinationPath $StageDir -Force

    $Exe = Get-ChildItem -Path $StageDir -Recurse -Filter "marrow.exe" | Select-Object -First 1
    if (-not $Exe) {
        throw "marrow.exe was not found inside $Archive."
    }

    New-Item -ItemType Directory -Force -Path $InstallDir | Out-Null
    $DestExe = Join-Path $InstallDir "marrow.exe"
    $TmpDest = Join-Path $InstallDir "marrow.exe.new"
    Copy-Item -Path $Exe.FullName -Destination $TmpDest -Force
    Move-Item -Path $TmpDest -Destination $DestExe -Force

    if (-not $NoPathUpdate) {
        $userPath = [Environment]::GetEnvironmentVariable("Path", "User")
        $entries = @()
        if ($userPath) { $entries = $userPath -split ';' | Where-Object { $_.Trim() -ne "" } }
        if ($entries -notcontains $InstallDir) {
            $newPath = (@($InstallDir) + $entries) -join ';'
            [Environment]::SetEnvironmentVariable("Path", $newPath, "User")
            Write-Host "Added $InstallDir to user PATH."
        }
    }

    Write-Host "Installed Marrow $Version to $DestExe"
    & $DestExe --version
    Write-Host ""
    Write-Host "Next steps:"
    Write-Host "  1. Open a new terminal (or run: `$env:PATH = `"$InstallDir;`$env:PATH`")"
    Write-Host "  2. Run 'marrow init' inside any repository."
} finally {
    if (Test-Path $TempDir) {
        Remove-Item -Recurse -Force $TempDir -ErrorAction SilentlyContinue
    }
}
