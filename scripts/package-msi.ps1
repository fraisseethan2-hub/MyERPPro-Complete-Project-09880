param(
    [string]$StagingDir = "dist/MyERPPro",
    [string]$OutputMsi = "dist/MyERPPro-Setup-x64.msi"
)
$ErrorActionPreference = "Stop"

$FullStaging = (Resolve-Path $StagingDir).Path
Write-Host "=== Génération MSI avec WiX Toolset v4 ===" -ForegroundColor Cyan
Write-Host "Staging : $FullStaging"
Write-Host "Sortie  : $OutputMsi"

wix build Installer/Product.wxs `
    -arch x64 `
    -ext WixToolset.UI.wixext `
    -d StagingDir="$FullStaging" `
    -o "$OutputMsi"

if (-not (Test-Path $OutputMsi)) {
    throw "Échec : le fichier MSI $OutputMsi n'a pas été généré."
}
Write-Host "Installateur MSI généré avec succès : $OutputMsi" -ForegroundColor Green
