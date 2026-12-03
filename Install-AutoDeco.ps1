param([string]$ModsPath)

$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"

$Repository = "Jammy7890/totally-mega-hack"
$ReleaseTag = "auto-deco-latest"
$ModFileName = "jammy.autodeco.geode"
$ExpectedModId = "jammy.autodeco"
$ExpectedGameVersion = "2.2091"
$downloadPath = $null
$stagedPath = $null

function Write-Info([string]$Message) {
    Write-Host "[Auto Deco] $Message" -ForegroundColor Cyan
}
function Write-Okay([string]$Message) {
    Write-Host "[Auto Deco] $Message" -ForegroundColor Green
}
function Read-ModMetadata([string]$PackagePath) {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archive = [System.IO.Compression.ZipFile]::OpenRead($PackagePath)
    try {
        $entry = $archive.Entries |
            Where-Object { $_.FullName -eq "mod.json" -or $_.FullName -eq "./mod.json" } |
            Select-Object -First 1
        if (-not $entry) { throw "The package does not contain mod.json." }
        $reader = [System.IO.StreamReader]::new($entry.Open())
        try { $json = $reader.ReadToEnd() }
        finally { $reader.Dispose() }
        return ($json | ConvertFrom-Json)
    }
    finally { $archive.Dispose() }
}

try {
    Write-Host ""
    Write-Host "==========================================" -ForegroundColor DarkCyan
    Write-Host "          AUTO DECO INSTALLER" -ForegroundColor Cyan
    Write-Host "      Install / update for GD 2.2091" -ForegroundColor Cyan
    Write-Host "==========================================" -ForegroundColor DarkCyan
    Write-Host ""

    $headers = @{
        "User-Agent" = "AutoDeco-Installer"
        "Accept" = "application/vnd.github+json"
    }

    Write-Info "Checking for the latest published build..."
    $releaseUrl = "https://api.github.com/repos/$Repository/releases/tags/$ReleaseTag"
    $release = Invoke-RestMethod -Uri $releaseUrl -Headers $headers -Method Get
    $asset = $release.assets |
        Where-Object { $_.name -eq $ModFileName } |
        Select-Object -First 1
    if (-not $asset -or -not $asset.browser_download_url) {
        throw "The latest release does not contain $ModFileName. The build may still be publishing."
    }

    $downloadPath = Join-Path $env:TEMP ("AutoDeco-" + [guid]::NewGuid().ToString("N") + ".geode")
    Write-Info "Downloading the latest release..."
    Invoke-WebRequest -Uri $asset.browser_download_url -OutFile $downloadPath -Headers $headers -UseBasicParsing
    if (-not (Test-Path $downloadPath) -or (Get-Item $downloadPath).Length -lt 4096) {
        throw "The downloaded mod is missing or too small to be a valid package."
    }

    Write-Info "Checking the downloaded package..."
    $metadata = Read-ModMetadata -PackagePath $downloadPath
    if ($metadata.id -ne $ExpectedModId) {
        throw "Package ID mismatch. Expected $ExpectedModId, received $($metadata.id)."
    }
    if ($metadata.gd.win -ne $ExpectedGameVersion) {
        throw "This build targets GD $($metadata.gd.win), not GD $ExpectedGameVersion."
    }
    $newVersion = [string]$metadata.version
    Write-Okay "Verified Auto Deco $newVersion for Geometry Dash $ExpectedGameVersion."

    if (-not $ModsPath) {
        $defaultGameData = Join-Path $env:LOCALAPPDATA "GeometryDash"
        if (Test-Path $defaultGameData) {
            $ModsPath = Join-Path $defaultGameData "geode\mods"
        }
        else {
            Write-Host "Couldn't find the standard Geometry Dash data folder."
            $ModsPath = Read-Host "Paste your Geode mods folder path"
            if ([string]::IsNullOrWhiteSpace($ModsPath)) {
                throw "No Geode mods folder was selected."
            }
        }
    }

    $ModsPath = [System.IO.Path]::GetFullPath($ModsPath.Trim('"'))
    $running = @(Get-Process -Name @("GeometryDash", "GeometryDash64") -ErrorAction SilentlyContinue)
    while ($running.Count -gt 0) {
        Write-Host ""
        Write-Host "Close Geometry Dash before installing the mod." -ForegroundColor Yellow
        Read-Host "Press Enter after the game is closed"
        $running = @(Get-Process -Name @("GeometryDash", "GeometryDash64") -ErrorAction SilentlyContinue)
    }

    if (-not (Test-Path $ModsPath)) {
        Write-Info "Creating Geode mods folder: $ModsPath"
        New-Item -ItemType Directory -Path $ModsPath -Force | Out-Null
    }

    $backupDir = Join-Path (Split-Path $ModsPath -Parent) "AutoDeco-Backups"
    New-Item -ItemType Directory -Path $backupDir -Force | Out-Null
    $stamp = Get-Date -Format "yyyyMMdd-HHmmss"
    $targetPath = Join-Path $ModsPath $ModFileName
    $stagedPath = Join-Path $ModsPath ($ModFileName + ".installing")
    $backupPath = Join-Path $backupDir ("jammy.autodeco-" + $stamp + ".geode")

    Copy-Item -Path $downloadPath -Destination $stagedPath -Force
    $hadExisting = Test-Path $targetPath
    if ($hadExisting) {
        $oldMetadata = $null
        try { $oldMetadata = Read-ModMetadata -PackagePath $targetPath }
        catch { Write-Host "Existing package unreadable; it will still be backed up." -ForegroundColor Yellow }

        if ($oldMetadata -and $oldMetadata.id -ne $ExpectedModId) {
            throw "A file named $ModFileName exists, but it is not Auto Deco. Nothing was overwritten."
        }
        Move-Item -Path $targetPath -Destination $backupPath -Force
    }

    try {
        Move-Item -Path $stagedPath -Destination $targetPath -Force
    }
    catch {
        if ($hadExisting -and (Test-Path $backupPath) -and -not (Test-Path $targetPath)) {
            Move-Item -Path $backupPath -Destination $targetPath -Force
        }
        throw
    }

    Get-ChildItem -Path $ModsPath -Filter "*.geode" -File -ErrorAction SilentlyContinue |
        Where-Object { $_.FullName -ne $targetPath } |
        ForEach-Object {
            try {
                $otherMetadata = Read-ModMetadata -PackagePath $_.FullName
                if ($otherMetadata.id -eq $ExpectedModId) {
                    $duplicateBackup = Join-Path $backupDir ($_.Name + "." + $stamp + ".duplicate")
                    Move-Item -Path $_.FullName -Destination $duplicateBackup -Force
                    Write-Info "Moved an older duplicate to AutoDeco-Backups."
                }
            }
            catch { }
        }

    if (Test-Path $stagedPath) { Remove-Item $stagedPath -Force }
    if (Test-Path $downloadPath) { Remove-Item $downloadPath -Force }

    Write-Host ""
    if ($hadExisting) {
        Write-Okay "Updated Auto Deco to $newVersion."
        Write-Info "Previous version backed up to: $backupPath"
    }
    else {
        Write-Okay "Installed Auto Deco $newVersion."
    }
    Write-Host "Install location: $targetPath"
    Write-Host "Restart Geometry Dash to load the mod."
    Write-Host ""
    exit 0
}
catch {
    Write-Host ""
    Write-Host "[Auto Deco] INSTALLATION FAILED" -ForegroundColor Red
    Write-Host $_.Exception.Message -ForegroundColor Red
    Write-Host "Your Geometry Dash level files were not changed." -ForegroundColor Yellow
    if ($stagedPath -and (Test-Path $stagedPath)) {
        Remove-Item $stagedPath -Force -ErrorAction SilentlyContinue
    }
    if ($downloadPath -and (Test-Path $downloadPath)) {
        Remove-Item $downloadPath -Force -ErrorAction SilentlyContinue
    }
    exit 1
}
