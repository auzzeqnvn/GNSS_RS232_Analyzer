# build_portable.ps1
# Automate the creation of GNSS_RS232_Analyzer_Portable.exe

$ErrorActionPreference = "Stop"

Write-Host "0. Forcing rebuild of AboutTab.cpp to update build time..." -ForegroundColor Cyan
$aboutTabPath = "src/ui/panels/AboutTab.cpp"
if (Test-Path $aboutTabPath) {
    $content = Get-Content $aboutTabPath
    $dateStr = Get-Date -Format "yyyy-MM-dd HH:mm:ss"
    # Replace the force rebuild comment line
    $content = $content -replace "// Force rebuild for version 1\.1\.1 time update.*", "// Force rebuild for version 1.1.1 time update - $dateStr"
    Set-Content $aboutTabPath $content
}

Write-Host "1. Rebuilding the application using CMake..." -ForegroundColor Cyan
cmake --build build --config Release

Write-Host "2. Copying the latest files to the dist folder..." -ForegroundColor Cyan
if (-not (Test-Path "dist")) {
    New-Item -ItemType Directory -Path "dist" | Out-Null
}
Copy-Item "build/GNSS_RS232_Analyzer.exe" "dist/GNSS_RS232_Analyzer.exe" -Force
Copy-Item "build/config.json" "dist/config.json" -Force

Write-Host "3. Compressing the dist folder using NanaZip..." -ForegroundColor Cyan
$nanaZipPath = "C:\Users\User\AppData\Local\Microsoft\WindowsApps\7z.exe"
$temp7z = "temp_dist.7z"

if (Test-Path $temp7z) {
    Remove-Item $temp7z -Force
}

# Run NanaZip command to compress files inside dist/ directly into temp_dist.7z
# Using -mx=9 for maximum compression
& $nanaZipPath a -t7z -mx=9 $temp7z .\dist\*

Write-Host "4. Creating the self-extracting portable executable..." -ForegroundColor Cyan
$sfxModule = "C:\Program Files\WindowsApps\40174MouriNaruto.NanaZip_6.5.1767.0_x64__gnj4mf6z9tkrc\NanaZip.Core.Windows.sfx"
$configFile = "sfx_config.txt"
$outputExe = "GNSS_RS232_Analyzer_Portable.exe"

if (Test-Path $outputExe) {
    Remove-Item $outputExe -Force
}

# Concatenate: SFX Module + Config File + 7z Archive
cmd.exe /c "copy /b `"$sfxModule`" + `"$configFile`" + `"$temp7z`" `"$outputExe`""

Write-Host "5. Cleaning up temporary files..." -ForegroundColor Cyan
if (Test-Path $temp7z) {
    Remove-Item $temp7z -Force
}

Write-Host "Portable build completed successfully! Output: $outputExe" -ForegroundColor Green
