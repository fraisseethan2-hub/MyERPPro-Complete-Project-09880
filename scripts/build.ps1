param(
    [string]$Configuration = "Release"
)
$ErrorActionPreference = "Stop"

Write-Host "=== Configuration CMake ($Configuration x64) ===" -ForegroundColor Cyan
cmake -S . -B build -G "Visual Studio 17 2022" -A x64

Write-Host "=== Compilation MSVC ===" -ForegroundColor Cyan
cmake --build build --config $Configuration --parallel

Write-Host "=== Exécution des tests CTest ===" -ForegroundColor Cyan
ctest --test-dir build -C $Configuration --output-on-failure

Write-Host "=== Préparation du staging dist/MyERPPro ===" -ForegroundColor Cyan
cmake --install build --config $Configuration --prefix dist/MyERPPro
Write-Host "Compilation terminée avec succès." -ForegroundColor Green
