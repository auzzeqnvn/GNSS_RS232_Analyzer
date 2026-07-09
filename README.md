# GNSS RS232 Analyzer

**GNSS RS232 Analyzer** là ứng dụng desktop viết bằng C++20 và Qt 6, được thiết kế để phân tích chất lượng tín hiệu GNSS/GPS qua kết nối RS232 phục vụ công tác kiểm thử sản phẩm trong dây chuyền sản xuất.

Ứng dụng hỗ trợ đọc dữ liệu thời gian thực (realtime), cấu hình thiết bị tạm thời, tính toán điểm số chất lượng (Overall Score) dựa trên các trọng số tùy chỉnh, chẩn đoán lỗi và ghi lại nhật ký (log) đầy đủ.

---

## 🌟 Tính Năng Chính

* **Kết nối RS232 Realtime:** Tự động phát hiện, kết nối và cấu hình linh hoạt các thông số cổng serial (Baudrate, Parity, Stop bits, Flow control).
* **Hỗ trợ đa giao thức (Multi-profile):** Hỗ trợ xử lý dữ liệu NMEA tiêu chuẩn và các lệnh độc quyền (proprietary commands) của **u-blox, Quectel, PAIR, PMTK**.
* **Đóng gói Đồ họa & Trực quan hóa dữ liệu (Mới):**
  * **Đồ thị Skyplot (Skyplot Map):** Biểu diễn chòm vệ tinh trực quan theo hệ toạ độ cực (Azimuth/Elevation) và mã màu chất lượng C/N₀.
  * **Bảng Phân tích Góc ngẩng (Elevation Bins):** Đánh giá chi tiết tín hiệu theo 5 khoảng góc ngẩng ($0^\circ - 90^\circ$), đếm số lượng tracked/used/good, tính median C/N₀ và độ lệch (residual) so với mốc kì vọng.
* **Bù hao mòn tín hiệu theo Thời tiết (Mới):** 
  * Cho phép chọn điều kiện thời tiết (Trời tốt, Mây mù, Mưa) trực tiếp tại màn hình Dashboard để áp dụng hệ số bù (dB-Hz) tương ứng vào giải thuật C/N₀ và Expected C/N₀, đảm bảo chấm điểm khách quan.
  * Tự động reset lựa chọn thời tiết khi khởi động để bắt buộc người vận hành xác lập lại.
* **Bộ chẩn đoán lỗi thông minh nâng cao (Diagnosis Engine):**
  * Phân tích dữ liệu nhận được để tự động đưa ra các chẩn đoán lỗi chi tiết bám sát quy chuẩn: `DATA_QUALITY_INVALID`, `RF_INTERFERENCE_OR_JAMMING`, `HIGH_ELEVATION_SIGNAL_WEAK`, `SYSTEM_RF_PATH_WEAK`, `LOW_ELEVATION_MULTIPATH_OR_NLOS`, `POOR_SATELLITE_GEOMETRY`...
* **Hệ thống ghi log chuyên sâu:**
  * **Raw log:** Ghi lại toàn bộ dữ liệu thô nhận được từ cổng RS232.
  * **Window log & Summary log:** Lưu trữ kết quả phân tích theo chu kỳ và tổng kết ca test.
  * **Event log:** Ghi nhận các sự kiện kết nối, cấu hình và lỗi hệ thống.
* **Giao diện thân thiện:** Thiết kế dạng Tab rõ ràng nâng cấp bộ QTabWidget trực quan hóa, tối ưu hóa cho kỹ thuật viên vận hành kiểm thử trên Windows & Linux.

---

## 🛠️ Công Nghệ Sử Dụng

* **Ngôn ngữ:** C++20 (Yêu cầu trình biên dịch hỗ trợ C++20 như MSVC 2022, GCC 11+, Clang 13+).
* **Framework:** Qt 6 (Qt Core, Qt Widgets, Qt SerialPort).
* **Hệ thống build:** CMake (yêu cầu tối thiểu bản 3.24).
* **Nền tảng mục tiêu:** Windows (10/11) và Linux.

---

## 📂 Cấu Trúc Thư Mục Dự Án

```text
├── .agents/             # Cấu hình môi trường agent
├── src/
│   ├── main.cpp         # Điểm khởi đầu ứng dụng
│   ├── app/             # Controller điều phối luồng kiểm thử
│   ├── config/          # Quản lý cấu hình ứng dụng và đa ngôn ngữ
│   ├── ui/              # Các thành phần giao diện người dùng (Tabs, MainWindow)
│   ├── serial/          # Quản lý kết nối và truyền nhận dữ liệu cổng Serial
│   ├── protocol/        # Bộ phân tích cú pháp gói tin (NMEA, UBX, proprietary)
│   ├── analysis/        # Xử lý phân tích chất lượng dữ liệu thời gian thực
│   ├── scoring/         # Động cơ tính điểm chất lượng GNSS
│   ├── diagnosis/       # Bộ chẩn đoán sự cố tín hiệu/thiết bị
│   └── logging/         # Quản lý ghi file nhật ký kiểm thử
├── CMakeLists.txt       # File cấu hình build CMake chính
└── README.md            # Tài liệu hướng dẫn sử dụng
```

---

## 🚀 Hướng Dẫn Biên Dịch & Chạy Dự Án

### Yêu cầu hệ thống:
1. Đã cài đặt **Qt 6.x** (bao gồm module `Qt SerialPort`).
2. Đã cài đặt **CMake (>= 3.24)**.
3. Trình biên dịch hỗ trợ C++20 (ví dụ: MSVC trên Windows, GCC/G++ trên Linux).

### Các bước biên dịch:

#### 1. Trên Windows (Sử dụng Command Prompt hoặc PowerShell):

```powershell
# Tạo thư mục build và di chuyển vào đó
mkdir build
cd build

# Cấu hình dự án bằng CMake (Chỉ định đường dẫn cài đặt Qt nếu CMake không tự tìm thấy)
cmake -DCMAKE_PREFIX_PATH="C:/Qt/6.x/msvc2022_64" ..

# Biên dịch ứng dụng
cmake --build . --config Release
```

#### 2. Trên Linux:

```bash
# Tạo thư mục build
mkdir build && cd build

# Cấu hình dự án
cmake -DCMAKE_PREFIX_PATH="/opt/Qt/6.x/gcc_64" ..

# Biên dịch ứng dụng
cmake --build . --config Release
```

Sau khi biên dịch hoàn tất, file chạy `GNSS_RS232_Analyzer` sẽ nằm trong thư mục `build/Release` (trên Windows) hoặc `build/` (trên Linux).

---

## 📄 Giấy phép

Dự án này được phát triển phục vụ cho các mục đích kiểm thử sản xuất. Bản quyền thuộc về tác giả dự án.
