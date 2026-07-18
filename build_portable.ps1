# build_portable.ps1
# Automate the creation of GNSS_RS232_Analyzer_Portable.exe (Windows 7 Compatible)

$ErrorActionPreference = "Stop"

Write-Host "0. Forcing rebuild of AboutTab.cpp to update build time..." -ForegroundColor Cyan
$aboutTabPath = "src/ui/panels/AboutTab.cpp"
if (Test-Path $aboutTabPath) {
    $content = Get-Content $aboutTabPath
    $dateStr = Get-Date -Format "yyyy-MM-dd HH:mm:ss"
    # Replace the force rebuild comment line
    $content = $content -replace "// Force rebuild for version 1\.2\.1 time update.*", "// Force rebuild for version 1.2.1 time update - $dateStr"
    # Replace the actual text display value
    $content = $content -replace 'm_timeValue->setText\(QString\("[0-9]{4}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2}"\)\);', ('m_timeValue->setText(QString("' + $dateStr + '"));')
    Set-Content $aboutTabPath $content
}

Write-Host "1. Checking and configuring CMake with Qt 5.15.2..." -ForegroundColor Cyan
# If CMakeCache.txt exists and points to Qt 6, clean build directory
if (Test-Path "build/CMakeCache.txt") {
    $cacheContent = Get-Content "build/CMakeCache.txt"
    if ($cacheContent -match "6\.") {
        Write-Host "Detected old Qt 6 cache. Cleaning build folder to avoid version mismatch..." -ForegroundColor Yellow
        Remove-Item "build" -Recurse -Force -ErrorAction SilentlyContinue
    }
}

if (-not (Test-Path "build")) {
    New-Item -ItemType Directory -Path "build" | Out-Null
}

# Run CMake configure
Write-Host "Configuring CMake..." -ForegroundColor Cyan
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="C:/Qt/5.15.2/mingw81_64" -DCMAKE_CXX_COMPILER="C:/Qt/Tools/mingw810_64/bin/g++.exe" -DCMAKE_C_COMPILER="C:/Qt/Tools/mingw810_64/bin/gcc.exe" -DCMAKE_MAKE_PROGRAM="C:/Qt/Tools/mingw810_64/bin/mingw32-make.exe"

Write-Host "2. Rebuilding the application using CMake..." -ForegroundColor Cyan
cmake --build build --config Release

Write-Host "3. Cleaning and deploying latest files to the dist folder..." -ForegroundColor Cyan
if (Test-Path "dist") {
    Remove-Item "dist" -Recurse -Force -ErrorAction SilentlyContinue
}
New-Item -ItemType Directory -Path "dist" -Force | Out-Null

Copy-Item "build/GNSS_RS232_Analyzer.exe" "dist/GNSS_RS232_Analyzer.exe" -Force
if (-not (Test-Path "build/config.json") -and (Test-Path "backup/config.json")) {
    Copy-Item "backup/config.json" "build/config.json" -Force
}
if (Test-Path "build/config.json") {
    Copy-Item "build/config.json" "dist/config.json" -Force
}
Copy-Item "user_guide_en.txt" "dist/user_guide_en.txt" -Force -ErrorAction SilentlyContinue
Copy-Item "user_guide_vi.txt" "dist/user_guide_vi.txt" -Force -ErrorAction SilentlyContinue
Copy-Item "fuzzy.json" "dist/fuzzy.json" -Force -ErrorAction SilentlyContinue

Write-Host "Running windeployqt from Qt 5.15.2..." -ForegroundColor Cyan
$env:PATH = "C:\Qt\5.15.2\mingw81_64\bin;" + $env:PATH
& "C:\Qt\5.15.2\mingw81_64\bin\windeployqt.exe" --no-translations --no-opengl-sw "dist/GNSS_RS232_Analyzer.exe"

Write-Host "5. Compressing the dist folder using standard 7-Zip..." -ForegroundColor Cyan
$zipPath = "C:\Program Files\7-Zip\7z.exe"
$temp7z = "temp_dist.7z"

if (Test-Path $temp7z) {
    Remove-Item $temp7z -Force
}

# Compress files inside dist/ directly into temp_dist.7z
& $zipPath a -t7z -mx=1 $temp7z .\dist\*

Write-Host "6. Creating the self-extracting portable executable using standard 7z.sfx..." -ForegroundColor Cyan
$sfxModule = "C:\Program Files\7-Zip\7z.sfx"
$configFile = "sfx_config.txt"
$outputExe = "GNSS_RS232_Analyzer_Portable.exe"

if (Test-Path $outputExe) {
    Remove-Item $outputExe -Force
}

# Concatenate: SFX Module + Config File + 7z Archive
cmd.exe /c "copy /b `"$sfxModule`" + `"$configFile`" + `"$temp7z`" `"$outputExe`""

Write-Host "7. Cleaning up temporary files..." -ForegroundColor Cyan
if (Test-Path $temp7z) {
    Remove-Item $temp7z -Force
}

Write-Host "Portable build completed successfully! Output: $outputExe" -ForegroundColor Green
