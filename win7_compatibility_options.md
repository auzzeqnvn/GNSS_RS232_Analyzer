# Các phương án xử lý lỗi tương thích Windows 7 64-bit

Tài liệu này ghi lại thông tin phân tích kỹ thuật và các phương án xử lý sự cố khởi chạy ứng dụng `GNSS_RS232_Analyzer.exe` trên Windows 7.

## 1. Chi tiết lỗi hiện tại
Khi chạy file `.exe` trên Windows 7, hệ thống báo lỗi:
> **Entry Point Not Found:** The procedure entry point `_Z20qEnvironmentVariablePKc` could not be located in the dynamic link library `Qt6Core.dll`.

### Nguyên nhân:
* Ứng dụng hiện tại được biên dịch bằng bộ công cụ **MinGW (GCC)**. Do đó, file thực thi tìm kiếm các ký hiệu hàm được mã hóa theo chuẩn GCC (mangled name bắt đầu bằng `_Z...` như `_Z20qEnvironmentVariablePKc`).
* Bộ DLL đã được vá lỗi từ dự án `crystalidea/qt6windows7` được biên dịch bằng **MSVC** (Microsoft Visual C++), nên các ký hiệu hàm trong đó được mã hóa theo chuẩn MSVC.
* Sự bất đồng bộ về trình biên dịch giữa file thực thi (MinGW) và DLL (MSVC) dẫn đến việc ứng dụng không thể liên kết động khi khởi chạy.

---

## 2. Các phương án đề xuất cho phiên làm việc tiếp theo

### Phương án A: Chuyển sang biên dịch bằng MSVC
Phương án này giữ nguyên bộ DLL đã vá lỗi hiện tại và chuyển đổi trình biên dịch của ứng dụng sang MSVC.

* **Cách thực hiện:**
  1. Tải và cài đặt Qt 6.8.3 phiên bản MSVC 2022 bằng aqt:
     ```powershell
     python -m aqt install-qt windows desktop 6.8.3 win64_msvc2022 -O C:\Qt
     ```
  2. Cấu hình lại CMake để sử dụng trình biên dịch MSVC thay vì MinGW.
  3. Cập nhật đường dẫn Qt trong `build_portable.ps1` sang phiên bản MSVC vừa cài đặt.
  4. Đóng gói lại ứng dụng.

---

### Phương án B: Hạ cấp dự án xuống Qt 5.15.2 (Khuyên dùng)
Phương án này đưa dự án về phiên bản Qt hỗ trợ chính thức và nguyên bản cho Windows 7, loại bỏ hoàn toàn việc sử dụng DLL vá lỗi bên thứ ba.

* **Cách thực hiện:**
  1. Tải và cài đặt Qt 5.15.2 phiên bản MinGW bằng aqt:
     ```powershell
     python -m aqt install-qt windows desktop 5.15.2 win64_mingw81 -O C:\Qt
     ```
  2. Sửa đổi `CMakeLists.txt` để liên kết với `Qt5` thay vì `Qt6` (ví dụ: đổi `Qt6::Core` thành `Qt5::Core`).
  3. Xóa các đoạn code cấu hình đặc thù của Qt 6 trong `CMakeLists.txt` (như hàm `qt_standard_project_setup()`).
  4. Cập nhật `build_portable.ps1` trỏ đến phiên bản Qt 5.15.2 này và loại bỏ bước ghi đè các DLL đã vá lỗi.
  5. Đóng gói lại ứng dụng.
