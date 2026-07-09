# Thiết kế chi tiết (Low-Level Design) phần mềm RS232 GNSS Analyzer

**Công nghệ:** C++20 + Qt 6 Widgets + Qt SerialPort + CMake  
**Nền tảng:** Windows, Linux  
**Loại ứng dụng:** Desktop application phục vụ kiểm thử thiết bị GNSS/GPS qua RS232  
**File liên quan:**

```text
- ke_hoach_phan_mem_rs232_gnss.md
- thiet_ke_tong_the_rs232_gnss_analyzer.md
```

---

## 1. Mục tiêu của Low-Level Design

Tài liệu này mô tả chi tiết cách triển khai phần mềm ở mức lớp, hàm, dữ liệu, signal/slot, luồng xử lý, parser, phân tích, chấm điểm, logging và cấu hình.

Mục tiêu:

```text
- Làm rõ các class chính cần triển khai.
- Làm rõ trách nhiệm của từng module.
- Định nghĩa data model dùng chung giữa parser, analyzer, UI và logger.
- Định nghĩa luồng dữ liệu realtime từ RS232 tới giao diện và log.
- Định nghĩa state machine của kết nối và phiên test.
- Định nghĩa cách bật NMEA/proprietary message ở chế độ temporary only.
- Định nghĩa cách tính score, diagnosis, window summary và static stability.
- Đưa ra cấu trúc source code C++/Qt có thể triển khai trực tiếp.
```

---

## 2. Quy ước thiết kế

## 2.1. Namespace

Toàn bộ mã nguồn lõi đặt trong namespace:

```cpp
namespace GnssAnalyzer {
}
```

Các namespace con:

```cpp
namespace GnssAnalyzer::Serial {}
namespace GnssAnalyzer::Protocol {}
namespace GnssAnalyzer::Protocol::Nmea {}
namespace GnssAnalyzer::Protocol::Ubx {}
namespace GnssAnalyzer::Protocol::Quectel {}
namespace GnssAnalyzer::Model {}
namespace GnssAnalyzer::Analysis {}
namespace GnssAnalyzer::Scoring {}
namespace GnssAnalyzer::Diagnosis {}
namespace GnssAnalyzer::Logging {}
namespace GnssAnalyzer::Config {}
namespace GnssAnalyzer::Ui {}
```

---

## 2.2. Quy ước đặt tên

```text
Class              : PascalCase
Function/method    : camelCase
Member private     : m_camelCase
Signal             : camelCase + Signal nghĩa tự nhiên
Enum               : PascalCase
Enum value         : PascalCase
File C++           : snake_case.cpp / snake_case.h hoặc PascalCase.h tùy thống nhất dự án
Config key         : snake_case
Log field          : snake_case
```

Đề xuất thống nhất dùng file dạng:

```text
serial_port_manager.h
serial_port_manager.cpp
nmea_parser.h
nmea_parser.cpp
test_controller.h
test_controller.cpp
```

---

## 2.3. Nguyên tắc phụ thuộc

Các lớp tầng thấp không được phụ thuộc UI.

```text
UI Layer
  phụ thuộc Application Service + Data Model

Application Service Layer
  phụ thuộc Serial, Protocol, Analysis, Scoring, Logging, Config

Protocol Layer
  phụ thuộc Data Model và utility checksum

Analysis Layer
  phụ thuộc Data Model

Logging Layer
  phụ thuộc Data Model và QtCore file I/O

Serial Layer
  phụ thuộc Qt SerialPort, QtCore
```

Không cho phép:

```text
- Parser gọi trực tiếp QWidget.
- Analyzer ghi file trực tiếp.
- SerialReaderWorker tính score.
- UI tự parse raw data.
```

---

## 3. Cấu trúc thư mục chi tiết

```text
gnss-rs232-analyzer/
├── CMakeLists.txt
├── README.md
├── docs/
│   ├── ke_hoach_phan_mem_rs232_gnss.md
│   ├── thiet_ke_tong_the_rs232_gnss_analyzer.md
│   └── thiet_ke_chi_tiet_low_level_rs232_gnss_analyzer.md
│
├── config/
│   ├── app_config.json
│   ├── score_config.json
│   ├── thresholds.json
│   ├── gnss_profiles.json
│   └── command_profiles/
│       ├── ublox_m8_m9_m10.json
│       ├── quectel_lg29xp_lgx80p.json
│       ├── quectel_lc29h_lc79h.json
│       ├── quectel_lc26g_lc76g_lc86g.json
│       ├── quectel_legacy_pmtk_pq.json
│       └── quectel_l89_r2.json
│
├── src/
│   ├── main.cpp
│   ├── app/
│   │   ├── application_context.h/.cpp
│   │   ├── test_controller.h/.cpp
│   │   ├── session_manager.h/.cpp
│   │   ├── command_orchestrator.h/.cpp
│   │   └── app_state.h
│   │
│   ├── ui/
│   │   ├── main_window.h/.cpp
│   │   ├── panels/
│   │   │   ├── connection_panel.h/.cpp
│   │   │   ├── test_config_panel.h/.cpp
│   │   │   ├── device_info_panel.h/.cpp
│   │   │   ├── live_gnss_panel.h/.cpp
│   │   │   ├── satellite_table_panel.h/.cpp
│   │   │   ├── rf_antenna_panel.h/.cpp
│   │   │   ├── rs232_quality_panel.h/.cpp
│   │   │   ├── window_analysis_panel.h/.cpp
│   │   │   ├── score_diagnosis_panel.h/.cpp
│   │   │   ├── log_panel.h/.cpp
│   │   │   └── raw_monitor_panel.h/.cpp
│   │   ├── models/
│   │   │   ├── satellite_table_model.h/.cpp
│   │   │   ├── signal_table_model.h/.cpp
│   │   │   ├── window_table_model.h/.cpp
│   │   │   ├── event_table_model.h/.cpp
│   │   │   └── score_table_model.h/.cpp
│   │   └── dialogs/
│   │       ├── score_config_dialog.h/.cpp
│   │       ├── profile_config_dialog.h/.cpp
│   │       └── about_dialog.h/.cpp
│   │
│   ├── serial/
│   │   ├── serial_config.h
│   │   ├── serial_port_manager.h/.cpp
│   │   ├── serial_reader_worker.h/.cpp
│   │   ├── command_sender.h/.cpp
│   │   └── serial_statistics.h
│   │
│   ├── protocol/
│   │   ├── protocol_dispatcher.h/.cpp
│   │   ├── parsed_message.h
│   │   ├── checksum_validator.h/.cpp
│   │   ├── frame_extractor.h/.cpp
│   │   ├── nmea/
│   │   │   ├── nmea_parser.h/.cpp
│   │   │   ├── nmea_sentence.h
│   │   │   ├── nmea_types.h
│   │   │   └── nmea_utils.h/.cpp
│   │   ├── ubx/
│   │   │   ├── ubx_parser.h/.cpp
│   │   │   ├── ubx_frame.h
│   │   │   ├── ubx_types.h
│   │   │   ├── ubx_message_factory.h/.cpp
│   │   │   └── ubx_command_builder.h/.cpp
│   │   └── quectel/
│   │       ├── quectel_parser.h/.cpp
│   │       ├── pqtm_parser.h/.cpp
│   │       ├── pair_parser.h/.cpp
│   │       ├── pmtk_parser.h/.cpp
│   │       └── quectel_command_builder.h/.cpp
│   │
│   ├── model/
│   │   ├── common_types.h
│   │   ├── device_info.h
│   │   ├── gnss_module_info.h
│   │   ├── gnss_fix_state.h
│   │   ├── satellite_info.h
│   │   ├── signal_info.h
│   │   ├── accuracy_info.h
│   │   ├── rf_status.h
│   │   ├── serial_status.h
│   │   ├── gnss_snapshot.h
│   │   ├── test_session.h
│   │   ├── window_summary.h
│   │   ├── test_summary.h
│   │   ├── score_result.h
│   │   └── diagnosis_result.h
│   │
│   ├── profile/
│   │   ├── gnss_profile_manager.h/.cpp
│   │   ├── gnss_profile.h
│   │   ├── command_profile.h
│   │   ├── command_template.h
│   │   ├── ublox_profile.h/.cpp
│   │   ├── quectel_profile.h/.cpp
│   │   └── nmea_only_profile.h/.cpp
│   │
│   ├── analysis/
│   │   ├── realtime_analyzer.h/.cpp
│   │   ├── signal_analyzer.h/.cpp
│   │   ├── accuracy_analyzer.h/.cpp
│   │   ├── fix_stability_analyzer.h/.cpp
│   │   ├── static_position_analyzer.h/.cpp
│   │   ├── rs232_quality_analyzer.h/.cpp
│   │   ├── rf_health_analyzer.h/.cpp
│   │   ├── window_analyzer.h/.cpp
│   │   └── event_detector.h/.cpp
│   │
│   ├── scoring/
│   │   ├── score_config.h
│   │   ├── scoring_engine.h/.cpp
│   │   ├── score_normalizer.h/.cpp
│   │   ├── signal_score_calculator.h/.cpp
│   │   ├── accuracy_score_calculator.h/.cpp
│   │   ├── fix_score_calculator.h/.cpp
│   │   ├── stability_score_calculator.h/.cpp
│   │   ├── rf_health_score_calculator.h/.cpp
│   │   └── serial_quality_score_calculator.h/.cpp
│   │
│   ├── diagnosis/
│   │   ├── diagnosis_engine.h/.cpp
│   │   ├── diagnosis_rule.h
│   │   ├── diagnosis_evidence.h
│   │   └── diagnosis_rules_default.h/.cpp
│   │
│   ├── logging/
│   │   ├── logger_manager.h/.cpp
│   │   ├── raw_logger.h/.cpp
│   │   ├── summary_logger.h/.cpp
│   │   ├── window_logger.h/.cpp
│   │   ├── event_logger.h/.cpp
│   │   └── log_path_builder.h/.cpp
│   │
│   ├── config/
│   │   ├── config_manager.h/.cpp
│   │   ├── app_config.h
│   │   ├── threshold_config.h
│   │   ├── json_config_loader.h/.cpp
│   │   └── config_validator.h/.cpp
│   │
│   └── util/
│       ├── time_utils.h/.cpp
│       ├── math_utils.h/.cpp
│       ├── geo_utils.h/.cpp
│       ├── rolling_statistics.h
│       ├── percentile.h
│       └── safe_queue.h
│
├── tests/
│   ├── CMakeLists.txt
│   ├── protocol/
│   │   ├── test_nmea_parser.cpp
│   │   ├── test_ubx_parser.cpp
│   │   └── test_quectel_parser.cpp
│   ├── analysis/
│   │   ├── test_signal_analyzer.cpp
│   │   ├── test_static_position_analyzer.cpp
│   │   └── test_window_analyzer.cpp
│   ├── scoring/
│   │   └── test_scoring_engine.cpp
│   └── sample_data/
│       ├── nmea_good.log
│       ├── nmea_bad_checksum.log
│       ├── ubx_nav_pvt.bin
│       └── quectel_pqtm.log
│
└── packaging/
    ├── windows/
    └── linux/
```

---

## 4. Application State Machine

## 4.1. Trạng thái ứng dụng

```cpp
enum class AppState {
    Idle,
    Connecting,
    Connected,
    IdentifyingDevice,
    ConfiguringGnss,
    ReadyToTest,
    Testing,
    Stopping,
    SavingLogs,
    Completed,
    Error
};
```

---

## 4.2. Bảng chuyển trạng thái

| From | Event | To | Hành động |
|---|---|---|---|
| Idle | UserConnect | Connecting | Open serial port |
| Connecting | SerialOpened | Connected | Start reader worker |
| Connecting | SerialOpenFailed | Error | Hiển thị lỗi |
| Connected | StartIdentify | IdentifyingDevice | Gửi lệnh đọc IMEI/device type |
| IdentifyingDevice | DeviceInfoReceived | ConfiguringGnss | Detect GNSS profile |
| IdentifyingDevice | Timeout | ReadyToTest | Cho phép test với thông tin thiếu |
| ConfiguringGnss | ProfileConfigured | ReadyToTest | Bật NMEA/proprietary temporary |
| ReadyToTest | UserStartTest | Testing | Start timers, loggers, analyzers |
| Testing | DurationReached | Stopping | Stop test acquisition |
| Testing | UserStopTest | Stopping | Stop by user |
| Stopping | StopCompleted | SavingLogs | Flush log, generate summary |
| SavingLogs | SaveCompleted | Completed | Show final result |
| Any | FatalError | Error | Stop safely |
| Error | UserReset | Idle | Clear state |

---

## 4.3. Test session state

```cpp
enum class TestState {
    NotStarted,
    Preparing,
    Running,
    Stopping,
    Finished,
    Aborted
};
```

---

## 5. Data Model chi tiết

## 5.1. Common types

```cpp
namespace GnssAnalyzer::Model {

using TimestampMs = qint64;
using DurationMs = qint64;

struct OptionalDouble {
    bool valid = false;
    double value = 0.0;
};

struct OptionalInt {
    bool valid = false;
    int value = 0;
};

}
```

Dùng `std::optional<T>` cũng được. Tuy nhiên với Qt signal/slot và serialization JSON, struct explicit `valid + value` dễ debug hơn. Nếu dùng `std::optional`, cần đăng ký metatype khi truyền qua signal.

---

## 5.2. DeviceInfo

```cpp
struct DeviceInfo {
    QString imei;
    QString deviceType;
    QString deviceFirmware;
    QString hardwareVersion;
    QString rawResponse;
    bool valid = false;
};
```

Nguồn dữ liệu:

```text
- Phản hồi từ lệnh đọc thông tin thiết bị qua RS232.
- Không lấy từ NMEA.
```

---

## 5.3. GnssModuleInfo

```cpp
enum class GnssVendor {
    Unknown,
    NmeaOnly,
    Ublox,
    Quectel
};

enum class GnssProfileType {
    Auto,
    NmeaOnly,
    Ublox,
    QuectelLg29xPLgx80P,
    QuectelLc29HLc79H,
    QuectelLc26GLc76GLc86G,
    QuectelLegacyPmtkPq,
    QuectelL89R2,
    QuectelUnknown
};

struct GnssModuleInfo {
    GnssVendor vendor = GnssVendor::Unknown;
    GnssProfileType profileType = GnssProfileType::Auto;
    QString moduleName;
    QString firmwareVersion;
    QString protocolVersion;
    QString buildDate;
    QString buildTime;
    QStringList supportedConstellations;
    QStringList supportedSignals;
    bool proprietarySupported = false;
    bool rfStatusSupported = false;
    bool antennaStatusSupported = false;
    bool accuracyEstimateSupported = false;
    QString rawVersionResponse;
};
```

---

## 5.4. GNSS enums

```cpp
enum class FixType {
    Unknown,
    NoFix,
    DeadReckoningOnly,
    Fix2D,
    Fix3D,
    GnssDeadReckoningCombined,
    TimeOnly
};

enum class FixQualityNmea {
    Invalid = 0,
    GpsFix = 1,
    DgpsFix = 2,
    PpsFix = 3,
    RtkFixed = 4,
    RtkFloat = 5,
    Estimated = 6,
    ManualInput = 7,
    Simulation = 8,
    Unknown = 99
};

enum class GnssSystem {
    Unknown,
    GPS,
    GLONASS,
    Galileo,
    BeiDou,
    QZSS,
    NavIC,
    SBAS
};

enum class SignalBand {
    Unknown,
    L1_E1_B1,
    L2,
    L5_E5_B2,
    G1,
    G2
};
```

---

## 5.5. GnssFixState

```cpp
struct GnssFixState {
    TimestampMs pcTimestampMs = 0;
    QString gnssUtcTime;
    QString gnssDate;

    FixType fixType = FixType::Unknown;
    FixQualityNmea nmeaFixQuality = FixQualityNmea::Unknown;
    bool fixValid = false;

    OptionalDouble latitudeDeg;
    OptionalDouble longitudeDeg;
    OptionalDouble altitudeM;
    OptionalDouble speedKmh;
    OptionalDouble headingDeg;

    OptionalInt usedSatellites;
    OptionalInt visibleSatellites;

    OptionalDouble hdop;
    OptionalDouble vdop;
    OptionalDouble pdop;

    OptionalDouble hAccM;
    OptionalDouble vAccM;
    OptionalDouble epe2dM;
    OptionalDouble epe3dM;
    OptionalDouble speedAccMps;
    OptionalDouble headingAccDeg;

    bool sourceNmea = false;
    bool sourceProprietary = false;
};
```

Quy tắc merge dữ liệu:

```text
- NMEA GGA/GSA/RMC cập nhật trạng thái cơ bản.
- UBX-NAV-PVT hoặc PQTMPVT/PQTMEPE cập nhật accuracy estimate tốt hơn.
- Nếu cùng một field có cả NMEA và proprietary, ưu tiên proprietary nếu timestamp gần nhất hợp lệ.
```

---

## 5.6. SatelliteInfo

```cpp
struct SatelliteInfo {
    TimestampMs pcTimestampMs = 0;
    GnssSystem system = GnssSystem::Unknown;
    int svId = -1;
    QString prnText;

    OptionalDouble elevationDeg;
    OptionalDouble azimuthDeg;
    OptionalDouble cnoDbHz;
    OptionalDouble pseudorangeResidualM;

    bool usedInFix = false;
    int qualityIndicator = -1;
    bool healthy = true;

    QString sourceMessage;   // GSV, UBX-NAV-SAT, PQTM...
};
```

Key duy nhất:

```text
SatelliteKey = system + svId
```

---

## 5.7. SignalInfo

```cpp
struct SignalInfo {
    TimestampMs pcTimestampMs = 0;
    GnssSystem system = GnssSystem::Unknown;
    int svId = -1;
    int signalId = -1;
    SignalBand band = SignalBand::Unknown;

    OptionalDouble cnoDbHz;
    OptionalDouble pseudorangeResidualM;

    bool pseudorangeUsed = false;
    bool carrierRangeUsed = false;
    bool dopplerUsed = false;
    int qualityIndicator = -1;

    QString correctionSource;
    QString ionosphericModel;
    QString sourceMessage;
};
```

Key duy nhất:

```text
SignalKey = system + svId + signalId
```

---

## 5.8. RfStatus

```cpp
enum class JammingState {
    Unknown,
    Healthy,
    Warning,
    Critical
};

enum class AntennaStatus {
    Unknown,
    Normal,
    Open,
    Short
};

enum class AntennaPowerStatus {
    Unknown,
    Off,
    On
};

struct RfBlockStatus {
    int blockId = 0;
    JammingState jammingState = JammingState::Unknown;
    AntennaStatus antennaStatus = AntennaStatus::Unknown;
    AntennaPowerStatus antennaPower = AntennaPowerStatus::Unknown;
    OptionalDouble noisePerMs;
    QString sourceMessage;
};

struct RfStatus {
    TimestampMs pcTimestampMs = 0;
    QVector<RfBlockStatus> blocks;
    int warningCount = 0;
    int criticalCount = 0;
    int antennaOpenCount = 0;
    int antennaShortCount = 0;
};
```

---

## 5.9. SerialStatus

```cpp
struct SerialStatus {
    QString portName;
    qint32 baudRate = 115200;
    int dataBits = 8;
    QString parity = "None";
    int stopBits = 1;
    QString flowControl = "None";

    quint64 rxBytes = 0;
    quint64 txBytes = 0;

    quint64 validNmeaCount = 0;
    quint64 invalidNmeaChecksumCount = 0;
    quint64 validProprietaryCount = 0;
    quint64 invalidProprietaryChecksumCount = 0;
    quint64 unknownMessageCount = 0;
    quint64 parserErrorCount = 0;
    quint64 messageGapCount = 0;
    quint64 timeoutCount = 0;

    quint64 framingErrorCount = 0;
    quint64 parityErrorCount = 0;
    quint64 overrunErrorCount = 0;
    quint64 breakConditionCount = 0;

    double serialQualityScore = 100.0;
    TimestampMs lastRxTimestampMs = 0;
};
```

---

## 5.10. GnssSnapshot

`GnssSnapshot` là object tổng hợp mới nhất để UI hiển thị realtime.

```cpp
struct GnssSnapshot {
    TimestampMs pcTimestampMs = 0;

    DeviceInfo deviceInfo;
    GnssModuleInfo moduleInfo;
    GnssFixState fixState;

    QMap<QString, SatelliteInfo> satellites;
    QMap<QString, SignalInfo> signals;
    RfStatus rfStatus;
    SerialStatus serialStatus;

    bool hasValidPosition() const;
    bool hasFix() const;
};
```

---

## 5.11. WindowSummary

```cpp
struct WindowSummary {
    int windowIndex = 0;
    int startSecond = 0;
    int endSecond = 0;

    double avgCnoUsed = 0.0;
    double medianCnoUsed = 0.0;
    double avgUsedSatellites = 0.0;
    double avgVisibleSatellites = 0.0;

    double avgHdop = 0.0;
    double avgPdop = 0.0;
    double avgHaccM = 0.0;
    double avgEpe2dM = 0.0;
    double avgAbsPrResM = 0.0;

    double fix3dRatio = 0.0;
    double noFixDurationS = 0.0;

    int rfWarningCount = 0;
    int rfCriticalCount = 0;
    int serialChecksumErrorCount = 0;
    int messageGapCount = 0;

    double positionDriftM = 0.0;
    double windowScore = 0.0;
};
```

---

## 5.12. ScoreResult

```cpp
struct ScoreResult {
    double signalScore = 0.0;
    double accuracyScore = 0.0;
    double fixScore = 0.0;
    double stabilityScore = 0.0;
    double rfHealthScore = 0.0;
    double serialQualityScore = 0.0;
    double overallScore = 0.0;
    QString resultLabel;   // Excellent, Good, Fair, Poor, Fail
};
```

---

## 5.13. DiagnosisResult

```cpp
struct DiagnosisEvidence {
    QString metric;
    QString observedValue;
    QString threshold;
    QString explanation;
};

struct DiagnosisResult {
    QString suspectedCause;
    double confidence = 0.0;
    QVector<DiagnosisEvidence> evidence;
    QString recommendedAction;
    QString severity; // Info, Warning, Critical
};
```

---

## 5.14. TestSummary

```cpp
struct TestSummary {
    DeviceInfo deviceInfo;
    GnssModuleInfo moduleInfo;
    QString testStartIso;
    QString testEndIso;
    int durationSeconds = 120;
    int windowSeconds = 30;
    bool staticPositionTest = true;
    QString proprietaryApplyMode = "temporary_only";

    GnssSnapshot finalSnapshot;
    QVector<WindowSummary> windows;
    ScoreResult score;
    DiagnosisResult diagnosis;
};
```

---

## 6. Serial Communication Layer

## 6.1. SerialConfig

```cpp
struct SerialConfig {
    QString portName;
    qint32 baudRate = 115200;
    QSerialPort::DataBits dataBits = QSerialPort::Data8;
    QSerialPort::Parity parity = QSerialPort::NoParity;
    QSerialPort::StopBits stopBits = QSerialPort::OneStop;
    QSerialPort::FlowControl flowControl = QSerialPort::NoFlowControl;
    int readBufferSize = 1024 * 1024;
};
```

---

## 6.2. SerialPortManager

### Trách nhiệm

```text
- Liệt kê cổng serial.
- Mở/đóng cổng serial.
- Sở hữu QSerialPort.
- Chạy trong serial thread hoặc main thread tùy thiết kế.
- Phát signal khi có dữ liệu raw.
- Gửi dữ liệu TX từ CommandSender.
```

### Header đề xuất

```cpp
class SerialPortManager : public QObject {
    Q_OBJECT

public:
    explicit SerialPortManager(QObject* parent = nullptr);
    ~SerialPortManager() override;

    static QList<QSerialPortInfo> availablePorts();

    bool open(const SerialConfig& config, QString* errorMessage = nullptr);
    void close();
    bool isOpen() const;
    SerialConfig currentConfig() const;

public slots:
    void writeBytes(const QByteArray& data);

signals:
    void opened();
    void closed();
    void bytesReceived(QByteArray data, qint64 pcTimestampMs);
    void bytesWritten(qint64 count);
    void serialError(QString errorText);
    void serialStatsUpdated(Model::SerialStatus status);

private slots:
    void onReadyRead();
    void onErrorOccurred(QSerialPort::SerialPortError error);

private:
    QSerialPort* m_serial = nullptr;
    SerialConfig m_config;
    Model::SerialStatus m_status;
};
```

### Ghi chú triển khai

```text
- onReadyRead() chỉ đọc raw bytes, không parse sâu.
- Dữ liệu đọc được emit sang ProtocolDispatcher.
- Không update UI trực tiếp trong class này.
- Ghi nhận rxBytes, txBytes, timestamp.
```

---

## 6.3. CommandSender

### Trách nhiệm

```text
- Nhận command object từ CommandOrchestrator.
- Convert sang QByteArray.
- Emit requestWriteBytes.
- Log TX raw command.
- Quản lý timeout/ACK nếu command yêu cầu phản hồi.
```

### Header đề xuất

```cpp
enum class CommandProtocol {
    PlainAscii,
    NmeaAscii,
    UbxBinary,
    QuectelPqtm,
    QuectelPair,
    QuectelPmtk
};

struct CommandPacket {
    QString name;
    CommandProtocol protocol = CommandProtocol::PlainAscii;
    QByteArray payload;
    bool requireAck = false;
    int timeoutMs = 1000;
    bool temporaryOnly = true;
    bool safeToSend = true;
};

class CommandSender : public QObject {
    Q_OBJECT

public:
    explicit CommandSender(QObject* parent = nullptr);

public slots:
    void sendCommand(const CommandPacket& command);

signals:
    void requestWriteBytes(QByteArray data);
    void commandSent(CommandPacket command, qint64 timestampMs);
    void commandRejected(CommandPacket command, QString reason);
};
```

### Quy tắc an toàn

```text
Nếu command.safeToSend == false:
  - Không gửi.
  - Emit commandRejected.
  - Ghi Event log.

Nếu command.temporaryOnly == false trong chế độ mặc định:
  - Không gửi.
  - Hiển thị cảnh báo.
```

---

## 7. Frame Extractor và Protocol Dispatcher

## 7.1. Vấn đề cần xử lý

Dữ liệu RS232 có thể đến dạng stream liên tục:

```text
$GNGGA,...*hh\r\n$GNRMC,...*hh\r\nB5 62 ... UBX binary ... $GPGSV,...
```

Parser không nên giả định mỗi lần `readyRead()` là một bản tin hoàn chỉnh.

Cần `FrameExtractor` để tách stream thành frame:

```text
- NMEA/PQTM/PAIR/PMTK ASCII frame: bắt đầu bằng '$', kết thúc bằng \r\n hoặc \n.
- UBX binary frame: bắt đầu bằng 0xB5 0x62, có length ở header, checksum CK_A/CK_B.
- Unknown raw bytes: lưu raw, tăng skipped/unknown count.
```

---

## 7.2. FrameType

```cpp
enum class FrameType {
    Unknown,
    NmeaAscii,
    QuectelPqtm,
    QuectelPair,
    QuectelPmtk,
    UbxBinary,
    DeviceInfoAscii
};

struct RawFrame {
    FrameType type = FrameType::Unknown;
    QByteArray raw;
    qint64 pcTimestampMs = 0;
    bool complete = false;
};
```

---

## 7.3. FrameExtractor

```cpp
class FrameExtractor {
public:
    QVector<RawFrame> appendBytes(const QByteArray& data, qint64 timestampMs);
    void reset();

private:
    QByteArray m_buffer;

    bool tryExtractAsciiFrame(QVector<RawFrame>& out, qint64 timestampMs);
    bool tryExtractUbxFrame(QVector<RawFrame>& out, qint64 timestampMs);
    void discardGarbagePrefix();
};
```

### Quy tắc giới hạn buffer

```text
Max buffer size mặc định: 1 MB.
Nếu vượt quá:
  - Ghi parser error.
  - Flush phần rác.
  - Ghi raw log phần bị bỏ.
```

---

## 7.4. ProtocolDispatcher

```cpp
class ProtocolDispatcher : public QObject {
    Q_OBJECT

public:
    explicit ProtocolDispatcher(QObject* parent = nullptr);

public slots:
    void onBytesReceived(QByteArray data, qint64 timestampMs);

signals:
    void parsedMessage(Protocol::ParsedMessage message);
    void rawFrameReceived(Protocol::RawFrame frame);
    void parserError(QString errorText, QByteArray rawData);
    void protocolStatsUpdated(Model::SerialStatus statusDelta);

private:
    FrameExtractor m_extractor;
    Nmea::NmeaParser m_nmeaParser;
    Ubx::UbxParser m_ubxParser;
    Quectel::QuectelParser m_quectelParser;
};
```

---

## 8. ParsedMessage chuẩn hóa

Parser con trả về `ParsedMessage`, sau đó RealtimeAnalyzer merge vào `GnssSnapshot`.

```cpp
enum class ParsedMessageType {
    Unknown,
    DeviceInfo,
    NmeaGga,
    NmeaGsa,
    NmeaGsv,
    NmeaRmc,
    NmeaVtg,
    NmeaGst,
    UbxMonVer,
    UbxNavPvt,
    UbxNavSat,
    UbxNavSig,
    UbxNavStatus,
    UbxMonRf,
    UbxMonIo,
    QuectelVersion,
    QuectelEpe,
    QuectelPvt,
    QuectelDop,
    QuectelNav,
    QuectelJammingStatus,
    QuectelAntennaStatus,
    QuectelAck,
    PmtkAck,
    PairAck
};

struct ParsedMessage {
    ParsedMessageType type = ParsedMessageType::Unknown;
    FrameType frameType = FrameType::Unknown;
    qint64 pcTimestampMs = 0;
    QByteArray raw;
    bool checksumOk = false;
    bool parseOk = false;
    QString errorText;

    std::variant<
        std::monostate,
        Model::DeviceInfo,
        Model::GnssModuleInfo,
        Model::GnssFixState,
        Model::SatelliteInfo,
        QVector<Model::SatelliteInfo>,
        Model::SignalInfo,
        QVector<Model::SignalInfo>,
        Model::RfStatus,
        Model::SerialStatus
    > payload;
};
```

Nếu muốn tránh `std::variant` trong signal/slot, có thể dùng các signal riêng:

```cpp
void nmeaGgaParsed(GnssFixState state);
void satellitesParsed(QVector<SatelliteInfo> satellites);
void rfStatusParsed(RfStatus status);
```

Khuyến nghị ban đầu: dùng `ParsedMessage` ở lõi, sau đó convert sang signal riêng khi cập nhật UI nếu cần.

---

## 9. NMEA Parser chi tiết

## 9.1. NmeaSentence

```cpp
struct NmeaSentence {
    QString talkerId;       // GP, GN, GL, GA, GB, BD...
    QString sentenceType;   // GGA, GSA, GSV, RMC, VTG, GST...
    QStringList fields;
    QString checksumText;
    bool checksumOk = false;
    QByteArray raw;
};
```

---

## 9.2. NmeaParser

```cpp
class NmeaParser {
public:
    ParsedMessage parse(const RawFrame& frame);

private:
    std::optional<NmeaSentence> parseSentence(const QByteArray& raw, QString* error);

    ParsedMessage parseGga(const NmeaSentence& sentence);
    ParsedMessage parseGsa(const NmeaSentence& sentence);
    ParsedMessage parseGsv(const NmeaSentence& sentence);
    ParsedMessage parseRmc(const NmeaSentence& sentence);
    ParsedMessage parseVtg(const NmeaSentence& sentence);
    ParsedMessage parseGst(const NmeaSentence& sentence);

    GnssSystem systemFromTalker(const QString& talkerId) const;
    OptionalDouble parseLatLon(const QString& value, const QString& hemi) const;
    OptionalDouble parseDouble(const QString& s) const;
    OptionalInt parseInt(const QString& s) const;
};
```

---

## 9.3. Parse GGA

Input:

```text
$GNGGA,hhmmss.sss,lat,N,lon,E,quality,numSV,HDOP,alt,M,geoid,M,...*CS
```

Output cập nhật:

```text
GnssFixState:
- gnssUtcTime
- latitudeDeg
- longitudeDeg
- nmeaFixQuality
- fixValid
- usedSatellites
- hdop
- altitudeM
```

Pseudo-code:

```cpp
ParsedMessage NmeaParser::parseGga(const NmeaSentence& s) {
    GnssFixState state;
    state.pcTimestampMs = nowMs();
    state.sourceNmea = true;

    state.gnssUtcTime = s.fields.value(0);
    state.latitudeDeg = parseLatLon(s.fields.value(1), s.fields.value(2));
    state.longitudeDeg = parseLatLon(s.fields.value(3), s.fields.value(4));

    int quality = parseInt(s.fields.value(5)).value;
    state.nmeaFixQuality = mapNmeaFixQuality(quality);
    state.fixValid = quality > 0;

    state.usedSatellites = parseInt(s.fields.value(6));
    state.hdop = parseDouble(s.fields.value(7));
    state.altitudeM = parseDouble(s.fields.value(8));

    return message(NmeaGga, state);
}
```

---

## 9.4. Parse GSA

Input:

```text
$GNGSA,A,3,04,05,09,...,PDOP,HDOP,VDOP*CS
```

Output:

```text
GnssFixState:
- fixType: NoFix/Fix2D/Fix3D
- pdop
- hdop
- vdop

Satellite used list:
- Đánh dấu usedInFix=true theo PRN/SV nếu map được.
```

Lưu ý:

```text
GSA có thể xuất nhiều dòng cho nhiều constellation.
Cần gom used SV theo talker/system.
```

---

## 9.5. Parse GSV

Input:

```text
$GPGSV,totalMsg,msgNum,totalSV,sv,elev,az,cno,...*CS
```

Output:

```text
QVector<SatelliteInfo>
```

Quy tắc:

```text
- Mỗi bản tin GSV chứa tối đa 4 vệ tinh.
- C/N0 rỗng nghĩa là vệ tinh không tracking hoặc không có số liệu.
- Cần gán system theo talker ID.
- Nếu talker GN, có thể cần dùng PRN range để suy luận system; nếu không chắc thì để Unknown/GN.
```

---

## 9.6. Parse RMC

Input:

```text
$GNRMC,hhmmss.sss,A,lat,N,lon,E,speed_knots,course,date,...*CS
```

Output:

```text
GnssFixState:
- gnssUtcTime
- gnssDate
- fixValid theo status A/V
- latitudeDeg
- longitudeDeg
- speedKmh
- headingDeg
```

Tốc độ:

```cpp
speedKmh = speedKnots * 1.852;
```

---

## 9.7. Parse VTG

Input:

```text
$GNVTG,course,T,,M,speed_knots,N,speed_kmh,K*CS
```

Output:

```text
GnssFixState:
- headingDeg
- speedKmh
```

---

## 9.8. Parse GST

Nếu module xuất GST:

```text
$GNGST,time,rms,semi_major,semi_minor,orientation,lat_sigma,lon_sigma,alt_sigma*CS
```

Dùng để bổ sung accuracy nếu không có proprietary hAcc/EPE:

```text
- rms residual
- lat_sigma
- lon_sigma
- alt_sigma
```

Có thể ước lượng:

```cpp
horizontalSigma = sqrt(lat_sigma^2 + lon_sigma^2);
```

Không thay thế hoàn toàn `hAcc/EPE`, chỉ dùng làm fallback.

---

## 10. UBX Parser chi tiết

## 10.1. UBX frame format

```text
Sync char 1   : 0xB5
Sync char 2   : 0x62
Class         : 1 byte
ID            : 1 byte
Length        : 2 bytes little-endian
Payload       : length bytes
Checksum A/B  : 2 bytes
```

---

## 10.2. UbxFrame

```cpp
struct UbxFrame {
    quint8 msgClass = 0;
    quint8 msgId = 0;
    quint16 length = 0;
    QByteArray payload;
    quint8 ckA = 0;
    quint8 ckB = 0;
    QByteArray raw;
    bool checksumOk = false;
};
```

---

## 10.3. UbxParser

```cpp
class UbxParser {
public:
    ParsedMessage parse(const RawFrame& frame);

private:
    std::optional<UbxFrame> decodeFrame(const QByteArray& raw, QString* error);

    ParsedMessage parseMonVer(const UbxFrame& frame);
    ParsedMessage parseNavPvt(const UbxFrame& frame);
    ParsedMessage parseNavSat(const UbxFrame& frame);
    ParsedMessage parseNavSig(const UbxFrame& frame);
    ParsedMessage parseNavStatus(const UbxFrame& frame);
    ParsedMessage parseMonRf(const UbxFrame& frame);
    ParsedMessage parseMonIo(const UbxFrame& frame);

    quint8 u1(const QByteArray& p, int offset) const;
    qint8 i1(const QByteArray& p, int offset) const;
    quint16 u2(const QByteArray& p, int offset) const;
    qint16 i2(const QByteArray& p, int offset) const;
    quint32 u4(const QByteArray& p, int offset) const;
    qint32 i4(const QByteArray& p, int offset) const;
};
```

---

## 10.4. UBX checksum

```cpp
std::pair<quint8, quint8> ubxChecksum(const QByteArray& classIdLenPayload) {
    quint8 ckA = 0;
    quint8 ckB = 0;
    for (quint8 b : classIdLenPayload) {
        ckA = ckA + b;
        ckB = ckB + ckA;
    }
    return {ckA, ckB};
}
```

Checksum tính từ:

```text
Class + ID + Length + Payload
```

không bao gồm `0xB5 0x62` và không bao gồm checksum bytes.

---

## 10.5. Parse UBX-NAV-PVT

Output:

```text
GnssFixState:
- fixType
- fixValid
- numSV
- latitudeDeg
- longitudeDeg
- altitudeM
- hAccM
- vAccM
- speedKmh
- speedAccMps
- headingDeg
- headingAccDeg
- pDOP
```

Quy đổi đơn vị thông dụng:

```text
lat/lon      : 1e-7 deg
height/hMSL  : mm -> m
hAcc/vAcc    : mm -> m
gSpeed       : mm/s -> km/h
sAcc         : mm/s -> m/s
headMot      : 1e-5 deg
headAcc      : 1e-5 deg
pDOP         : 0.01
```

Pseudo-code:

```cpp
ParsedMessage UbxParser::parseNavPvt(const UbxFrame& f) {
    const auto& p = f.payload;
    GnssFixState state;
    state.sourceProprietary = true;
    state.pcTimestampMs = nowMs();

    quint8 fixTypeRaw = u1(p, 20);
    quint8 flags = u1(p, 21);

    state.fixType = mapUbxFixType(fixTypeRaw);
    state.fixValid = (flags & 0x01) != 0;
    state.usedSatellites = OptionalInt{true, static_cast<int>(u1(p, 23))};

    state.longitudeDeg = OptionalDouble{true, i4(p, 24) * 1e-7};
    state.latitudeDeg  = OptionalDouble{true, i4(p, 28) * 1e-7};
    state.altitudeM    = OptionalDouble{true, i4(p, 36) / 1000.0};
    state.hAccM        = OptionalDouble{true, u4(p, 40) / 1000.0};
    state.vAccM        = OptionalDouble{true, u4(p, 44) / 1000.0};
    state.speedKmh     = OptionalDouble{true, i4(p, 60) * 0.0036};
    state.speedAccMps  = OptionalDouble{true, u4(p, 68) / 1000.0};
    state.headingDeg   = OptionalDouble{true, i4(p, 64) * 1e-5};
    state.headingAccDeg= OptionalDouble{true, u4(p, 72) * 1e-5};
    state.pdop         = OptionalDouble{true, u2(p, 76) * 0.01};

    return message(UbxNavPvt, state);
}
```

Cần kiểm tra length theo từng protocol version. Nếu length không đủ, parse fail nhưng vẫn ghi raw log.

---

## 10.6. Parse UBX-NAV-SAT

Output:

```text
QVector<SatelliteInfo>
```

Thông tin:

```text
gnssId
svId
cno
elev
azim
prRes
flags: svUsed, health, qualityInd
```

Quy đổi:

```text
prRes scale thường là 0.1 m.
```

Pseudo-code:

```cpp
for each satellite block:
    SatelliteInfo sat;
    sat.system = mapUbxGnssId(gnssId);
    sat.svId = svId;
    sat.cnoDbHz = {true, cno};
    sat.elevationDeg = {true, elev};
    sat.azimuthDeg = {true, azim};
    sat.pseudorangeResidualM = {true, prRes * 0.1};
    sat.usedInFix = flags & usedMask;
    sat.qualityIndicator = extractQuality(flags);
```

---

## 10.7. Parse UBX-NAV-SIG

Output:

```text
QVector<SignalInfo>
```

Thông tin:

```text
gnssId
svId
sigId
freqId
cno
prRes
qualityInd
corrSource
ionoModel
prUsed
crUsed
doUsed
```

Dùng để phân tích C/N0 theo từng tín hiệu, từng hệ GNSS.

---

## 10.8. Parse UBX-MON-RF

Output:

```text
RfStatus
```

Map:

```text
jammingState:
0 unknown/no data
1 healthy/no significant jamming
2 warning
3 critical

antStatus:
0 init/unknown
1 dontknow/unknown
2 OK/normal
3 short
4 open
```

Cần giữ mapping trong config hoặc enum utility vì các thế hệ u-blox có thể khác nhau. Nếu không chắc, hiển thị raw value kèm trạng thái Unknown.

---

## 10.9. UBX Command Builder

```cpp
class UbxCommandBuilder {
public:
    CommandPacket buildMonVerPoll() const;
    CommandPacket buildNavPvtEnableRamOnly(int rate = 1) const;
    CommandPacket buildNavSatEnableRamOnly(int rate = 1) const;
    CommandPacket buildNavSigEnableRamOnly(int rate = 1) const;
    CommandPacket buildNavStatusEnableRamOnly(int rate = 1) const;
    CommandPacket buildMonRfEnableRamOnly(int rate = 1) const;

private:
    QByteArray buildUbxFrame(quint8 cls, quint8 id, const QByteArray& payload) const;
};
```

Nguyên tắc:

```text
- Chỉ set RAM layer.
- Không set BBR.
- Không set Flash.
- Không gửi save config.
```

---

## 11. Quectel Parser chi tiết

## 11.1. Phân loại Quectel ASCII command

Các nhóm cần nhận diện:

```text
PQTM   : $PQTM...
PAIR   : $PAIR...
PMTK   : $PMTK...
PQ     : $PQEPE, $PQJAM, $PQBAUD...
```

---

## 11.2. QuectelParser facade

```cpp
class QuectelParser {
public:
    ParsedMessage parse(const RawFrame& frame);

private:
    PqtmParser m_pqtmParser;
    PairParser m_pairParser;
    PmtkParser m_pmtkParser;
};
```

---

## 11.3. PqtmParser

```cpp
class PqtmParser {
public:
    ParsedMessage parse(const NmeaSentence& sentence);

private:
    ParsedMessage parseVersion(const NmeaSentence& s);          // PQTMVERNO
    ParsedMessage parseEpe(const NmeaSentence& s);              // PQTMEPE
    ParsedMessage parsePvt(const NmeaSentence& s);              // PQTMPVT
    ParsedMessage parseDop(const NmeaSentence& s);              // PQTMDOP
    ParsedMessage parseNav(const NmeaSentence& s);              // PQTMNAV
    ParsedMessage parseJammingStatus(const NmeaSentence& s);    // PQTMJAMMINGSTATUS
    ParsedMessage parseAntennaStatus(const NmeaSentence& s);    // PQTMANTENNASTATUS
};
```

---

## 11.4. Parse PQTMEPE

Output:

```text
GnssFixState:
- epe2dM
- epe3dM
```

Nếu bản tin có North/East/Down:

```text
AccuracyInfo hoặc GnssFixState mở rộng:
- epeNorthM
- epeEastM
- epeDownM
```

Trong phiên bản đầu có thể lưu vào `GnssFixState`:

```cpp
state.epe2dM = OptionalDouble{true, epe2d};
state.epe3dM = OptionalDouble{true, epe3d};
```

---

## 11.5. Parse PQTMJAMMINGSTATUS / PAIRSPF / PMTKSPF

Map chung:

```text
0 -> Unknown
1 -> Healthy
2 -> Warning
3 -> Critical
```

Output:

```cpp
RfStatus rf;
RfBlockStatus block;
block.jammingState = mapQuectelJammingStatus(rawStatus);
rf.blocks.push_back(block);
```

---

## 11.6. Parse PQTMANTENNASTATUS

Map cần profile-specific.

Đề xuất enum trung gian:

```cpp
AntennaStatus mapQuectelAntennaStatus(int raw, GnssProfileType profile) {
    switch (profile) {
        case GnssProfileType::QuectelLg29xPLgx80P:
            // 1 normal, 2 open, 3 short theo profile LG29xP/LGx80P
            break;
        case GnssProfileType::QuectelL89R2:
            // 0 normal, 1 open, 2 short theo L89 R2
            break;
        default:
            return AntennaStatus::Unknown;
    }
}
```

Không dùng một mapping duy nhất cho mọi Quectel profile.

---

## 11.7. Quectel Command Builder

```cpp
class QuectelCommandBuilder {
public:
    CommandPacket buildVersionQuery(GnssProfileType profile) const;
    CommandPacket buildOutputQuery(GnssProfileType profile) const;
    QVector<CommandPacket> buildEnableNmeaCommands(GnssProfileType profile) const;
    QVector<CommandPacket> buildEnableProprietaryCommands(GnssProfileType profile) const;
    QVector<CommandPacket> buildDisableAfterTestCommands(GnssProfileType profile) const;

private:
    QByteArray buildNmeaLikeCommand(QString body) const;
    QString checksumXor(QString body) const;
    bool isBlacklisted(QString body) const;
};
```

### NMEA-like checksum

```cpp
QString QuectelCommandBuilder::checksumXor(QString body) const {
    quint8 cs = 0;
    for (QChar ch : body) {
        cs ^= static_cast<quint8>(ch.toLatin1());
    }
    return QString("%1").arg(cs, 2, 16, QLatin1Char('0')).toUpper();
}
```

Command tạo động:

```cpp
QByteArray QuectelCommandBuilder::buildNmeaLikeCommand(QString body) const {
    QString cs = checksumXor(body);
    return QString("$%1*%2\r\n").arg(body, cs).toLatin1();
}
```

Không nên hard-code checksum trong code; checksum trong tài liệu chỉ dùng kiểm tra.

---

## 12. GNSS Profile Manager

## 12.1. CommandTemplate

```cpp
enum class CommandSafetyLevel {
    SafeTemporary,
    ReadOnly,
    RiskyPersistent,
    Forbidden
};

struct CommandTemplate {
    QString name;
    QString body;                // Không gồm '$' và '*CS' với ASCII command
    CommandProtocol protocol;
    CommandSafetyLevel safety = CommandSafetyLevel::SafeTemporary;
    bool requireAck = false;
    int timeoutMs = 1000;
    QString description;
};
```

---

## 12.2. CommandProfile

```cpp
struct CommandProfile {
    QString profileName;
    GnssProfileType profileType;
    QVector<CommandTemplate> detectCommands;
    QVector<CommandTemplate> queryOutputCommands;
    QVector<CommandTemplate> enableNmeaCommands;
    QVector<CommandTemplate> enableProprietaryCommands;
    QVector<CommandTemplate> disableAfterTestCommands;
    QStringList parseIfPresent;
    QStringList blacklistedBodies;
};
```

---

## 12.3. GnssProfileManager

```cpp
class GnssProfileManager : public QObject {
    Q_OBJECT

public:
    explicit GnssProfileManager(QObject* parent = nullptr);

    bool loadProfiles(const QString& configDir, QString* error);
    CommandProfile profile(GnssProfileType type) const;
    QVector<CommandPacket> buildStartupCommands(GnssProfileType type) const;
    QVector<CommandPacket> buildEnableCommands(GnssProfileType type, bool enableProprietary) const;
    QVector<CommandPacket> buildCleanupCommands(GnssProfileType type) const;

    bool validateTemporaryOnly(const CommandPacket& command, QString* reason) const;

signals:
    void profileDetected(Model::GnssModuleInfo moduleInfo);

public slots:
    void onParsedMessage(Protocol::ParsedMessage message);
};
```

---

## 12.4. Temporary-only validator

Validator bắt buộc kiểm tra:

```text
- Không chứa SAVE trong body nếu là PQTM/PAIR/PMTK/PQ command.
- Không chứa SAVEPAR.
- Không chứa BAUD nếu không ở chế độ explicit manual.
- Không chứa PMTK251.
- Không chứa PQBAUD.
- Không set UBX layer BBR/Flash.
- Không gửi factory reset/cold start nếu không có yêu cầu riêng.
```

Pseudo-code:

```cpp
bool GnssProfileManager::validateTemporaryOnly(const CommandPacket& cmd, QString* reason) const {
    if (!cmd.temporaryOnly) {
        *reason = "Command is not marked temporary-only";
        return false;
    }

    QString ascii = QString::fromLatin1(cmd.payload).toUpper();
    static const QStringList forbidden = {
        "SAVEPAR", "SAVE", "PQBAUD", "PMTK251", "PAIR513", "PAIR511",
        "FACTORY", "COLD", "RESET"
    };

    for (const QString& token : forbidden) {
        if (ascii.contains(token)) {
            *reason = "Command contains forbidden token: " + token;
            return false;
        }
    }

    if (cmd.protocol == CommandProtocol::UbxBinary) {
        if (ubxCommandWritesBbrOrFlash(cmd.payload)) {
            *reason = "UBX command writes BBR/Flash layer";
            return false;
        }
    }

    return true;
}
```

---

## 13. TestController chi tiết

## 13.1. Trách nhiệm

`TestController` là class điều phối phiên test.

```text
- Nhận lệnh từ UI: connect, disconnect, start test, stop test.
- Điều khiển state machine.
- Gửi command đọc device info.
- Gửi command nhận dạng/bật GNSS messages.
- Khởi tạo logger/analyzer/scoring/diagnosis.
- Nhận parsed messages.
- Cập nhật snapshot.
- Emit dữ liệu realtime cho UI.
```

---

## 13.2. Header đề xuất

```cpp
class TestController : public QObject {
    Q_OBJECT

public:
    explicit TestController(QObject* parent = nullptr);
    ~TestController() override;

    AppState appState() const;

public slots:
    void connectSerial(const Serial::SerialConfig& config);
    void disconnectSerial();
    void startTest(const TestConfig& config);
    void stopTest();

private slots:
    void onSerialOpened();
    void onSerialClosed();
    void onSerialError(QString errorText);
    void onParsedMessage(Protocol::ParsedMessage message);
    void onTestTick();
    void onWindowTick();
    void onTestDurationReached();

signals:
    void appStateChanged(AppState state);
    void snapshotUpdated(Model::GnssSnapshot snapshot);
    void windowSummaryReady(Model::WindowSummary summary);
    void eventRaised(TestEvent event);
    void scoreUpdated(Model::ScoreResult score);
    void diagnosisUpdated(Model::DiagnosisResult diagnosis);
    void testFinished(Model::TestSummary summary);
    void userMessage(QString message, QString severity);

private:
    void setState(AppState state);
    void startDeviceIdentification();
    void startGnssConfiguration();
    void beginAcquisition();
    void finalizeTest(bool aborted);
    void sendCommandSequence(const QVector<CommandPacket>& commands);

private:
    AppState m_state = AppState::Idle;
    TestConfig m_testConfig;
    Model::GnssSnapshot m_snapshot;
    SessionManager* m_sessionManager = nullptr;
    CommandOrchestrator* m_commandOrchestrator = nullptr;
    Analysis::RealtimeAnalyzer* m_realtimeAnalyzer = nullptr;
    Analysis::WindowAnalyzer* m_windowAnalyzer = nullptr;
    Scoring::ScoringEngine* m_scoringEngine = nullptr;
    Diagnosis::DiagnosisEngine* m_diagnosisEngine = nullptr;
    Logging::LoggerManager* m_loggerManager = nullptr;

    QTimer m_testTimer;
    QTimer m_uiUpdateTimer;
    QTimer m_windowTimer;
};
```

---

## 13.3. TestConfig

```cpp
struct TestConfig {
    int durationSeconds = 120;       // 60, 120, 300
    int windowSeconds = 30;
    GnssProfileType profileType = GnssProfileType::Auto;
    bool enableProprietary = true;
    bool staticPositionTest = true;
    QString proprietaryApplyMode = "temporary_only";
    QString logRoot = "logs";
};
```

Validation:

```cpp
bool validateTestConfig(const TestConfig& cfg, QString* error) {
    if (!(cfg.durationSeconds == 60 || cfg.durationSeconds == 120 || cfg.durationSeconds == 300)) {
        *error = "Invalid test duration";
        return false;
    }
    if (cfg.windowSeconds != 30) {
        *error = "Only 30-second window is supported in this version";
        return false;
    }
    if (cfg.proprietaryApplyMode != "temporary_only") {
        *error = "Only temporary_only proprietary mode is allowed";
        return false;
    }
    return true;
}
```

---

## 14. Luồng Start Test chi tiết

## 14.1. Sequence tổng quát

```text
UI.MainWindow
  -> TestController.connectSerial(config)
    -> SerialPortManager.open(config)
      -> opened()
        -> TestController.startDeviceIdentification()
          -> CommandOrchestrator.sendReadDeviceInfo()
          -> ProtocolDispatcher parses device response
          -> TestController receives DeviceInfo
        -> TestController.startGnssConfiguration()
          -> GnssProfileManager.detect/profile
          -> CommandOrchestrator sends temporary enable commands
        -> ReadyToTest

UI.StartTest
  -> TestController.startTest(testConfig)
    -> LoggerManager.startSession()
    -> RealtimeAnalyzer.reset()
    -> WindowAnalyzer.start(30s)
    -> QTimer duration timer start
    -> Testing
```

---

## 14.2. Gửi command đọc thông tin thiết bị

Vì lệnh đọc thông tin thiết bị phụ thuộc firmware thiết bị chính, không phải module GNSS, cần để trong config:

```json
{
  "device_info_command": {
    "name": "READ_DEVICE_INFO",
    "protocol": "plain_ascii",
    "payload_ascii": "ATI\r\n",
    "timeout_ms": 1500,
    "response_parser": "device_info_default"
  }
}
```

Nếu thiết bị dùng command riêng:

```json
{
  "device_info_command": {
    "name": "READ_DEVICE_INFO",
    "protocol": "plain_ascii",
    "payload_ascii": "READ_INFO\r\n",
    "timeout_ms": 1500,
    "response_parser": "imei_device_type_regex"
  }
}
```

Parser device info nên dùng regex cấu hình được:

```json
{
  "imei_regex": "IMEI[:= ]+([0-9]{14,17})",
  "device_type_regex": "(?:MODEL|TYPE)[:= ]+([A-Za-z0-9_\\-]+)"
}
```

---

## 15. RealtimeAnalyzer chi tiết

## 15.1. Trách nhiệm

```text
- Nhận ParsedMessage.
- Merge dữ liệu vào GnssSnapshot.
- Cập nhật trạng thái vệ tinh/tín hiệu.
- Cập nhật serial statistics.
- Chuyển dữ liệu cho các analyzer con.
- Emit snapshot theo chu kỳ, không emit quá dày.
```

---

## 15.2. Header đề xuất

```cpp
class RealtimeAnalyzer : public QObject {
    Q_OBJECT

public:
    explicit RealtimeAnalyzer(QObject* parent = nullptr);

    void reset(const TestConfig& config);
    Model::GnssSnapshot snapshot() const;

public slots:
    void onParsedMessage(Protocol::ParsedMessage message);
    void onSerialStatusUpdated(Model::SerialStatus status);

signals:
    void snapshotUpdated(Model::GnssSnapshot snapshot);
    void eventDetected(TestEvent event);

private:
    void mergeDeviceInfo(const Model::DeviceInfo& info);
    void mergeModuleInfo(const Model::GnssModuleInfo& info);
    void mergeFixState(const Model::GnssFixState& state);
    void mergeSatellites(const QVector<Model::SatelliteInfo>& satellites);
    void mergeSignals(const QVector<Model::SignalInfo>& signals);
    void mergeRfStatus(const Model::RfStatus& rf);

private:
    Model::GnssSnapshot m_snapshot;
    Analysis::SignalAnalyzer m_signalAnalyzer;
    Analysis::AccuracyAnalyzer m_accuracyAnalyzer;
    Analysis::FixStabilityAnalyzer m_fixAnalyzer;
    Analysis::StaticPositionAnalyzer m_staticAnalyzer;
    Analysis::Rs232QualityAnalyzer m_serialAnalyzer;
    Analysis::RfHealthAnalyzer m_rfAnalyzer;
    Analysis::EventDetector m_eventDetector;
};
```

---

## 15.3. Merge priority

Quy tắc ưu tiên dữ liệu:

| Field | Ưu tiên 1 | Ưu tiên 2 | Fallback |
|---|---|---|---|
| Position | UBX-NAV-PVT / PQTMPVT | RMC | GGA |
| Fix valid | UBX-NAV-STATUS/PVT | RMC status | GGA quality |
| Used satellites | UBX-NAV-PVT/PQTM | GGA | GSA |
| HDOP/PDOP | PQTMDOP/UBX PVT | GSA | GGA HDOP |
| Accuracy | hAcc/EPE | GST sigma | HDOP only |
| C/N0 | UBX-NAV-SIG/SAT | GSV | none |
| prRes | UBX-NAV-SIG/SAT | none | unavailable |
| RF/jamming | UBX-MON-RF/PQTM/PAIRSPF | none | unavailable |

---

## 16. SignalAnalyzer

## 16.1. Output metrics

```cpp
struct SignalMetrics {
    double avgCnoAll = 0.0;
    double avgCnoUsed = 0.0;
    double medianCnoUsed = 0.0;
    double maxCno = 0.0;
    double minCno = 0.0;
    double stddevCnoUsed = 0.0;

    int trackedSatelliteCount = 0;
    int usedSatelliteCount = 0;
    int countCnoGe20 = 0;
    int countCnoGe30 = 0;
    int countCnoGe35 = 0;
    int countCnoGe40 = 0;

    QMap<GnssSystem, double> avgCnoBySystem;
    QMap<SignalBand, double> avgCnoByBand;
};
```

---

## 16.2. Algorithm

```cpp
SignalMetrics SignalAnalyzer::calculate(const GnssSnapshot& snapshot) {
    QVector<double> allCno;
    QVector<double> usedCno;

    for (const auto& sig : snapshot.signals) {
        if (!sig.cnoDbHz.valid) continue;
        allCno.push_back(sig.cnoDbHz.value);
        if (sig.pseudorangeUsed || sig.carrierRangeUsed || sig.dopplerUsed) {
            usedCno.push_back(sig.cnoDbHz.value);
        }
    }

    if (usedCno.empty()) {
        for (const auto& sat : snapshot.satellites) {
            if (!sat.cnoDbHz.valid) continue;
            allCno.push_back(sat.cnoDbHz.value);
            if (sat.usedInFix) usedCno.push_back(sat.cnoDbHz.value);
        }
    }

    // tính avg, median, stddev, thresholds
}
```

---

## 17. AccuracyAnalyzer

## 17.1. AccuracyMetrics

```cpp
struct AccuracyMetrics {
    double hAccOrEpe2dM = 0.0;
    double vAccOrEpe3dM = 0.0;
    double hdop = 0.0;
    double pdop = 0.0;
    double avgAbsPrResM = 0.0;
    double p95AbsPrResM = 0.0;
    bool hasDirectAccuracyEstimate = false;
    bool hasPseudorangeResidual = false;
};
```

---

## 17.2. Chọn accuracy estimate

```cpp
OptionalDouble chooseHorizontalAccuracy(const GnssFixState& fix) {
    if (fix.hAccM.valid) return fix.hAccM;
    if (fix.epe2dM.valid) return fix.epe2dM;
    return OptionalDouble{false, 0.0};
}
```

Nếu không có accuracy estimate trực tiếp:

```text
- Không khẳng định sai số mét.
- Dùng HDOP/PDOP để đánh giá hình học vệ tinh.
- Diagnosis ghi: direct accuracy estimate unavailable.
```

---

## 17.3. Pseudorange residual

```cpp
QVector<double> residuals;
for each signal/satellite:
    if prRes.valid and used:
        residuals.push_back(abs(prRes.value));
```

Metrics:

```text
avg_abs_prres_m
median_abs_prres_m
p95_abs_prres_m
max_abs_prres_m
stddev_prres_m
```

---

## 18. FixStabilityAnalyzer

## 18.1. State cần lưu

```cpp
class FixStabilityAnalyzer {
public:
    void reset();
    void addFixState(const GnssFixState& state);
    FixStabilityMetrics metrics(qint64 nowMs) const;

private:
    bool m_lastHasFix = false;
    qint64 m_lastTimestampMs = 0;
    qint64 m_currentNoFixStartMs = -1;

    qint64 m_total3dMs = 0;
    qint64 m_total2dMs = 0;
    qint64 m_totalNoFixMs = 0;
    qint64 m_longestOutageMs = 0;
    int m_fixLossCount = 0;
    int m_fixModeTransitionCount = 0;

    qint64 m_firstValidFixMs = -1;
    qint64 m_testStartMs = 0;
};
```

---

## 18.2. Fix metrics

```cpp
struct FixStabilityMetrics {
    double fixValidRatio = 0.0;
    double fix3dRatio = 0.0;
    double fix2dRatio = 0.0;
    double noFixRatio = 0.0;
    int fixLossCount = 0;
    double longestOutageS = 0.0;
    double totalNoFixDurationS = 0.0;
    double ttffS = -1.0;
    int fixModeTransitionCount = 0;
};
```

---

## 18.3. Quy tắc fix loss

```text
Từ có fix -> no fix: fix_loss_count + 1.
No fix kéo dài: cộng vào total_no_fix_duration.
No fix -> có fix: kết thúc outage.
```

Chống nhiễu dữ liệu:

```text
Nếu chỉ thiếu 1 bản tin nhưng bản tin sau vẫn fix, không tính fix loss ngay.
Có thể đặt debounce 1-2 giây trong config.
```

Config:

```json
{
  "fix_loss_debounce_ms": 1500
}
```

---

## 19. StaticPositionAnalyzer

## 19.1. Input

```text
- Lat/lon hợp lệ từ GnssFixState.
- Speed từ RMC/VTG/UBX/PQTM.
- Chỉ chạy nếu static_position_test = true.
```

---

## 19.2. Geo utility

Dùng công thức equirectangular approximation cho khoảng cách nhỏ:

```cpp
double horizontalDistanceMeters(double lat1, double lon1, double lat2, double lon2) {
    constexpr double R = 6371000.0;
    double phi1 = degToRad(lat1);
    double phi2 = degToRad(lat2);
    double dPhi = degToRad(lat2 - lat1);
    double dLambda = degToRad(lon2 - lon1);
    double x = dLambda * std::cos((phi1 + phi2) / 2.0);
    double y = dPhi;
    return std::sqrt(x*x + y*y) * R;
}
```

Đủ chính xác cho jitter vài mét tới vài trăm mét.

---

## 19.3. Metrics

```cpp
struct StaticStabilityMetrics {
    double meanLat = 0.0;
    double meanLon = 0.0;
    double cep50M = 0.0;
    double cep95M = 0.0;
    double rmsJitterM = 0.0;
    double maxDriftM = 0.0;
    double avgStaticSpeedKmh = 0.0;
    double maxStaticSpeedKmh = 0.0;
    int positionJumpCount = 0;
};
```

---

## 19.4. Algorithm

```cpp
void StaticPositionAnalyzer::addFixState(const GnssFixState& state) {
    if (!state.fixValid) return;
    if (!state.latitudeDeg.valid || !state.longitudeDeg.valid) return;

    m_positions.push_back({state.latitudeDeg.value, state.longitudeDeg.value});

    if (state.speedKmh.valid) {
        m_speeds.push_back(state.speedKmh.value);
    }
}

StaticStabilityMetrics StaticPositionAnalyzer::metrics() const {
    meanLat = average(lat);
    meanLon = average(lon);

    for each position:
        distance = horizontalDistanceMeters(position, meanPosition);
        distances.push_back(distance);

    cep50 = percentile(distances, 50);
    cep95 = percentile(distances, 95);
    rms = sqrt(mean(distance^2));
    maxDrift = max(distance);
}
```

---

## 19.5. Position jump

Config:

```json
{
  "position_jump_threshold_m": 10.0,
  "position_jump_min_interval_ms": 1000
}
```

Nếu khoảng cách giữa hai fix liên tiếp vượt ngưỡng khi thiết bị đứng yên:

```text
Event: POSITION_JUMP
Severity: Warning
```

---

## 20. WindowAnalyzer

## 20.1. Trách nhiệm

```text
- Chia phiên test thành window 30 giây.
- Gom dữ liệu snapshot/fix/signal/rf/serial theo từng window.
- Tính WindowSummary.
- Emit windowSummaryReady.
```

---

## 20.2. Header đề xuất

```cpp
class WindowAnalyzer : public QObject {
    Q_OBJECT

public:
    explicit WindowAnalyzer(QObject* parent = nullptr);

    void reset(int durationSeconds, int windowSeconds);
    void addSnapshot(const GnssSnapshot& snapshot);
    QVector<WindowSummary> finalizeAll();

signals:
    void windowCompleted(WindowSummary summary);

private:
    struct WindowAccumulator;
    int windowIndexForTimestamp(qint64 elapsedMs) const;
    WindowSummary buildSummary(const WindowAccumulator& acc) const;

private:
    int m_durationSeconds = 120;
    int m_windowSeconds = 30;
    qint64 m_testStartMs = 0;
    QVector<WindowAccumulator> m_windows;
};
```

---

## 20.3. WindowAccumulator

```cpp
struct WindowAccumulator {
    int index = 0;
    int startSecond = 0;
    int endSecond = 0;

    QVector<double> cnoUsed;
    QVector<int> usedSatellites;
    QVector<int> visibleSatellites;
    QVector<double> hdop;
    QVector<double> pdop;
    QVector<double> hacc;
    QVector<double> epe2d;
    QVector<double> absPrRes;

    qint64 totalDurationMs = 0;
    qint64 fix3dDurationMs = 0;
    qint64 noFixDurationMs = 0;

    int rfWarningCount = 0;
    int rfCriticalCount = 0;
    int serialChecksumErrorCount = 0;
    int messageGapCount = 0;

    QVector<QPair<double, double>> positions;
};
```

---

## 20.4. Window score

Có thể dùng ScoringEngine phụ hoặc công thức đơn giản:

```cpp
windowScore = weighted(
    signalSubScore,
    accuracySubScore,
    fixSubScore,
    rfSubScore,
    serialSubScore
);
```

Window score dùng để phát hiện pha lỗi:

```text
Nếu window_score giảm > 20 điểm so với trung bình các window khác:
  Event: WINDOW_QUALITY_DROP
```

---

## 21. RS232 Quality Analyzer

## 21.1. Metrics

```cpp
struct Rs232QualityMetrics {
    double checksumErrorRate = 0.0;
    double parserErrorRate = 0.0;
    double framingErrorRate = 0.0;
    double parityErrorRate = 0.0;
    double overrunErrorRate = 0.0;
    double messageGapRate = 0.0;
    double timeoutRate = 0.0;
    double score = 100.0;
};
```

---

## 21.2. Score

Pseudo-code:

```cpp
double Rs232QualityAnalyzer::calculateScore(const SerialStatus& s) {
    double totalMessages = s.validNmeaCount
                         + s.invalidNmeaChecksumCount
                         + s.validProprietaryCount
                         + s.invalidProprietaryChecksumCount
                         + s.unknownMessageCount;

    if (totalMessages <= 0) return 0.0;

    double checksumRate = (s.invalidNmeaChecksumCount + s.invalidProprietaryChecksumCount) / totalMessages;
    double parserRate = s.parserErrorCount / totalMessages;
    double gapRate = s.messageGapCount / totalMessages;

    double score = 100.0;
    score -= clamp(checksumRate * 1000.0, 0.0, 40.0);
    score -= clamp(parserRate * 1000.0, 0.0, 30.0);
    score -= clamp(gapRate * 1000.0, 0.0, 20.0);
    score -= clamp(s.framingErrorCount * 2.0, 0.0, 20.0);
    score -= clamp(s.parityErrorCount * 2.0, 0.0, 20.0);
    score -= clamp(s.overrunErrorCount * 2.0, 0.0, 20.0);

    return clamp(score, 0.0, 100.0);
}
```

Nếu Serial Quality Score < 80:

```text
- UI hiển thị cảnh báo.
- Diagnosis giảm confidence của kết luận GNSS.
```

---

## 22. Scoring Engine chi tiết

## 22.1. ScoreConfig

```cpp
struct OverallWeights {
    double signalScore = 0.25;
    double accuracyScore = 0.25;
    double fixScore = 0.20;
    double stabilityScore = 0.15;
    double rfHealthScore = 0.10;
    double serialQualityScore = 0.05;
};

struct ScoreConfig {
    bool normalizeWeights = true;
    OverallWeights overallWeights;
    QJsonObject signalWeights;
    QJsonObject accuracyWeights;
    QJsonObject fixWeights;
    QJsonObject stabilityWeights;
    QJsonObject rfHealthWeights;
    QJsonObject serialQualityWeights;
};
```

---

## 22.2. ScoringEngine

```cpp
class ScoringEngine {
public:
    explicit ScoringEngine(ScoreConfig config, ThresholdConfig thresholds);

    ScoreResult calculate(
        const GnssSnapshot& snapshot,
        const QVector<WindowSummary>& windows,
        const StaticStabilityMetrics& staticMetrics,
        const FixStabilityMetrics& fixMetrics,
        const Rs232QualityMetrics& serialMetrics
    ) const;

private:
    double calculateOverall(const ScoreResult& partial) const;
    QString labelFromOverall(double score) const;

private:
    ScoreConfig m_config;
    ThresholdConfig m_thresholds;
};
```

---

## 22.3. Score normalization utility

```cpp
double scoreLowerIsBetter(double value, double excellent, double good, double fair, double poor) {
    if (value <= excellent) return 100.0;
    if (value <= good) return interpolate(value, excellent, good, 100.0, 85.0);
    if (value <= fair) return interpolate(value, good, fair, 85.0, 70.0);
    if (value <= poor) return interpolate(value, fair, poor, 70.0, 50.0);
    return std::max(0.0, 50.0 - (value - poor) * 5.0);
}

double scoreHigherIsBetter(double value, double poor, double fair, double good, double excellent) {
    if (value >= excellent) return 100.0;
    if (value >= good) return interpolate(value, good, excellent, 85.0, 100.0);
    if (value >= fair) return interpolate(value, fair, good, 70.0, 85.0);
    if (value >= poor) return interpolate(value, poor, fair, 50.0, 70.0);
    return std::max(0.0, value / poor * 50.0);
}
```

---

## 22.4. Overall score

```cpp
double ScoringEngine::calculateOverall(const ScoreResult& s) const {
    auto w = normalized(m_config.overallWeights);
    return s.signalScore        * w.signalScore
         + s.accuracyScore      * w.accuracyScore
         + s.fixScore           * w.fixScore
         + s.stabilityScore     * w.stabilityScore
         + s.rfHealthScore      * w.rfHealthScore
         + s.serialQualityScore * w.serialQualityScore;
}
```

---

## 22.5. Missing data handling

Nếu thiếu dữ liệu:

```text
- Không gán điểm 0 ngay lập tức nếu feature không được module hỗ trợ.
- Dùng fallback nếu có.
- Giảm confidence hoặc ghi note.
```

Ví dụ:

```text
Không có RF status:
  RF Health Score = neutral 80 nếu các chỉ số gián tiếp không xấu.
  Diagnosis ghi RF data unavailable.

Không có hAcc/EPE:
  Accuracy Score dùng HDOP/PDOP.
  Không kết luận chính xác sai số mét.

Không có prRes:
  Không dùng prRes trong score.
  Normalize lại trọng số accuracy nội bộ.
```

---

## 23. Diagnosis Engine chi tiết

## 23.1. DiagnosisRule

```cpp
struct DiagnosisContext {
    GnssSnapshot snapshot;
    ScoreResult score;
    QVector<WindowSummary> windows;
    StaticStabilityMetrics staticMetrics;
    FixStabilityMetrics fixMetrics;
    Rs232QualityMetrics serialMetrics;
};

class DiagnosisRule {
public:
    virtual ~DiagnosisRule() = default;
    virtual QString id() const = 0;
    virtual std::optional<DiagnosisResult> evaluate(const DiagnosisContext& ctx) const = 0;
};
```

---

## 23.2. DiagnosisEngine

```cpp
class DiagnosisEngine {
public:
    DiagnosisEngine();
    DiagnosisResult diagnose(const DiagnosisContext& ctx) const;

private:
    QVector<std::unique_ptr<DiagnosisRule>> m_rules;
};
```

Nếu nhiều rule match:

```text
- Chọn rule có confidence cao nhất.
- Nếu nhiều nguyên nhân đồng thời, cho phép danh sách multiple diagnoses ở phiên bản sau.
```

---

## 23.3. Rule: Antenna weak

Điều kiện:

```text
avg_cno_used thấp
used_satellite_count thấp
accuracy xấu
RF jamming không critical
Serial quality tốt
```

Pseudo-code:

```cpp
if (signal.avgCnoUsed < 28 && signal.usedSatelliteCount < 6 && serial.score > 90) {
    confidence = 0.75;
    if (rf.jamming == Healthy || rfUnavailable) confidence += 0.1;
    return DiagnosisResult("Weak antenna / poor sky view", confidence, evidence, action);
}
```

---

## 23.4. Rule: RF interference / chassis

Điều kiện:

```text
jamming warning/critical
C/N0 tụt theo window
Fix loss xuất hiện cùng window RF warning
Serial quality tốt
```

Pseudo-code:

```cpp
if ((rf.warningCount > 0 || rf.criticalCount > 0) && serial.score > 90) {
    confidence = rf.criticalCount > 0 ? 0.9 : 0.75;
    if (windowQualityDropCorrelatesWithRf(ctx.windows)) confidence += 0.05;
    return DiagnosisResult("RF interference / jamming", confidence, evidence, action);
}
```

---

## 23.5. Rule: Multipath

Điều kiện:

```text
C/N0 không thấp
Used satellites đủ
prRes cao hoặc CEP95 cao
hAcc/EPE xấu
Không có jamming critical
```

---

## 23.6. Rule: RS232 link issue

Điều kiện:

```text
Serial quality thấp
Checksum/parser/framing/parity/overrun error cao
GNSS metrics dao động không tương quan RF
```

Nếu match:

```text
- Diagnosis phải ưu tiên báo lỗi RS232.
- Giảm độ tin cậy mọi kết luận GNSS.
```

---

## 23.7. Rule: Open-sky blocked

Điều kiện:

```text
Visible satellites ít
C/N0 thấp đồng đều
Không có RF warning
Không có serial error
```

---

## 24. Logging Layer chi tiết

## 24.1. LoggerManager

```cpp
class LoggerManager : public QObject {
    Q_OBJECT

public:
    explicit LoggerManager(QObject* parent = nullptr);

    bool startSession(const TestSession& session, QString* error);
    void stopSession();
    void flush();

public slots:
    void logRawFrame(Protocol::RawFrame frame);
    void logCommand(CommandPacket command, qint64 timestampMs);
    void logWindowSummary(Model::WindowSummary summary);
    void logEvent(TestEvent event);
    void writeFinalSummary(Model::TestSummary summary);

signals:
    void logPathsReady(QString rawPath, QString summaryPath, QString windowPath, QString eventPath);
    void logError(QString errorText);

private:
    RawLogger m_rawLogger;
    SummaryLogger m_summaryLogger;
    WindowLogger m_windowLogger;
    EventLogger m_eventLogger;
};
```

---

## 24.2. LogPathBuilder

```cpp
class LogPathBuilder {
public:
    explicit LogPathBuilder(QString root);

    LogPaths build(const DeviceInfo& device, const QDateTime& startTime) const;

private:
    QString safeFilePart(QString value) const;
};
```

Path:

```text
logs/YYYY-MM-DD/raw/YYYYMMDD_HHMMSS_IMEIxxxx.raw.log
logs/YYYY-MM-DD/summary/YYYYMMDD_HHMMSS_IMEIxxxx.summary.json
logs/YYYY-MM-DD/windows/YYYYMMDD_HHMMSS_IMEIxxxx.windows.csv
logs/YYYY-MM-DD/events/YYYYMMDD_HHMMSS_IMEIxxxx.events.csv
```

Nếu chưa có IMEI:

```text
UNKNOWN_YYYYMMDD_HHMMSS
```

---

## 24.3. Raw log format

CSV hoặc line-based text. Đề xuất line-based CSV:

```csv
pc_time,direction,protocol,message,raw_ascii,raw_hex,checksum_status,parser_status,note
```

Ghi cả RX và TX.

Với binary UBX:

```text
raw_ascii rỗng
raw_hex có dữ liệu hex uppercase không có khoảng trắng hoặc có khoảng trắng tùy config
```

---

## 24.4. Summary JSON serialization

Dùng `QJsonObject`.

```cpp
QJsonObject toJson(const TestSummary& summary);
QJsonObject toJson(const DeviceInfo& info);
QJsonObject toJson(const ScoreResult& score);
QJsonArray toJson(const QVector<WindowSummary>& windows);
```

---

## 24.5. Flush policy

```text
Raw log:
  flush định kỳ mỗi 1 giây hoặc mỗi N dòng.

Summary log:
  ghi khi kết thúc test.

Window log:
  append sau mỗi window hoàn thành.

Event log:
  append ngay khi có event.
```

Nếu ứng dụng crash giữa chừng, raw log vẫn còn phần lớn dữ liệu.

---

## 25. Configuration Layer chi tiết

## 25.1. AppConfig

```cpp
struct AppConfig {
    qint32 defaultBaudrate = 115200;
    QVector<int> allowedTestDurationsSeconds = {60, 120, 300};
    int defaultTestDurationSeconds = 120;
    int windowSeconds = 30;
    GnssProfileType defaultProfile = GnssProfileType::Auto;
    bool staticPositionTestDefault = true;
    QString logRoot = "logs";
    QString proprietaryApplyMode = "temporary_only";
    int uiUpdateIntervalMs = 500;
};
```

---

## 25.2. ConfigManager

```cpp
class ConfigManager {
public:
    bool loadAll(QString configDir, QString* error);

    AppConfig appConfig() const;
    ScoreConfig scoreConfig() const;
    ThresholdConfig thresholdConfig() const;
    QVector<CommandProfile> commandProfiles() const;

private:
    AppConfig m_appConfig;
    ScoreConfig m_scoreConfig;
    ThresholdConfig m_thresholdConfig;
    QVector<CommandProfile> m_commandProfiles;
};
```

---

## 25.3. Config validation

Bắt buộc validate:

```text
- duration chỉ thuộc [60,120,300]
- default duration thuộc allowed durations
- window_seconds = 30
- proprietary_apply_mode = temporary_only
- score weights không âm
- threshold tăng/giảm đúng hướng
- command profile không chứa forbidden command
```

Nếu config lỗi:

```text
- Không start app với config nguy hiểm.
- Dùng default an toàn.
- Hiển thị warning trong UI.
```

---

## 26. UI Low-Level Design

## 26.1. MainWindow composition

```cpp
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    void bindController(TestController* controller);

private slots:
    void onAppStateChanged(AppState state);
    void onSnapshotUpdated(Model::GnssSnapshot snapshot);
    void onWindowSummaryReady(Model::WindowSummary summary);
    void onScoreUpdated(Model::ScoreResult score);
    void onDiagnosisUpdated(Model::DiagnosisResult diagnosis);
    void onTestFinished(Model::TestSummary summary);

private:
    ConnectionPanel* m_connectionPanel = nullptr;
    TestConfigPanel* m_testConfigPanel = nullptr;
    DeviceInfoPanel* m_deviceInfoPanel = nullptr;
    LiveGnssPanel* m_liveGnssPanel = nullptr;
    SatelliteTablePanel* m_satelliteTablePanel = nullptr;
    RfAntennaPanel* m_rfAntennaPanel = nullptr;
    Rs232QualityPanel* m_rs232QualityPanel = nullptr;
    WindowAnalysisPanel* m_windowAnalysisPanel = nullptr;
    ScoreDiagnosisPanel* m_scoreDiagnosisPanel = nullptr;
    LogPanel* m_logPanel = nullptr;
    RawMonitorPanel* m_rawMonitorPanel = nullptr;
};
```

---

## 26.2. UI update frequency

Không update UI theo từng byte hoặc từng message nếu tốc độ cao.

Đề xuất:

```text
- Parser/analyzer cập nhật dữ liệu liên tục.
- UI snapshot update mỗi 500 ms.
- Satellite table update mỗi 500–1000 ms.
- Raw monitor giới hạn số dòng hiển thị, ví dụ 1000 dòng cuối.
```

---

## 26.3. SatelliteTableModel

Dùng `QAbstractTableModel`, không dùng `QTableWidget` nếu bảng cập nhật nhiều.

Columns:

```text
GNSS | SV ID | Signal | C/N0 | Elevation | Azimuth | Used | prRes | Quality | Source
```

---

## 26.4. WindowTableModel

Columns:

```text
Window | Time Range | C/N0 Used | Used SV | Visible SV | hAcc/EPE | HDOP | Fix Ratio | RF | Serial | Score
```

---

## 26.5. UI state enable/disable

| State | Connect | Disconnect | Start Test | Stop Test | Config fields |
|---|---:|---:|---:|---:|---:|
| Idle | Enabled | Disabled | Disabled | Disabled | Enabled |
| Connecting | Disabled | Enabled | Disabled | Disabled | Disabled |
| Connected | Disabled | Enabled | Enabled | Disabled | Enabled |
| Testing | Disabled | Disabled | Disabled | Enabled | Disabled |
| SavingLogs | Disabled | Disabled | Disabled | Disabled | Disabled |
| Completed | Disabled | Enabled | Enabled | Disabled | Enabled |
| Error | Enabled | Disabled | Disabled | Disabled | Enabled |

---

## 27. Threading design chi tiết

## 27.1. Thread đề xuất

```text
Main/UI Thread:
  - QWidget/UI
  - TestController state machine
  - QTimer UI update

Serial Thread:
  - QSerialPort
  - SerialPortManager
  - CommandSender write

Parser/Analysis Thread:
  - FrameExtractor
  - ProtocolDispatcher
  - RealtimeAnalyzer
  - WindowAnalyzer

Logging Thread:
  - RawLogger
  - CSV/JSON file writes
```

Phiên bản MVP có thể gộp Parser/Analysis vào Serial thread nếu tốc độ dữ liệu thấp, nhưng khuyến nghị tách để tránh block đọc serial khi logging hoặc scoring phức tạp.

---

## 27.2. Signal/slot queued connection

Khi cross-thread:

```cpp
connect(serialManager, &SerialPortManager::bytesReceived,
        dispatcher, &ProtocolDispatcher::onBytesReceived,
        Qt::QueuedConnection);
```

Data truyền qua signal nên là type copyable:

```text
QByteArray
QString
int/double
Data struct đã Q_DECLARE_METATYPE nếu cần
```

Đăng ký metatype:

```cpp
qRegisterMetaType<Model::GnssSnapshot>("Model::GnssSnapshot");
qRegisterMetaType<Model::WindowSummary>("Model::WindowSummary");
qRegisterMetaType<Model::ScoreResult>("Model::ScoreResult");
qRegisterMetaType<Model::DiagnosisResult>("Model::DiagnosisResult");
```

---

## 27.3. Shutdown sequence

```text
1. UI Stop/Close.
2. TestController chuyển Stopping.
3. Dừng duration/window timers.
4. Gửi cleanup commands nếu cần và an toàn.
5. Stop SerialReader.
6. Flush LoggerManager.
7. Quit parser/logging threads.
8. Đóng serial port.
9. Destroy QObject theo đúng thread ownership.
```

---

## 28. Error handling

## 28.1. Error categories

```cpp
enum class ErrorCategory {
    SerialOpenError,
    SerialRuntimeError,
    CommandTimeout,
    ParserError,
    ChecksumError,
    ConfigError,
    LogWriteError,
    ProfileError,
    InternalError
};

struct AppError {
    ErrorCategory category;
    QString message;
    QString detail;
    QString severity; // Info, Warning, Error, Critical
    qint64 timestampMs = 0;
};
```

---

## 28.2. Chính sách lỗi

| Lỗi | Hành động |
|---|---|
| Không mở được COM | Không start test, báo lỗi |
| Mất kết nối serial khi test | Stop test, ghi summary partial |
| NMEA checksum lỗi | Ghi counter, không dừng test |
| Parser lỗi 1 frame | Ghi raw + event, tiếp tục |
| Log write lỗi | Cảnh báo, vẫn tiếp tục nếu raw data còn xử lý được |
| Command proprietary bị blacklist | Không gửi, tiếp tục NMEA only |
| Không nhận dạng module | Chuyển NMEA only |

---

## 29. CMake Low-Level Design

## 29.1. Target đề xuất

```text
gnss_core       : model, util, protocol, analysis, scoring, diagnosis, config
gnss_serial     : serial communication
gnss_logging    : logging
gnss_ui         : Qt Widgets UI
gnss_app        : executable
gnss_tests      : unit tests
```

---

## 29.2. CMakeLists gốc mẫu

```cmake
cmake_minimum_required(VERSION 3.24)
project(GnssRs232Analyzer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets SerialPort)

add_subdirectory(src)
add_subdirectory(tests)
```

---

## 29.3. src/CMakeLists mẫu

```cmake
add_library(gnss_core
    model/common_types.h
    protocol/protocol_dispatcher.cpp
    protocol/checksum_validator.cpp
    protocol/frame_extractor.cpp
    protocol/nmea/nmea_parser.cpp
    protocol/ubx/ubx_parser.cpp
    protocol/quectel/quectel_parser.cpp
    analysis/realtime_analyzer.cpp
    analysis/window_analyzer.cpp
    scoring/scoring_engine.cpp
    diagnosis/diagnosis_engine.cpp
    config/config_manager.cpp
)

target_link_libraries(gnss_core PUBLIC Qt6::Core)
target_include_directories(gnss_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_library(gnss_serial
    serial/serial_port_manager.cpp
    serial/command_sender.cpp
)
target_link_libraries(gnss_serial PUBLIC Qt6::Core Qt6::SerialPort gnss_core)

add_library(gnss_logging
    logging/logger_manager.cpp
    logging/raw_logger.cpp
    logging/summary_logger.cpp
    logging/window_logger.cpp
    logging/event_logger.cpp
)
target_link_libraries(gnss_logging PUBLIC Qt6::Core gnss_core)

add_library(gnss_ui
    ui/main_window.cpp
    ui/panels/connection_panel.cpp
    ui/panels/test_config_panel.cpp
)
target_link_libraries(gnss_ui PUBLIC Qt6::Core Qt6::Widgets gnss_core)

add_executable(gnss_rs232_analyzer main.cpp)
target_link_libraries(gnss_rs232_analyzer PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::SerialPort
    gnss_core
    gnss_serial
    gnss_logging
    gnss_ui
)
```

---

## 30. Unit Test Design

## 30.1. Parser tests

Test cases NMEA:

```text
- GGA valid checksum.
- GGA invalid checksum.
- RMC valid/invalid status.
- GSV multi-sentence.
- GSA 2D/3D/no fix.
- Empty field handling.
- Talker GP/GN/GL/GA/GB.
```

Test cases UBX:

```text
- Valid frame extraction.
- Invalid checksum.
- NAV-PVT length too short.
- NAV-SAT multiple satellites.
- MON-RF jamming mapping.
```

Test cases Quectel:

```text
- PQTMVERNO parse.
- PQTMEPE parse.
- PQTMJAMMINGSTATUS parse.
- PQTMANTENNASTATUS profile-specific mapping.
- PAIRSPF parse.
- PMTK705 parse.
```

---

## 30.2. Analyzer tests

```text
- C/N0 average/median/stddev.
- Used satellites only.
- hAcc/EPE priority.
- Fix loss count with debounce.
- CEP50/CEP95 static test.
- Window 30s split for 60/120/300s.
```

---

## 30.3. Scoring tests

```text
- Overall weight normalize.
- Missing hAcc fallback to HDOP.
- Missing RF data neutral score.
- Serial quality penalty.
- Label Excellent/Good/Fair/Poor/Fail.
```

---

## 30.4. Command safety tests

```text
- Reject PQTMSAVEPAR.
- Reject PQBAUD.
- Reject PMTK251.
- Reject command with SAVE token.
- Reject UBX config writing BBR/Flash.
- Accept temporary-only PQTMCFGMSGRATE.
- Accept read-only version query.
```

---

## 31. Các file config mẫu

## 31.1. app_config.json

```json
{
  "default_baudrate": 115200,
  "allowed_test_durations_seconds": [60, 120, 300],
  "default_test_duration_seconds": 120,
  "window_seconds": 30,
  "default_gnss_profile": "auto",
  "static_position_test_default": true,
  "log_root": "logs",
  "proprietary_apply_mode": "temporary_only",
  "ui_update_interval_ms": 500,
  "fix_loss_debounce_ms": 1500,
  "position_jump_threshold_m": 10.0
}
```

---

## 31.2. score_config.json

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
  },
  "signal_score_weights": {
    "avg_cno_used": 0.35,
    "median_cno_used": 0.20,
    "used_satellite_count": 0.20,
    "constellation_diversity": 0.10,
    "cno_stability": 0.15
  },
  "accuracy_score_weights": {
    "hacc_or_epe2d": 0.40,
    "pdop_hdop": 0.25,
    "pseudorange_residual": 0.25,
    "speed_accuracy": 0.10
  }
}
```

---

## 31.3. command profile JSON mẫu cho Quectel LG29xP/LGx80P

```json
{
  "profile_name": "quectel_lg29xp_lgx80p",
  "profile_type": "quectel_lg29xp_lgx80p",
  "apply_mode": "temporary_only",
  "detect_commands": [
    {
      "name": "PQTMVERNO",
      "protocol": "nmea_ascii",
      "body": "PQTMVERNO",
      "safety": "read_only",
      "require_ack": false,
      "timeout_ms": 1000
    }
  ],
  "query_output_commands": [
    {
      "name": "PQTMLSTMSG",
      "protocol": "nmea_ascii",
      "body": "PQTMLSTMSG",
      "safety": "read_only",
      "require_ack": false,
      "timeout_ms": 1000
    }
  ],
  "enable_nmea_commands": [
    { "name": "Enable GGA", "protocol": "nmea_ascii", "body": "PQTMCFGMSGRATE,W,GGA,1", "safety": "safe_temporary" },
    { "name": "Enable GSA", "protocol": "nmea_ascii", "body": "PQTMCFGMSGRATE,W,GSA,1", "safety": "safe_temporary" },
    { "name": "Enable GSV", "protocol": "nmea_ascii", "body": "PQTMCFGMSGRATE,W,GSV,1", "safety": "safe_temporary" },
    { "name": "Enable RMC", "protocol": "nmea_ascii", "body": "PQTMCFGMSGRATE,W,RMC,1", "safety": "safe_temporary" },
    { "name": "Enable VTG", "protocol": "nmea_ascii", "body": "PQTMCFGMSGRATE,W,VTG,1", "safety": "safe_temporary" }
  ],
  "enable_proprietary_commands": [
    { "name": "Enable PQTMEPE", "protocol": "nmea_ascii", "body": "PQTMCFGMSGRATE,W,PQTMEPE,1,2", "safety": "safe_temporary" },
    { "name": "Enable PQTMPVT", "protocol": "nmea_ascii", "body": "PQTMCFGMSGRATE,W,PQTMPVT,1,1", "safety": "safe_temporary" },
    { "name": "Enable PQTMDOP", "protocol": "nmea_ascii", "body": "PQTMCFGMSGRATE,W,PQTMDOP,1,1", "safety": "safe_temporary" },
    { "name": "Enable PQTMNAV", "protocol": "nmea_ascii", "body": "PQTMCFGMSGRATE,W,PQTMNAV,1,1", "safety": "safe_temporary" },
    { "name": "Enable PQTMJAMMINGSTATUS", "protocol": "nmea_ascii", "body": "PQTMCFGMSGRATE,W,PQTMJAMMINGSTATUS,1,1", "safety": "safe_temporary" }
  ],
  "blacklist_tokens": [
    "SAVEPAR",
    "SAVE",
    "PQBAUD",
    "PMTK251",
    "PAIR513",
    "PAIR511"
  ]
}
```

Checksum không lưu cố định trong config. Phần mềm tự tính khi build command.

---

## 32. Acceptance Criteria cho LLD

## 32.1. Chức năng tối thiểu

```text
- Build được trên Windows và Linux bằng CMake.
- Mở được COM/ttyUSB.
- Chọn được thời gian test 1/2/5 phút, mặc định 2 phút.
- Gửi được lệnh đọc IMEI/device type.
- Bật được NMEA cần thiết.
- Parse được GGA/GSA/GSV/RMC/VTG.
- Hiển thị live fix, satellite, C/N0, HDOP, RS232 status.
- Chia window 30 giây.
- Ghi raw log, summary log, window log, event log.
```

---

## 32.2. Chức năng nâng cao

```text
- Nhận dạng u-blox/Quectel.
- Bật proprietary message temporary only.
- Parse UBX-NAV-PVT, NAV-SAT, NAV-SIG, MON-RF.
- Parse Quectel PQTMEPE, PQTMPVT, PQTMJAMMINGSTATUS, PQTMANTENNASTATUS nếu profile hỗ trợ.
- Tính hAcc/EPE, prRes, RF health, static CEP95.
- Tính điểm thành phần và Overall Score theo config.
- Diagnosis nguyên nhân nghi ngờ.
```

---

## 32.3. Yêu cầu an toàn bắt buộc

```text
- Không gửi lệnh ghi flash/NVM ở chế độ mặc định.
- Không gửi lệnh đổi baudrate tự động.
- Không gửi lệnh reset/cold start tự động.
- Không kết luận chắc chắn về RF nếu module không cung cấp RF/jamming data.
- Nếu serial quality kém, phải cảnh báo kết quả GNSS có thể không đáng tin cậy.
```

---

## 33. Gợi ý thứ tự triển khai theo LLD

```text
Sprint 1:
  - CMake skeleton.
  - Qt MainWindow cơ bản.
  - SerialPortManager.
  - Raw log.

Sprint 2:
  - FrameExtractor.
  - NMEA parser GGA/RMC/GSA/GSV/VTG.
  - Live GNSS UI.

Sprint 3:
  - TestController state machine.
  - Test duration 1/2/5 phút.
  - WindowAnalyzer 30 giây.
  - Summary/window/event logs.

Sprint 4:
  - ScoringEngine cơ bản.
  - RS232 Quality Analyzer.
  - StaticPositionAnalyzer.

Sprint 5:
  - u-blox parser + command builder temporary-only.
  - UBX-NAV-PVT/NAV-SAT/NAV-SIG/MON-RF.

Sprint 6:
  - Quectel profile manager.
  - PQTM/PAIR/PMTK parser.
  - Quectel command safety validator.

Sprint 7:
  - Diagnosis Engine.
  - UI polish.
  - Packaging Windows/Linux.
  - Field test và hiệu chỉnh threshold.
```

---

## 34. Kết luận

Thiết kế chi tiết này chia phần mềm thành các module độc lập: UI, serial communication, protocol parser, profile/command manager, realtime analysis, window analysis, scoring, diagnosis và logging. Cách chia này phù hợp với stack **C++20 + Qt 6 Widgets + Qt SerialPort + CMake**, dễ build trên Windows/Linux và đủ linh hoạt để mở rộng từ NMEA chuẩn sang u-blox UBX và Quectel proprietary.

Điểm bắt buộc trong triển khai là mọi lệnh proprietary chỉ được áp dụng ở chế độ **temporary only**. Phần mềm phải có lớp command safety validator để chặn các lệnh có nguy cơ ghi cấu hình vĩnh viễn, đổi baudrate, reset module hoặc thay đổi mode hoạt động lâu dài.
