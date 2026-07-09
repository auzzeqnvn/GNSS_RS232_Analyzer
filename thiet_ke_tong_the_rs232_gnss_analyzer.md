# Thiết kế tổng thể phần mềm RS232 GNSS Analyzer

**Công nghệ lựa chọn:** C++20 + Qt 6 Widgets + Qt SerialPort + CMake  
**Mục tiêu nền tảng:** Windows và Linux  
**Mục tiêu sử dụng:** Phần mềm desktop phục vụ kiểm thử thiết bị GNSS/GPS qua RS232, phân tích chất lượng tín hiệu, độ ổn định định vị, chất lượng đường truyền serial và sinh log kiểm thử.

---

## 1. Mục tiêu thiết kế

Phần mềm cần đáp ứng các mục tiêu chính:

```text
- Chạy ổn định trên Windows và Linux.
- Dễ biên dịch bằng CMake.
- Giao diện desktop rõ ràng, phù hợp kỹ thuật viên kiểm thử.
- Đọc dữ liệu RS232 realtime.
- Gửi lệnh đọc thông tin thiết bị.
- Gửi lệnh kích hoạt NMEA và proprietary message.
- Hỗ trợ profile NMEA only, u-blox, Quectel.
- Chỉ áp dụng cấu hình proprietary tạm thời cho lần test hiện tại.
- Test trong 1 phút, 2 phút hoặc 5 phút; mặc định 2 phút.
- Phân tích realtime dữ liệu NMEA/UBX/PQTM/PAIR/PMTK.
- Đánh giá chất lượng GPS/GNSS theo nhiều điểm thành phần.
- Cho phép cấu hình trọng số Overall Score.
- Hiển thị chất lượng RS232 lên giao diện.
- Ghi Raw log, Summary log, Window log, Event log theo ngày.
- Có module chẩn đoán nguyên nhân nghi ngờ.
```

---

## 2. Cơ sở lựa chọn công nghệ

### 2.1. Qt 6 Widgets

Qt Widgets phù hợp cho phần mềm desktop dạng kỹ thuật, có nhiều bảng trạng thái, cấu hình, biểu đồ và log. Giao diện không cần quá hiện đại kiểu web, nhưng cần ổn định, phản hồi nhanh và dễ triển khai.

Sử dụng Qt Widgets cho các thành phần:

```text
MainWindow
TabWidget
GroupBox
TableView
TreeView
PlainTextEdit
ProgressBar
StatusBar
Dialog cấu hình
```

### 2.2. Qt SerialPort

Qt SerialPort dùng để quản lý cổng RS232/COM/ttyUSB:

```text
- Liệt kê cổng serial.
- Mở/đóng cổng.
- Cấu hình baudrate, data bits, parity, stop bits, flow control.
- Đọc dữ liệu bất đồng bộ.
- Gửi lệnh xuống thiết bị.
- Lấy thông tin lỗi serial ở mức API.
```

### 2.3. CMake

CMake dùng làm build system chính:

```text
- Build thống nhất Windows/Linux.
- Dễ tích hợp Qt 6.
- Dễ chia project thành nhiều module/library.
- Dễ thêm unit test parser/scoring.
- Dễ đóng gói bằng CPack hoặc script riêng.
```

### 2.4. C++20

C++20 được dùng cho phần lõi xử lý:

```text
- Parser binary/ASCII hiệu năng tốt.
- Kiểm soát bộ nhớ và luồng xử lý tốt.
- Dễ tạo ứng dụng native.
- Không cần runtime ngoài như Python.
- Phù hợp tool kiểm thử sản xuất chạy lâu dài.
```

---

## 3. Kiến trúc tổng thể

Phần mềm được thiết kế theo kiến trúc nhiều lớp:

```text
┌─────────────────────────────────────────────────────────────┐
│                         UI Layer                             │
│  MainWindow, Panels, Tables, Charts, Dialogs, Status Views    │
└───────────────────────────▲─────────────────────────────────┘
                            │ Qt signals/slots, ViewModel
┌───────────────────────────┴─────────────────────────────────┐
│                    Application Service Layer                  │
│  TestController, SessionManager, CommandOrchestrator          │
└───────────────────────────▲─────────────────────────────────┘
                            │ Events / Data Models
┌───────────────────────────┴─────────────────────────────────┐
│                       Analysis Layer                          │
│  RealtimeAnalyzer, WindowAnalyzer, Scoring, Diagnosis          │
└───────────────────────────▲─────────────────────────────────┘
                            │ Parsed GNSS messages
┌───────────────────────────┴─────────────────────────────────┐
│                       Protocol Layer                          │
│  NMEA Parser, UBX Parser, Quectel PQTM/PAIR/PMTK Parser        │
└───────────────────────────▲─────────────────────────────────┘
                            │ Raw bytes / Raw lines
┌───────────────────────────┴─────────────────────────────────┐
│                    Communication Layer                        │
│  SerialPortManager, SerialReaderWorker, CommandSender          │
└───────────────────────────▲─────────────────────────────────┘
                            │ RS232
┌───────────────────────────┴─────────────────────────────────┐
│                         Device                               │
│               External device / GNSS module                   │
└─────────────────────────────────────────────────────────────┘

Side services:
- ConfigManager
- ProfileManager
- LoggerManager
- FileExporter
- ErrorReporter
```

---

## 4. Các module chính

## 4.1. UI Layer

### 4.1.1. MainWindow

`MainWindow` là cửa sổ chính, chứa toàn bộ panel và điều phối trạng thái giao diện.

Nhiệm vụ:

```text
- Hiển thị menu, toolbar, status bar.
- Chứa các tab/panel chính.
- Nhận signal từ TestController.
- Cập nhật UI theo trạng thái test.
- Không trực tiếp parse dữ liệu hoặc đọc serial.
```

Các vùng giao diện đề xuất:

```text
1. Connection Panel
2. Test Configuration Panel
3. Device Information Panel
4. Live GNSS Panel
5. Satellite/Signal Table Panel
6. RF/Antenna Panel
7. RS232 Link Quality Panel
8. Window Analysis Panel
9. Score & Diagnosis Panel
10. Log Panel
11. Raw Monitor Panel
```

### 4.1.2. Connection Panel

Cho phép chọn:

```text
COM port / ttyUSB
Baudrate
Data bits
Parity
Stop bits
Flow control
Connect / Disconnect
Refresh port list
```

Hiển thị:

```text
Connection state
RX bytes
TX bytes
Last RX timestamp
Serial error count
```

### 4.1.3. Test Configuration Panel

Cho phép chọn:

```text
Test duration:
  - 1 minute
  - 2 minutes
  - 5 minutes

Default:
  - 2 minutes

GNSS profile:
  - Auto detect
  - NMEA only
  - u-blox
  - Quectel

Static position test:
  - On / Off

Proprietary apply mode:
  - Temporary only
```

Nguyên tắc:

```text
- Không cho chọn save-to-flash ở phiên bản mặc định.
- Không gửi lệnh proprietary nếu profile chưa xác định an toàn.
- Test duration chỉ nhận giá trị 60/120/300 giây.
```

### 4.1.4. Device Information Panel

Hiển thị:

```text
IMEI
Device type
Device firmware
GNSS vendor
GNSS module
GNSS firmware
GNSS protocol version
Supported constellation
Supported signals
Profile detection result
```

### 4.1.5. Live GNSS Panel

Hiển thị realtime:

```text
Fix status
Fix valid
Latitude
Longitude
Altitude
Speed
Heading
Used satellites
Visible satellites
HDOP
PDOP
VDOP
hAcc / EPE_2D
vAcc / EPE_3D
Average C/N0 used
```

### 4.1.6. Satellite/Signal Table Panel

Bảng vệ tinh/tín hiệu:

```text
GNSS | SV ID | Signal | C/N0 | Elevation | Azimuth | Used | prRes | Quality | Health
```

Yêu cầu:

```text
- Cập nhật realtime.
- Phân biệt vệ tinh nhìn thấy và vệ tinh được dùng.
- Nhóm theo hệ GNSS: GPS, GLONASS, Galileo, BeiDou, QZSS, NavIC.
- Nếu có UBX-NAV-SIG hoặc PQTM tương ứng, hiển thị theo từng tín hiệu.
```

### 4.1.7. RF/Antenna Panel

Hiển thị:

```text
Jamming state
Noise per ms
RF warning count
RF critical count
Antenna status
Antenna power
Antenna open count
Antenna short count
```

Nếu profile không hỗ trợ RF/antenna:

```text
RF/Jamming Status : Unavailable for this profile
Antenna Status    : Unavailable for this profile
```

Không được hiển thị “OK” khi không có dữ liệu.

### 4.1.8. RS232 Link Quality Panel

Hiển thị rõ chất lượng đường truyền serial:

```text
RX bytes
TX bytes
Valid NMEA count
Invalid NMEA checksum count
Valid UBX/PQTM/PAIR/PMTK count
Invalid proprietary checksum count
Parser error count
Unknown message count
Message gap count
Serial timeout count
Framing error count
Parity error count
Overrun error count
Serial Quality Score
```

Nếu lỗi serial cao, UI phải cảnh báo:

```text
Kết quả GNSS có thể không đáng tin cậy vì đường truyền RS232 có nhiều lỗi.
```

### 4.1.9. Window Analysis Panel

Hiển thị các pha 30 giây:

```text
Window | Start-End | Avg C/N0 Used | Used SV | hAcc/EPE | HDOP | Fix Ratio | RF | Serial | Score
```

Số window:

```text
1 phút  -> 2 windows
2 phút  -> 4 windows
5 phút  -> 10 windows
```

### 4.1.10. Score & Diagnosis Panel

Hiển thị:

```text
Signal Score
Accuracy Score
Fix Score
Stability Score
RF Health Score
Serial Quality Score
Overall Score
Result: Excellent / Good / Fair / Poor / Fail

Suspected Cause
Confidence
Evidence
Recommended Action
```

### 4.1.11. Log Panel

Hiển thị:

```text
Raw log path
Summary log path
Window log path
Event log path
Open log folder
Export summary
```

---

## 4.2. Application Service Layer

## 4.2.1. TestController

`TestController` là module điều phối phiên test.

Nhiệm vụ:

```text
- Nhận yêu cầu Start/Stop từ UI.
- Kiểm tra cấu hình test.
- Mở/đóng serial thông qua SerialPortManager.
- Gửi lệnh đọc thông tin thiết bị.
- Gọi ProfileManager để nhận dạng module.
- Gửi lệnh kích hoạt NMEA/proprietary.
- Bắt đầu bộ đếm thời gian test.
- Nhận parsed message từ Protocol Layer.
- Đẩy dữ liệu sang Analysis Layer.
- Kết thúc test, tạo summary, yêu cầu logger ghi file.
- Gửi signal cập nhật UI.
```

Trạng thái chính:

```cpp
enum class TestState {
    Idle,
    Connecting,
    Connected,
    ReadingDeviceInfo,
    DetectingGnssProfile,
    ConfiguringGnss,
    Running,
    Stopping,
    Completed,
    Error
};
```

## 4.2.2. SessionManager

Quản lý thông tin một phiên test:

```text
Session ID
Start time
End time
Duration
IMEI
Device type
GNSS profile
Log paths
Runtime statistics
```

Mỗi lần nhấn Start Test tạo một `TestSession`.

## 4.2.3. CommandOrchestrator

Điều phối lệnh gửi xuống thiết bị:

```text
- Lệnh đọc IMEI/device type.
- Lệnh query module version.
- Lệnh query output message hiện tại.
- Lệnh bật NMEA.
- Lệnh bật proprietary temporary.
- Lệnh disable/restore sau test.
```

Yêu cầu:

```text
- Có hàng đợi command.
- Có timeout từng command.
- Có cơ chế retry giới hạn.
- Có validate ACK/response nếu protocol hỗ trợ.
- Ghi toàn bộ TX vào raw log.
```

---

## 4.3. Communication Layer

## 4.3.1. SerialPortManager

Quản lý `QSerialPort`.

Nhiệm vụ:

```text
- Liệt kê serial ports.
- Mở cổng.
- Đóng cổng.
- Cấu hình baudrate/data/parity/stop/flow.
- Ghi dữ liệu TX.
- Nhận dữ liệu RX.
- Báo lỗi serial.
```

Không parse dữ liệu trong lớp này.

## 4.3.2. SerialReaderWorker

Đọc dữ liệu từ serial theo cơ chế bất đồng bộ.

Yêu cầu:

```text
- Không chặn UI thread.
- Đẩy raw bytes vào ProtocolDispatcher.
- Đếm RX bytes.
- Đánh dấu timestamp PC ngay khi nhận dữ liệu.
- Ghi raw RX vào RawLogger.
```

Khuyến nghị threading:

```text
UI Thread:
  - MainWindow
  - Panel updates

Serial Thread:
  - QSerialPort
  - SerialReaderWorker
  - CommandSender

Analysis Thread:
  - Parser
  - RealtimeAnalyzer
  - WindowAnalyzer
  - Scoring partial
```

Với Qt, `QSerialPort` nên được tạo và sử dụng trong cùng thread sở hữu nó.

## 4.3.3. CommandSender

Gửi command:

```text
- ASCII NMEA command.
- UBX binary command.
- Quectel PQTM/PAIR/PMTK command.
```

Nhiệm vụ:

```text
- Tự thêm CRLF cho ASCII command nếu cần.
- Tự tính checksum NMEA-style nếu command profile chỉ lưu payload.
- Tự build UBX frame và checksum UBX.
- Ghi TX vào raw log.
```

---

## 4.4. Protocol Layer

## 4.4.1. ProtocolDispatcher

Nhận raw bytes, phân loại protocol:

```text
$xxxxx...*CS\r\n       -> NMEA / PQTM / PAIR / PMTK ASCII
0xB5 0x62 ...          -> UBX binary
Unknown bytes          -> Unknown / skipped
```

Nhiệm vụ:

```text
- Buffer dữ liệu chưa hoàn chỉnh.
- Tách từng message.
- Gọi parser tương ứng.
- Ghi parser error nếu checksum sai hoặc frame lỗi.
- Không làm mất raw data dù parser lỗi.
```

## 4.4.2. NmeaParser

Parse:

```text
GGA
GSA
GSV
RMC
VTG
GST
GNS nếu có
```

Output chuẩn hóa thành common model:

```cpp
struct NmeaGgaData;
struct NmeaGsaData;
struct NmeaGsvData;
struct NmeaRmcData;
struct NmeaVtgData;
struct NmeaGstData;
```

## 4.4.3. UbxParser

Parse UBX:

```text
UBX-MON-VER
UBX-NAV-PVT
UBX-NAV-SAT
UBX-NAV-SIG
UBX-NAV-STATUS
UBX-MON-RF
UBX-MON-IO
UBX-MON-MSGPP
ACK-ACK
ACK-NAK
```

Yêu cầu:

```text
- Validate UBX checksum.
- Decode little-endian đúng.
- Không crash khi payload length không đúng.
- Hỗ trợ message version nếu payload có field version.
```

## 4.4.4. Quectel Parser

Tách thành các parser con:

```text
QuectelPqtmParser
QuectelPairParser
QuectelPmtkParser
QuectelPqParser
```

Parse các nhóm:

```text
PQTMVERNO
PQTMEPE
PQTMPVT
PQTMDOP
PQTMNAV
PQTMPL
PQTMVEL
PQTMJAMMINGSTATUS
PQTMANTENNASTATUS
PAIR020
PAIR062/063 response
PAIRSPF
PMTK705
PMTK001 ACK
PQEPE
PQJAM
```

Yêu cầu:

```text
- Parser phải tolerant với field thiếu.
- Nếu bản tin có biến thể theo firmware, không crash.
- Field không parse được thì đánh dấu unavailable.
```

## 4.4.5. ChecksumValidator

Hỗ trợ:

```text
NMEA-style XOR checksum:
  Dùng cho NMEA, PQTM, PAIR, PMTK, PQ.

UBX checksum:
  CK_A, CK_B trên class, id, length, payload.
```

---

## 4.5. GNSS Profile Layer

## 4.5.1. GnssProfileManager

Nhiệm vụ:

```text
- Quản lý profile NMEA only, u-blox, Quectel.
- Auto-detect module.
- Load profile từ config JSON.
- Sinh danh sách command cần gửi.
- Kiểm tra lệnh nào an toàn temporary only.
- Cấm lệnh save-to-flash/NVM.
```

## 4.5.2. NmeaOnlyProfile

Bật/đọc:

```text
GGA
GSA
GSV
RMC
VTG
GST nếu hỗ trợ
```

Không gửi proprietary command.

## 4.5.3. UbloxProfile

Các bước:

```text
1. Gửi UBX-MON-VER để lấy version/module.
2. Bật output NMEA cần thiết nếu cần.
3. Bật UBX-NAV-PVT, NAV-SAT, NAV-SIG, NAV-STATUS, MON-RF, MON-IO.
4. Chỉ cấu hình RAM layer.
5. Không ghi BBR/Flash.
6. Sau test restore hoặc disable message test.
```

## 4.5.4. QuectelProfile

Gồm các family:

```text
- lg29xp_lgx80p
- lc29h_lc79h
- lc26g_lc76g_lc86g
- legacy_pmtk_pq
- l89_r2
- unknown_quectel
```

Nguyên tắc:

```text
- Query version trước.
- Query output setting nếu hỗ trợ.
- Bật NMEA/proprietary theo family.
- Không gửi save command.
- Không đổi baudrate.
- Không đổi GNSS search mode.
- Disable/restore sau test.
```

Blacklist mặc định:

```text
PQTMSAVEPAR
PAIR513
PAIR511
PQBAUD
PQTMCFGUART
PMTK251
Các lệnh save-to-flash/NVM
Các lệnh cold/full reset
Các lệnh đổi constellation/search mode
```

---

## 4.6. GNSS Data Model Layer

Các model chính:

```cpp
struct DeviceInfo {
    std::string imei;
    std::string deviceType;
    std::string deviceFirmware;
    std::string hardwareVersion;
};

struct GnssModuleInfo {
    GnssVendor vendor;
    std::string moduleName;
    std::string firmwareVersion;
    std::string protocolVersion;
    std::vector<std::string> supportedConstellations;
    std::vector<std::string> supportedSignals;
};

struct GnssFixState {
    bool valid;
    FixType fixType;
    double latitude;
    double longitude;
    double altitudeM;
    double speedKmh;
    double headingDeg;
    int usedSatellites;
    int visibleSatellites;
    double hdop;
    double pdop;
    double vdop;
    std::optional<double> hAccM;
    std::optional<double> vAccM;
    std::optional<double> epe2dM;
    std::optional<double> epe3dM;
};

struct SatelliteInfo {
    GnssSystem system;
    int svId;
    std::optional<int> elevationDeg;
    std::optional<int> azimuthDeg;
    std::optional<double> cnoDbHz;
    bool usedInFix;
    std::optional<double> pseudorangeResidualM;
    std::optional<int> qualityIndicator;
    std::optional<int> health;
};

struct SignalInfo {
    GnssSystem system;
    int svId;
    std::string signalId;
    std::optional<double> cnoDbHz;
    bool prUsed;
    bool crUsed;
    bool doUsed;
    std::optional<double> pseudorangeResidualM;
};

struct RfStatus {
    Availability availability;
    JammingState jammingState;
    AntennaStatus antennaStatus;
    AntennaPower antennaPower;
    std::optional<double> noisePerMs;
};

struct SerialStatus {
    uint64_t rxBytes;
    uint64_t txBytes;
    uint64_t validMessageCount;
    uint64_t checksumErrorCount;
    uint64_t parserErrorCount;
    uint64_t messageGapCount;
    uint64_t timeoutCount;
    uint64_t framingErrorCount;
    uint64_t parityErrorCount;
    uint64_t overrunErrorCount;
};
```

---

## 4.7. Analysis Layer

## 4.7.1. RealtimeAnalyzer

Nhiệm vụ:

```text
- Nhận parsed GNSS messages.
- Cập nhật trạng thái GNSS mới nhất.
- Tính chỉ số realtime.
- Phát hiện event bất thường.
- Đẩy dữ liệu cho UI.
```

Chỉ số realtime:

```text
Average C/N0 used
Median C/N0 used
Used satellite count
Visible satellite count
HDOP/PDOP
hAcc/EPE
Fix valid
Fix type
RF state
Serial quality
```

## 4.7.2. SignalAnalyzer

Tính:

```text
C/N0 average all tracked
C/N0 average used
C/N0 median used
C/N0 min/max/stddev
Số vệ tinh C/N0 >= 20/30/35/40
C/N0 by constellation
C/N0 by signal
C/N0 stability
```

## 4.7.3. AccuracyAnalyzer

Tính:

```text
Average hAcc / EPE_2D
Median hAcc / EPE_2D
P95 hAcc / EPE_2D
Max hAcc / EPE_2D
Average vAcc / EPE_3D
HDOP/PDOP/VDOP statistics
Pseudorange residual statistics
Speed accuracy nếu có
Heading accuracy nếu có
```

Fallback:

```text
Nếu không có hAcc/EPE:
  - Dùng HDOP/PDOP làm chỉ số phụ.
  - Đánh dấu Accuracy Estimate unavailable.
  - Giảm confidence của diagnosis liên quan accuracy.
```

## 4.7.4. FixStabilityAnalyzer

Tính:

```text
3D fix ratio
2D fix ratio
No fix ratio
Fix valid ratio
Fix loss count
Longest no-fix duration
Total no-fix duration
TTFF
Reacquisition time
Fix mode transition count
```

## 4.7.5. StaticPositionAnalyzer

Chỉ chạy đầy đủ khi `static_position_test = true`.

Tính:

```text
Mean latitude/longitude
CEP50
CEP95
RMS horizontal jitter
Max horizontal drift
Average speed while static
Max speed while static
Heading variation while static
Position jump count
```

## 4.7.6. Rs232QualityAnalyzer

Tính:

```text
Checksum error rate
Parser error rate
Message gap rate
Timeout rate
Framing error rate
Parity error rate
Overrun error rate
Serial Quality Score
```

Nếu serial quality thấp:

```text
- Giảm độ tin cậy kết quả GNSS.
- Diagnosis Engine phải ưu tiên khả năng lỗi đường truyền.
```

## 4.7.7. WindowAnalyzer

Cứ 30 giây tạo một `WindowSummary`.

Mỗi window gồm:

```text
Average C/N0 used
Median C/N0 used
Used satellites average
Visible satellites average
Average HDOP/PDOP
Average hAcc/EPE_2D
Average pseudorange residual
3D fix ratio
No fix duration
RF warning count
RF critical count
Serial error count
Position drift
Window score
```

---

## 4.8. Scoring Layer

## 4.8.1. Các điểm thành phần

```text
Signal Score
Accuracy Score
Fix Score
Stability Score
RF Health Score
Serial Quality Score
Overall Score
```

## 4.8.2. ScoreConfig

Load từ JSON:

```json
{
  "normalize_weights": true,
  "overall_weights": {
    "signal_score": 0.25,
    "accuracy_score": 0.25,
    "fix_score": 0.20,
    "stability_score": 0.15,
    "rf_health_score": 0.10,
    "serial_quality_score": 0.05
  }
}
```

Nếu tổng trọng số không bằng 1.0:

```text
- Tự normalize.
- Ghi warning vào Event log.
- Hiển thị warning trên UI.
```

## 4.8.3. Overall Score

Công thức:

```text
OverallScore =
  SignalScore        * W_signal
+ AccuracyScore      * W_accuracy
+ FixScore           * W_fix
+ StabilityScore     * W_stability
+ RFHealthScore      * W_rf
+ SerialQualityScore * W_serial
```

Phân loại:

```text
90–100 : Excellent
80–89  : Good
70–79  : Fair
50–69  : Poor
< 50   : Fail
```

---

## 4.9. Diagnosis Layer

## 4.9.1. DiagnosisEngine

Output:

```text
Suspected Cause
Confidence
Evidence
Recommended Action
```

Các nhóm nguyên nhân:

```text
- Weak antenna / antenna cable loss
- Active antenna power issue
- RF interference / jamming
- Chassis/enclosure/common-mode interference
- Multipath/reflection
- Poor sky view / blocked environment
- RS232 communication issue
- Unknown / insufficient data
```

## 4.9.2. Logic chẩn đoán mẫu

### Nghi anten yếu

Điều kiện:

```text
Average C/N0 used thấp
Used satellites ít
hAcc/EPE xấu
Không có serial error đáng kể
Không có RF jamming critical
```

### Nghi nhiễu RF/chassis

Điều kiện:

```text
C/N0 tụt theo window
Jamming warning/critical
Noise per ms tăng
Fix loss xuất hiện cùng thời điểm RF warning
Test case vỏ chạm chassis có kết quả xấu hơn
```

### Nghi multipath

Điều kiện:

```text
C/N0 không thấp
Visible satellites đủ
Pseudorange residual cao
hAcc/EPE xấu
Static position drift cao
```

### Nghi RS232

Điều kiện:

```text
Checksum error cao
Parser error cao
Framing/parity/overrun error cao
Message gap bất thường
GNSS RF/fix không tương quan với lỗi hiển thị
```

---

## 4.10. Logging Layer

## 4.10.1. LoggerManager

Nhiệm vụ:

```text
- Tạo thư mục log theo ngày.
- Tạo tên file theo timestamp + IMEI.
- Quản lý RawLogger, SummaryLogger, WindowLogger, EventLogger.
- Đảm bảo flush định kỳ.
- Không làm chậm luồng serial.
```

## 4.10.2. Cấu trúc thư mục log

```text
logs/
  2026-07-07/
    raw/
      20260707_090000_IMEI867123456789012.raw.log
    summary/
      20260707_090000_IMEI867123456789012.summary.json
      20260707_090000_IMEI867123456789012.summary.csv
    windows/
      20260707_090000_IMEI867123456789012.windows.csv
    events/
      20260707_090000_IMEI867123456789012.events.csv
```

## 4.10.3. Raw Log

Lưu toàn bộ dữ liệu RX/TX:

```text
PC timestamp
GNSS timestamp nếu có
Direction: RX/TX
Protocol: NMEA/UBX/PQTM/PAIR/PMTK/UNKNOWN
Message name
Raw ASCII
Raw HEX
Checksum status
Parser status
Note
```

## 4.10.4. Summary Log

Lưu kết quả cuối:

```text
Device info
GNSS module info
Test config
Signal statistics
Accuracy statistics
Fix statistics
Static stability
RF status
Serial status
Scores
Diagnosis
Log paths
```

Định dạng chính:

```text
JSON
```

Có thể export thêm:

```text
CSV
```

## 4.10.5. Window Log

Mỗi dòng là một window 30 giây:

```text
window_index
start_s
end_s
avg_cno_used
used_sv
visible_sv
avg_hacc_m
avg_hdop
fix_3d_ratio
rf_warning
serial_errors
window_score
```

## 4.10.6. Event Log

Lưu sự kiện bất thường:

```text
time
event_type
severity
message
evidence
```

Ví dụ event:

```text
FIX_LOST
FIX_RECOVERED
RF_WARNING
RF_CRITICAL
ANTENNA_OPEN
ANTENNA_SHORT
SERIAL_CHECKSUM_ERROR
SERIAL_TIMEOUT
SCORE_WEIGHT_NORMALIZED
PROFILE_DETECTION_FAILED
```

---

## 4.11. Configuration Layer

## 4.11.1. AppConfig

File: `config/app_config.json`

```json
{
  "default_baudrate": 115200,
  "default_test_duration_seconds": 120,
  "allowed_test_durations_seconds": [60, 120, 300],
  "window_seconds": 30,
  "default_gnss_profile": "auto",
  "static_position_test_default": true,
  "log_root": "logs",
  "proprietary_apply_mode": "temporary_only"
}
```

## 4.11.2. ScoreConfig

File: `config/score_config.json`

Chứa trọng số score tổng và score thành phần.

## 4.11.3. ThresholdConfig

File: `config/thresholds.json`

Chứa ngưỡng:

```text
C/N0
Used satellites
HDOP/PDOP
hAcc/EPE
Fix ratio
Serial error rate
CEP95
RF/jamming status
```

## 4.11.4. GnssProfilesConfig

File: `config/gnss_profiles.json`

Chứa:

```text
NMEA profile
u-blox profile
Quectel profiles
Command blacklist
Temporary-only rules
```

---

## 5. Luồng xử lý chính

## 5.1. Start Test Flow

```text
1. Người dùng chọn COM port, baudrate, test duration, GNSS profile.
2. Nhấn Connect.
3. SerialPortManager mở cổng.
4. UI chuyển sang trạng thái Connected.
5. Người dùng nhấn Start Test.
6. TestController tạo TestSession.
7. LoggerManager tạo thư mục/file log.
8. CommandOrchestrator gửi lệnh đọc device info.
9. DeviceCommandParser lấy IMEI/device type.
10. ProfileManager nhận dạng GNSS module.
11. CommandOrchestrator query output config hiện tại nếu hỗ trợ.
12. CommandOrchestrator bật NMEA/proprietary ở chế độ temporary only.
13. Test timer bắt đầu.
14. SerialReaderWorker đọc dữ liệu realtime.
15. ProtocolDispatcher tách message.
16. Parser parse message.
17. RealtimeAnalyzer cập nhật trạng thái.
18. UI cập nhật realtime.
19. WindowAnalyzer tạo summary mỗi 30 giây.
20. Hết thời gian test.
21. TestController dừng test.
22. ScoringEngine tính score.
23. DiagnosisEngine tạo diagnosis.
24. LoggerManager ghi summary/window/event log.
25. CommandOrchestrator restore/disable proprietary message nếu cần.
26. UI hiển thị kết quả cuối.
```

## 5.2. Stop Test Flow

Khi người dùng bấm Stop:

```text
1. TestController chuyển trạng thái Stopping.
2. Dừng nhận dữ liệu phục vụ scoring.
3. Vẫn tiếp tục đọc serial ngắn hạn để nhận ACK/response disable nếu cần.
4. Gửi disable/restore command.
5. Flush log.
6. Tính partial summary.
7. Đánh dấu test_result = stopped_by_user.
8. UI hiển thị kết quả không đầy đủ.
```

## 5.3. Error Flow

Khi lỗi:

```text
Serial disconnected
Command timeout
Parser crash prevention
Log write failed
Profile detection failed
Unsupported module
```

Nguyên tắc:

```text
- Không crash ứng dụng.
- Ghi Event log.
- Hiển thị thông báo rõ.
- Nếu không nhận dạng được profile, fallback NMEA only.
- Nếu log summary không ghi được, vẫn giữ raw log nếu có thể.
```

---

## 6. Threading và xử lý realtime

## 6.1. Nguyên tắc

```text
- UI thread không được đọc serial trực tiếp.
- Parser/analysis không được làm treo UI.
- Raw logging không được làm nghẽn serial RX.
- Các update UI phải đi qua Qt signal/slot.
```

## 6.2. Thread đề xuất

```text
Main/UI Thread:
  - MainWindow
  - UI panels
  - User interaction

Serial Thread:
  - QSerialPort
  - SerialReaderWorker
  - CommandSender

Processing Thread:
  - ProtocolDispatcher
  - Parsers
  - RealtimeAnalyzer
  - WindowAnalyzer

Logging Thread:
  - RawLogger
  - SummaryLogger
  - WindowLogger
  - EventLogger
```

Với phiên bản đầu, có thể gộp Processing Thread và Logging Thread nếu dữ liệu không quá lớn. Tuy nhiên kiến trúc nên cho phép tách sau này.

## 6.3. Cơ chế truyền dữ liệu giữa thread

Sử dụng:

```text
Qt signals/slots với queued connection
Thread-safe queue cho raw data nếu cần
QMutex/QReadWriteLock cho state dùng chung
Immutable snapshot cho UI update
```

Khuyến nghị:

```text
- Analysis Layer phát ra GnssSnapshot định kỳ 1 Hz hoặc nhanh hơn nếu cần.
- UI chỉ đọc snapshot, không đọc trực tiếp state đang được parser cập nhật.
```

---

## 7. Cấu trúc source code đề xuất

```text
gnss-rs232-analyzer/
├── CMakeLists.txt
├── README.md
├── LICENSE
├── config/
│   ├── app_config.json
│   ├── score_config.json
│   ├── thresholds.json
│   └── gnss_profiles.json
├── docs/
│   ├── architecture.md
│   ├── protocol_notes.md
│   ├── build_windows.md
│   └── build_linux.md
├── src/
│   ├── main.cpp
│   ├── app/
│   │   ├── TestController.h
│   │   ├── TestController.cpp
│   │   ├── SessionManager.h
│   │   └── CommandOrchestrator.h
│   ├── ui/
│   │   ├── MainWindow.h
│   │   ├── MainWindow.cpp
│   │   ├── panels/
│   │   └── models/
│   ├── serial/
│   │   ├── SerialPortManager.h
│   │   ├── SerialPortManager.cpp
│   │   ├── SerialReaderWorker.h
│   │   └── CommandSender.h
│   ├── protocol/
│   │   ├── ProtocolDispatcher.h
│   │   ├── ChecksumValidator.h
│   │   ├── nmea/
│   │   ├── ubx/
│   │   └── quectel/
│   ├── gnss/
│   │   ├── GnssDataModel.h
│   │   ├── GnssSnapshot.h
│   │   ├── GnssProfileManager.h
│   │   └── profiles/
│   ├── analysis/
│   │   ├── RealtimeAnalyzer.h
│   │   ├── SignalAnalyzer.h
│   │   ├── AccuracyAnalyzer.h
│   │   ├── FixStabilityAnalyzer.h
│   │   ├── StaticPositionAnalyzer.h
│   │   ├── Rs232QualityAnalyzer.h
│   │   └── WindowAnalyzer.h
│   ├── scoring/
│   │   ├── ScoringEngine.h
│   │   ├── ScoreConfig.h
│   │   └── ScoreResult.h
│   ├── diagnosis/
│   │   ├── DiagnosisEngine.h
│   │   └── DiagnosisResult.h
│   ├── logging/
│   │   ├── LoggerManager.h
│   │   ├── RawLogger.h
│   │   ├── SummaryLogger.h
│   │   ├── WindowLogger.h
│   │   └── EventLogger.h
│   └── config/
│       ├── ConfigManager.h
│       └── JsonConfigLoader.h
├── tests/
│   ├── CMakeLists.txt
│   ├── test_nmea_parser.cpp
│   ├── test_ubx_parser.cpp
│   ├── test_quectel_parser.cpp
│   ├── test_scoring.cpp
│   ├── test_diagnosis.cpp
│   └── sample_logs/
└── packaging/
    ├── windows/
    │   ├── installer.iss
    │   └── deploy_windows.ps1
    └── linux/
        ├── appimage/
        └── debian/
```

---

## 8. CMake design

## 8.1. Module hóa target

Đề xuất chia target:

```text
gnss_core
gnss_protocol
gnss_analysis
gnss_logging
gnss_ui
gnss_app
gnss_tests
```

Hoặc đơn giản hơn cho giai đoạn đầu:

```text
GNSS_RS232_Analyzer
GNSS_RS232_Tests
```

Nhưng code vẫn nên chia thư mục rõ ràng.

## 8.2. CMakeLists mẫu

```cmake
cmake_minimum_required(VERSION 3.24)

project(GNSS_RS232_Analyzer
    VERSION 1.0.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Widgets
    SerialPort
)

qt_standard_project_setup()

qt_add_executable(GNSS_RS232_Analyzer
    src/main.cpp
    src/ui/MainWindow.cpp
    src/app/TestController.cpp
    src/serial/SerialPortManager.cpp
    src/protocol/ProtocolDispatcher.cpp
)

target_link_libraries(GNSS_RS232_Analyzer PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::SerialPort
)

target_include_directories(GNSS_RS232_Analyzer PRIVATE
    src
)
```

---

## 9. Build và đóng gói

## 9.1. Windows

Môi trường:

```text
Windows 10/11
Qt 6.x
CMake
MSVC 2022 hoặc MinGW
```

Build:

```powershell
cmake -S . -B build -G "Ninja" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Deploy:

```text
windeployqt GNSS_RS232_Analyzer.exe
```

Đóng gói:

```text
Inno Setup hoặc NSIS
```

Output:

```text
GNSS_RS232_Analyzer_Setup_v1.0.0.exe
```

## 9.2. Linux

Môi trường:

```text
Ubuntu/Debian/Fedora tương thích Qt 6
GCC hoặc Clang
CMake
```

Build:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Quyền serial:

```bash
sudo usermod -aG dialout $USER
```

Sau đó đăng xuất/đăng nhập lại.

Đóng gói:

```text
AppImage cho bản portable
.deb cho Ubuntu/Debian
.rpm nếu cần cho Fedora/RHEL
```

---

## 10. Thiết kế cấu hình command profile

## 10.1. Nguyên tắc

Command không hard-code toàn bộ trong source code. Các command profile nên nằm trong JSON để dễ cập nhật theo module.

Ví dụ:

```json
{
  "profiles": {
    "quectel_lg29xp_lgx80p": {
      "detect_commands": [
        {
          "name": "PQTMVERNO",
          "protocol": "ascii_nmea_checksum",
          "payload": "PQTMVERNO"
        }
      ],
      "enable_proprietary": [
        {
          "name": "PQTMEPE",
          "protocol": "ascii_nmea_checksum",
          "payload": "PQTMCFGMSGRATE,W,PQTMEPE,1,2",
          "temporary_only": true
        }
      ],
      "blacklist": [
        "PQTMSAVEPAR",
        "PQTMCFGUART"
      ]
    }
  }
}
```

Phần mềm tự tính checksum và tạo command:

```text
$PQTMCFGMSGRATE,W,PQTMEPE,1,2*CS\r\n
```

## 10.2. Temporary-only validation

Trước khi gửi command, CommandOrchestrator kiểm tra:

```text
- Command có nằm trong blacklist không?
- Command có đánh dấu temporary_only không?
- Command có chứa save flag nguy hiểm không?
- Command có đổi baudrate không?
- Command có đổi search mode không?
```

Nếu không an toàn:

```text
- Không gửi.
- Ghi Event log.
- Hiển thị cảnh báo UI.
```

---

## 11. Kiểm thử phần mềm

## 11.1. Unit test parser

Test với sample:

```text
NMEA valid checksum
NMEA invalid checksum
GGA/GSA/GSV/RMC/VTG
UBX NAV-PVT/NAV-SAT/NAV-SIG
PQTMVERNO/PQTMEPE/PQTMPVT/PQTMDOP
PAIRSPF
PMTK705
Broken frames
Partial serial frames
```

## 11.2. Unit test scoring

Test:

```text
Score với dữ liệu tốt
Score với C/N0 thấp
Score với fix loss
Score với serial error cao
Score khi thiếu hAcc/EPE
Normalize weight
```

## 11.3. Integration test serial

Có thể dùng:

```text
Loopback serial
Virtual COM pair trên Windows
socat pseudo terminal trên Linux
Replay raw log
```

Replay raw log là bắt buộc để debug parser/scoring mà không cần thiết bị thật.

## 11.4. Field test

Các kịch bản:

```text
Open sky
Trong xe
Gần kính
Vỏ không chạm chassis
Vỏ chạm chassis
Anten reference
Anten production
RS232 dây ngắn
RS232 dây dài
Baudrate khác nhau
```

---

## 12. Chiến lược phát triển theo giai đoạn

## Giai đoạn 1: Nền tảng ứng dụng

```text
- Tạo project Qt/CMake.
- UI cơ bản.
- Mở/đóng serial.
- Gửi/nhận raw data.
- Ghi raw log.
- Chọn thời gian test 1/2/5 phút.
```

## Giai đoạn 2: NMEA parser và phân tích cơ bản

```text
- Parse GGA/GSA/GSV/RMC/VTG.
- Hiển thị live GNSS.
- Tính C/N0, used/visible satellites, HDOP/PDOP.
- Window 30 giây.
- Summary log.
```

## Giai đoạn 3: Scoring và diagnosis cơ bản

```text
- Signal Score.
- Accuracy Score fallback bằng HDOP.
- Fix Score.
- Serial Quality Score.
- Overall Score với weight config.
- Diagnosis cơ bản.
```

## Giai đoạn 4: u-blox support

```text
- UBX parser.
- UBX-MON-VER.
- UBX-NAV-PVT/SAT/SIG/STATUS.
- UBX-MON-RF/IO.
- Temporary-only UBX config.
```

## Giai đoạn 5: Quectel support

```text
- Quectel profile JSON.
- PQTM/PAIR/PMTK parser.
- Firmware detection.
- EPE/PVT/DOP/Jamming/Antenna status nếu profile hỗ trợ.
- Temporary-only proprietary config.
```

## Giai đoạn 6: Hoàn thiện sản xuất

```text
- Replay raw log.
- Export CSV/JSON.
- Installer Windows.
- AppImage/.deb Linux.
- Tài liệu sử dụng.
- Tài liệu build.
- Bộ sample log kiểm thử.
```

---

## 13. Yêu cầu phi chức năng

## 13.1. Hiệu năng

```text
- Không mất dữ liệu serial ở tốc độ bản tin cao.
- UI không bị treo khi log raw lớn.
- Parser chịu được dữ liệu lỗi, frame vỡ, checksum sai.
- Test 5 phút phải chạy ổn định liên tục.
```

## 13.2. Độ tin cậy

```text
- Không crash khi module trả bản tin lạ.
- Không crash khi rút cổng serial.
- Không ghi cấu hình vĩnh viễn vào GNSS module.
- Luôn giữ raw log để truy vết.
```

## 13.3. Khả năng mở rộng

```text
- Thêm module GNSS mới bằng profile config.
- Thêm parser mới không ảnh hưởng UI.
- Thêm thuật toán score mới không ảnh hưởng serial.
- Thêm export format mới không ảnh hưởng analysis.
```

## 13.4. Khả năng bảo trì

```text
- Code module hóa.
- Parser có unit test.
- Command profile để ngoài file JSON.
- Không hard-code ngưỡng score trong source.
- Có tài liệu build Windows/Linux.
```

---

## 14. Rủi ro kỹ thuật và cách xử lý

| Rủi ro | Ảnh hưởng | Cách xử lý |
|---|---|---|
| Quectel nhiều dòng lệnh khác nhau | Gửi sai lệnh, không nhận dữ liệu | Dùng profile theo family/model, blacklist save command |
| UBX payload khác version | Parser sai | Kiểm tra length/version, tolerant parser |
| Serial lỗi/mất byte | Đánh giá sai GNSS | Hiển thị Serial Quality, giảm confidence |
| UI lag khi data nhiều | Trải nghiệm kém | Tách thread, update UI theo snapshot |
| Log raw quá lớn | Tốn ổ đĩa | Rotate log nếu cần, nhưng không mất dữ liệu test |
| Không có RF/jamming data | Kết luận sai | Đánh dấu unavailable, không kết luận “RF OK” |
| Lệnh proprietary ghi flash | Làm thay đổi thiết bị | Temporary-only validation + blacklist |

---

## 15. Tài liệu tham khảo kỹ thuật

- Qt Serial Port: https://doc.qt.io/qt-6/qtserialport-index.html
- Qt Widgets: https://doc.qt.io/qt-6/qtwidgets-index.html
- Qt CMake manual: https://doc.qt.io/qt-6/cmake-manual.html
- CMake CXX_STANDARD: https://cmake.org/cmake/help/latest/prop_tgt/CXX_STANDARD.html
- CMake compile features: https://cmake.org/cmake/help/latest/manual/cmake-compile-features.7.html

---

## 16. Kết luận thiết kế

Thiết kế tổng thể nên đi theo kiến trúc module hóa, trong đó các phần **Serial Communication**, **Protocol Parser**, **GNSS Profile**, **Realtime Analysis**, **Scoring**, **Diagnosis**, **Logging** và **UI** tách biệt rõ ràng.

Với stack **C++20 + Qt 6 Widgets + Qt SerialPort + CMake**, phần mềm có thể chạy native trên Windows/Linux, dễ đóng gói, phù hợp cho công cụ kiểm thử thiết bị GNSS qua RS232. Kiến trúc này cũng đủ mở rộng để hỗ trợ thêm u-blox, Quectel và các module GNSS khác trong tương lai mà không phải thay đổi lõi phần mềm.
