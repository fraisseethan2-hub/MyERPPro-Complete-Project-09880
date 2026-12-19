param(
    [string]$StagingDir = "dist/MyERPPro",
    [string]$MsiPath = "dist/MyERPPro-Setup-x64.msi"
)
$ErrorActionPreference = "Stop"

$required = @(
    "MyERPPro.exe",
    "MyERPPro.Core.dll",
    "MyERPPro.Security.dll",
    "MyERPPro.Data.dll",
    "MyERPPro.Inventory.dll",
    "MyERPPro.Sales.dll",
    "MyERPPro.Accounting.dll",
    "MyERPPro.HR.dll",
    "MyERPPro.Business.dll",
    "MyERPPro.Reporting.dll",
    "MyERPPro.UI.dll",
    "Configuration.json",
    "Resources\MyERPPro.ico",
    "Languages\fr-FR.json"
)

$missing = @()
foreach ($file in $required) {
    $full = Join-Path $StagingDir $file
    if (-not (Test-Path $full)) {
        $missing += $file
    } else {
        $size = (Get-Item $full).Length
        Write-Host "[OK] $file ($size octets)" -ForegroundColor Green
    }
}

if (-not (Test-Path $MsiPath)) {
    $missing += $MsiPath
} else {
    $msiSize = (Get-Item $MsiPath).Length
    Write-Host "[OK] $MsiPath ($msiSize octets)" -ForegroundColor Green
}

if ($missing.Count -gt 0) {
    Write-Host "Fichiers manquants :" -ForegroundColor Red
    $missing | ForEach-Object { Write-Host " - $_" -ForegroundColor Red }
    exit 1
}

Write-Host "=== Vérification d'intégrité réussie ===" -ForegroundColor Cyan
