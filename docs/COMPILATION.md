# Guide de compilation — My ERP Pro

## Méthode recommandée : GitHub Actions
Le workflow `.github/workflows/build-msi.yml` compile automatiquement le projet sur `windows-latest` avec Visual Studio Build Tools (MSVC 2022 x64), CMake 3.24+ et WiX Toolset v4.0.5.

## Méthode locale (Windows uniquement)
Prérequis : Visual Studio 2022 (charge *Développement Desktop en C++*), CMake 3.24+, .NET SDK et WiX v4 (`dotnet tool install --global wix --version 4.0.5`).

```powershell
# 1. Configurer, compiler, tester et stager
./scripts/build.ps1 -Configuration Release

# 2. Générer le MSI x64
./scripts/package-msi.ps1 -StagingDir "dist/MyERPPro" -OutputMsi "dist/MyERPPro-Setup-x64.msi"

# 3. Vérifier l'intégrité des livrables
./scripts/verify-deliverables.ps1 -StagingDir "dist/MyERPPro" -MsiPath "dist/MyERPPro-Setup-x64.msi"
```
