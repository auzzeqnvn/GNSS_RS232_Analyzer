# Hướng dẫn Build phần mềm trên hệ điều hành Linux

Ứng dụng GNSS RS232 Analyzer được phát triển bằng ngôn ngữ C++20 và framework Qt 6, hỗ trợ biên dịch và chạy native trên các bản phân phối Linux như Linux Mint, Ubuntu, Debian.

## 1. Cài đặt các gói phụ thuộc (Dependencies)

Mở Terminal trên Linux và chạy lệnh cài đặt các công cụ biên dịch và thư viện phát triển của Qt 6:

### A. Đối với Ubuntu / Linux Mint / Debian:
```bash
sudo apt update
sudo apt install -y build-essential cmake qt6-base-dev qt6-serialport-dev
```

### B. Đối với Fedora:
```bash
sudo dnf groupinstall -y "Development Tools"
sudo dnf install -y cmake qt6-qtbase-devel qt6-qtserialport-devel
```

### C. Đối với Arch Linux:
```bash
sudo pacman -Syu --needed base-devel cmake qt6-base qt6-serialport
```

---

## 2. Tiến hành Biên dịch

Phần mềm đã tích hợp sẵn script tự động hóa biên dịch [build_linux.sh](file:///d:/OneDrive%20-%20vlvnz/Mydata/GPS%20test%20-%20RS232/build_linux.sh). Bạn chỉ cần thực hiện các lệnh sau:

```bash
# Cấp quyền thực thi cho script
chmod +x build_linux.sh

# Chạy script để biên dịch và xuất bản
./build_linux.sh
```

Sau khi hoàn thành, thư mục `dist_linux/` sẽ được tạo ra chứa:
- `GNSS_RS232_Analyzer` (File thực thi chính)
- `config.json` (Cấu hình chạy ứng dụng)
- `user_guide_vi.txt` và `user_guide_en.txt` (Hướng dẫn sử dụng)

Để chạy thử ứng dụng:
```bash
cd dist_linux
./GNSS_RS232_Analyzer
```

---

## 3. Hướng dẫn đóng gói AppImage (Tùy chọn)

Để tạo ra một file chạy độc lập (.AppImage) có thể phân phối sang các máy Linux khác mà không cần cài đặt Qt 6 thủ công, bạn có thể sử dụng công cụ `linuxdeployqt`.

1. Tải bản build mới nhất của `linuxdeployqt` (dạng AppImage):
   ```bash
   wget https://github.com/probonopd/linuxdeployqt/releases/download/continuous/linuxdeployqt-continuous-x86_64.AppImage
   chmod +x linuxdeployqt-continuous-x86_64.AppImage
   sudo mv linuxdeployqt-continuous-x86_64.AppImage /usr/local/bin/linuxdeployqt
   ```

2. Đóng gói thư mục phân phối `dist_linux`:
   ```bash
   # Xóa file desktop cũ bị lỗi (nếu có) để tạo mới
   rm -f dist_linux/default.desktop

   # Chạy lại script build_linux.sh để tự động sinh file desktop chuẩn
   ./build_linux.sh

   # Tiến hành đóng gói AppImage
   linuxdeployqt dist_linux/GNSS_RS232_Analyzer -appimage -unsupported-allow-new-glibc -no-translations -qmake=/usr/bin/qmake6
   ```
