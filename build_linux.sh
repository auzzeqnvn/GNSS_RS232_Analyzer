#!/usr/bin/env bash
# build_linux.sh
# Automate the compilation and packaging of GNSS_RS232_Analyzer on Linux.

set -e

echo "=== 1. Checking Build Dependencies ==="
if [ -f /etc/debian_version ]; then
    echo "Detected Debian/Ubuntu-based system. Checking required packages..."
    REQUIRED_PKGS=("build-essential" "cmake" "qt6-base-dev" "qt6-serialport-dev")
    MISSING_PKGS=()
    for pkg in "${REQUIRED_PKGS[@]}"; do
        if ! dpkg-query -W -f='${Status}' "$pkg" 2>/dev/null | grep -q "ok installed"; then
            MISSING_PKGS+=("$pkg")
        fi
    done

    if [ ${#MISSING_PKGS[@]} -ne 0 ]; then
        echo "Missing dependencies: ${MISSING_PKGS[*]}"
        echo "Please install them by running:"
        echo "  sudo apt update && sudo apt install -y ${MISSING_PKGS[*]}"
        exit 1
    else
        echo "All compiler and Qt 6 dependencies are present."
    fi
else
    echo "Non-Debian system detected. Please ensure g++, cmake, qt6-base, and qt6-serialport packages are installed."
fi

echo "=== 2. Compiling the Application ==="
mkdir -p build_linux
cd build_linux

# Configure with CMake (Release Build)
cmake -DCMAKE_BUILD_TYPE=Release ..

# Compile using all available CPU threads
make -j$(nproc)

echo "=== 3. Organizing Distribution Folder ==="
cd ..
mkdir -p dist_linux

# Copy compiled executable
cp build_linux/GNSS_RS232_Analyzer dist_linux/GNSS_RS232_Analyzer

# Copy user guide files
if [ -f user_guide_vi.txt ]; then
    cp user_guide_vi.txt dist_linux/user_guide_vi.txt
fi
if [ -f user_guide_en.txt ]; then
    cp user_guide_en.txt dist_linux/user_guide_en.txt
fi

# Copy the latest configuration file
if [ -f build/config.json ]; then
    cp build/config.json dist_linux/config.json
elif [ -f dist/config.json ]; then
    cp dist/config.json dist_linux/config.json
fi

# Generate a basic desktop entry file required by linuxdeployqt
echo "=== 4. Creating desktop entry file ==="
cat <<EOF > dist_linux/default.desktop
[Desktop Entry]
Type=Application
Name=GNSS RS232 Analyzer
Exec=GNSS_RS232_Analyzer
Icon=default
Categories=Utility;Development;
EOF

echo "=== Build Completed Successfully! ==="
echo "You can find the runnable binary and configuration files inside 'dist_linux/' directory."
echo "To run the application:"
echo "  cd dist_linux && ./GNSS_RS232_Analyzer"
