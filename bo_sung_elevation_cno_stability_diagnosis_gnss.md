# Kế hoạch bổ sung Elevation-C/N₀, Static Stability Diagnosis và Test Mode vào phần mềm RS232 GNSS Analyzer

## 1. Mục tiêu bổ sung

Tài liệu này mô tả kế hoạch và thiết kế chi tiết để bổ sung các năng lực sau vào phần mềm **RS232 GNSS Analyzer**:

1. Phân tích quan hệ giữa **góc ngẩng vệ tinh (Elevation)** và **cường độ tín hiệu C/N₀**.
2. Chuẩn hóa cách đánh giá **Signal Quality** bằng C/N₀ có xét elevation.
3. Bổ sung chẩn đoán nguyên nhân khi **Static Stability thấp**.
4. Tách rõ các chế độ test:
   - Conducted RF Test
   - Radiated Open-Sky Test
   - Radiated In-Vehicle Test
   - A/B Chassis Test
5. Bổ sung rule chẩn đoán cho:
   - anten/RF path yếu
   - multipath/NLOS
   - poor satellite geometry
   - nhiễu RF/jamming
   - ảnh hưởng chassis/enclosure
   - static test không hợp lệ
   - lỗi serial/parser/timestamp
6. Đồng bộ threshold giữa `ScoringEngine` và `DiagnosisEngine`.
7. Giữ Core Logic độc lập Qt, chỉ dùng Qt ở Presentation/UI Layer.

Mục tiêu cuối cùng là biến phần mềm từ công cụ đọc/log NMEA thành công cụ **System Test/QC GNSS** có khả năng phân biệt tương đối giữa:

- lỗi module/RF input path
- lỗi anten/cáp/nguồn anten active
- lỗi layout/matching RF
- ảnh hưởng vỏ/chassis
- multipath/NLOS
- môi trường test không phù hợp
- lỗi serial/parser

---

## 2. Nguyên tắc thiết kế chính

### 2.1. Elevation-C/N₀ không phải một score độc lập

Logic giữa **góc ngẩng** và **C/N₀** không nên tạo thành một nhóm điểm ngang hàng với 4 nhóm chính.

4 nhóm chính vẫn là:

1. Chất lượng tín hiệu — `SignalQualityScore`
2. Độ chính xác định vị — `PositionAccuracyScore`
3. Độ ổn định Fix — `FixStabilityScore`
4. Độ ổn định tĩnh — `StaticStabilityScore`

Elevation-C/N₀ nên được dùng như sau:

| Nhóm | Vai trò của Elevation-C/N₀ |
|---|---|
| Signal Quality | Thành phần trực tiếp để đánh giá anten/RF path theo elevation bin |
| Position Accuracy | Evidence để giải thích accuracy thấp do tín hiệu yếu, multipath hoặc geometry |
| Fix Stability | Evidence để giải thích fix loss, 2D/3D transition, thiếu vệ tinh usable |
| Static Stability | Evidence để giải thích CEP95, drift, speed ảo, position jump |

### 2.2. Tách Symptom và Root Cause

Diagnosis Engine phải tách rõ:

```text
Symptom:
  Điều chắc chắn quan sát được từ số liệu.

Root Cause:
  Nguyên nhân nghi ngờ, suy luận từ nhiều bằng chứng.
```

Ví dụ:

```text
Symptom:
  Static Stability Score = 63/100, thấp hơn ngưỡng warning.

Root Cause candidates:
  - multipath/NLOS
  - anten/RF path yếu
  - poor geometry
  - chassis-coupled noise
  - thiết bị không thật sự đứng yên
  - serial/parser issue
  - unknown cause
```

Không được để báo cáo Diagnosis trống khi một sub-score đã thấp.

### 2.3. Đồng bộ Scoring và Diagnosis

Không dùng hai bộ threshold rời rạc cho scoring và diagnosis.

Sai:

```text
ScoringEngine:
  CEP95 > 2 m bắt đầu trừ điểm mạnh.

DiagnosisEngine:
  CEP95 > 8 m mới cảnh báo.
```

Đúng:

```text
ScoringEngine và DiagnosisEngine dùng chung StaticStabilityProfile.
ScoringEngine xuất ScoreBreakdown.
DiagnosisEngine dùng ScoreBreakdown làm evidence.
```

### 2.4. Core Logic không phụ thuộc Qt

Các module Core không dùng `QString`, `QStringList`, `QVariant`.

Core dùng:

```cpp
std::string
std::vector
std::optional
std::chrono
enum class
struct thuần C++
```

Qt chỉ dùng ở:

```text
UI Layer
QAbstractTableModel
MainWindow
Widget
Chart/Skyplot
File dialog
Signal/slot adapter
```

---

## 3. Các chế độ test cần bổ sung

### 3.1. Radiated Open-Sky Test

Mục tiêu:

- Đánh giá toàn hệ thống GNSS:
  - module
  - layout RF
  - cáp
  - đầu nối
  - nguồn anten active
  - anten
  - vỏ thiết bị
  - môi trường open-sky

Các chỉ số chính:

- C/N₀ theo elevation bin.
- C/N₀ theo azimuth sector.
- High-elevation C/N₀.
- C/N₀ residual so với expected curve.
- Used satellite count.
- Good satellite count.
- HDOP/PDOP.
- hAcc/EPE nếu có.
- pseudorange residual nếu có.
- CEP95, max drift, RMS jitter.
- Fix stability.

Diagnosis phù hợp:

```text
SYSTEM_RF_PATH_WEAK
ANTENNA_OR_RF_PATH_WEAK
LOW_ELEVATION_MULTIPATH_OR_NLOS
DIRECTIONAL_BLOCKAGE_OR_PATTERN_DISTORTION
POOR_SATELLITE_GEOMETRY
```

### 3.2. Radiated In-Vehicle Test

Mục tiêu:

- Đánh giá hiệu năng thực tế khi thiết bị lắp trên xe:
  - dưới taplo
  - gần kính lái
  - gần kính có phim cách nhiệt
  - gần chassis/vỏ kim loại

Ngưỡng phải mềm hơn Open-Sky QC.

Diagnosis cần cẩn trọng:

```text
Không Fail thiết bị chỉ vì low-elevation C/N₀ thấp.
Không kết luận module lỗi nếu chưa có conducted test.
Ưu tiên báo environment/installation suspected.
```

### 3.3. A/B Chassis Test

Mục tiêu:

- So sánh thiết bị khi:
  - vỏ không chạm chassis
  - vỏ chạm chassis

Các chỉ số so sánh:

- Median C/N₀ toàn bộ.
- High-elevation C/N₀.
- C/N₀ residual theo elevation bin.
- RF/jamming status.
- CEP95.
- Max drift.
- Fix loss count.
- Position jump count.
- prRes nếu có.

Nếu case vỏ chạm chassis xấu rõ rệt, chẩn đoán:

```text
CHASSIS_COUPLED_NOISE_OR_PATTERN_DISTORTION
```

---

## 4. Bổ sung Data Model

### 4.1. TestContext

```cpp
namespace gnss {

enum class TestType {
    RadiatedOpenSky,
    RadiatedInVehicle,
    RadiatedAbChassis,
    Unknown
};

enum class EnvironmentType {
    OpenSky,
    UrbanCanyon,
    InVehicle,
    UnderDashboard,
    LabConducted,
    Unknown
};

enum class AntennaType {
    PassivePatch,
    ActivePatch,
    ActiveExternal,
    EmbeddedPcb,
    Unknown
};

struct TestContext {
    TestType test_type = TestType::Unknown;
    EnvironmentType environment = EnvironmentType::Unknown;
    AntennaType antenna_type = AntennaType::Unknown;

    std::string antenna_mount;
    std::string module_profile;
    std::string gnss_constellation_mode;

    bool static_test_enabled = false;
    bool external_motion_evidence_available = false;
    bool external_motion_detected = false;

    bool chassis_touching = false;
    bool has_reference_device = false;
    std::string reference_device_id;
};

}
```

### 4.2. SatelliteSignal

```cpp
namespace gnss {

struct SatelliteId {
    int gnss_id = -1;
    int sv_id = -1;
    std::string constellation;
    std::string signal_type;
};

struct SatelliteSignal {
    SatelliteId id;

    double cno_dbhz = 0.0;
    double elevation_deg = -1.0;
    double azimuth_deg = -1.0;

    bool tracked = false;
    bool used_in_fix = false;
    bool healthy = true;

    std::optional<double> pseudorange_residual_m;
    std::optional<double> carrier_phase_residual_m;
    std::optional<double> doppler_residual_hz;

    std::chrono::system_clock::time_point timestamp;
};

}
```

### 4.3. ElevationBinSummary

```cpp
namespace gnss {

struct ElevationBinSummary {
    double elevation_min_deg = 0.0;
    double elevation_max_deg = 0.0;

    int tracked_count = 0;
    int used_count = 0;
    int good_cno_count = 0;

    double avg_cno_dbhz = 0.0;
    double median_cno_dbhz = 0.0;
    double p10_cno_dbhz = 0.0;
    double p90_cno_dbhz = 0.0;

    double expected_median_cno_dbhz = 0.0;
    double median_cno_residual_db = 0.0;

    std::optional<double> avg_pr_residual_m;
    std::optional<double> median_pr_residual_m;

    bool use_for_qc = false;
};

}
```

### 4.4. AzimuthSectorSummary

```cpp
namespace gnss {

struct AzimuthSectorSummary {
    double azimuth_min_deg = 0.0;
    double azimuth_max_deg = 0.0;

    int tracked_count = 0;
    int used_count = 0;

    double median_cno_dbhz = 0.0;
    double median_cno_residual_db = 0.0;

    std::optional<double> median_pr_residual_m;
};

}
```

---

## 5. Elevation-C/N₀ Analysis

### 5.1. Ý nghĩa

Elevation-C/N₀ Analysis trả lời các câu hỏi:

```text
Ở cùng điều kiện góc ngẩng, tín hiệu có yếu bất thường không?
Tín hiệu high-elevation có đạt kỳ vọng không?
Low-elevation có bị multipath/prRes cao không?
Có hướng azimuth nào bị che hoặc pattern bị lõm không?
```

### 5.2. Elevation bin đề xuất

```json
{
  "elevation_bins": [
    { "min_deg": 0,  "max_deg": 10, "use_for_qc": false },
    { "min_deg": 10, "max_deg": 20, "use_for_qc": false },
    { "min_deg": 20, "max_deg": 40, "use_for_qc": true },
    { "min_deg": 40, "max_deg": 60, "use_for_qc": true },
    { "min_deg": 60, "max_deg": 90, "use_for_qc": true }
  ]
}
```

### 5.3. Expected C/N₀ Curve

Ban đầu dùng đường kỳ vọng cấu hình được. Sau này hiệu chỉnh bằng Golden Device.

```json
{
  "elevation_cno_model": {
    "open_sky_qc": {
      "bins": [
        { "elevation_min": 0,  "elevation_max": 10, "expected_median_cno": 25, "use_for_qc": false },
        { "elevation_min": 10, "elevation_max": 20, "expected_median_cno": 30, "use_for_qc": false },
        { "elevation_min": 20, "elevation_max": 40, "expected_median_cno": 36, "use_for_qc": true },
        { "elevation_min": 40, "elevation_max": 60, "expected_median_cno": 41, "use_for_qc": true },
        { "elevation_min": 60, "elevation_max": 90, "expected_median_cno": 45, "use_for_qc": true }
      ]
    },
    "field_vehicle": {
      "bins": [
        { "elevation_min": 0,  "elevation_max": 10, "expected_median_cno": 20, "use_for_qc": false },
        { "elevation_min": 10, "elevation_max": 20, "expected_median_cno": 25, "use_for_qc": false },
        { "elevation_min": 20, "elevation_max": 40, "expected_median_cno": 31, "use_for_qc": true },
        { "elevation_min": 40, "elevation_max": 60, "expected_median_cno": 36, "use_for_qc": true },
        { "elevation_min": 60, "elevation_max": 90, "expected_median_cno": 40, "use_for_qc": true }
      ]
    }
  }
}
```

### 5.4. C/N₀ Residual

```text
CnoResidual = MeasuredMedianCno - ExpectedMedianCno(elevation_bin)
```

Ví dụ:

```text
Elevation bin 60–90°
Expected median C/N₀ = 45 dB-Hz
Measured median C/N₀ = 37 dB-Hz
Residual = -8 dB
```

Ý nghĩa:

```text
Residual âm lớn ở high-elevation:
  nghi anten/RF path yếu, anten đặt sai hướng, nguồn anten active kém, cáp suy hao, matching/layout RF có vấn đề.

Residual âm chủ yếu ở low-elevation:
  nghi che khuất, multipath, axial ratio/pattern thấp góc kém, môi trường lắp đặt.
```

### 5.5. High-Elevation C/N₀ Metric

```cpp
struct HighElevationSignalMetric {
    double min_elevation_deg = 60.0;
    int sample_count = 0;
    int used_count = 0;

    double median_cno_dbhz = 0.0;
    double avg_cno_dbhz = 0.0;
    double p10_cno_dbhz = 0.0;
    double p90_cno_dbhz = 0.0;

    double expected_median_cno_dbhz = 45.0;
    double residual_db = 0.0;
};
```

### 5.6. Azimuth-Elevation Analysis

Bổ sung phân tích theo azimuth sector:

```text
0–45°
45–90°
90–135°
135–180°
180–225°
225–270°
270–315°
315–360°
```

Dùng để phát hiện:

```text
- một hướng bị che bởi vỏ/taplo/chassis
- anten pattern bị méo
- dây/cáp/vỏ kim loại ảnh hưởng một phía
```

---

## 6. C/N₀ Scoring sau khi bổ sung Elevation-Aware Logic

### 6.1. Score tổng C/N₀ đã chốt

```text
CnoScore = 0.65 × ScoreCore + 0.35 × ScoreAvailability - PenaltyTemporal
```

Trong đó:

```text
ScoreCore:
  Top 4 vệ tinh used-in-fix có C/N₀ cao nhất.
  Ánh xạ AvgTop4 bằng piecewise linear.

ScoreAvailability:
  Đếm vệ tinh used-in-fix có C/N₀ >= 30 dB-Hz.

PenaltyTemporal:
  Phạt vệ tinh used-in-fix có C/N₀ < 20 dB-Hz nếu tồn tại liên tục >=3 epoch hoặc >=20% window.
```

### 6.2. Bổ sung Elevation-Aware C/N₀ vào Signal Quality

Không thay thế CnoScore. Bổ sung thêm `ElevationCnoScore` trong `SignalQualityScore`.

```text
SignalQualityScore =
    0.70 × CnoScore
  + 0.30 × ElevationCnoScore
```

Có thể cấu hình trọng số.

### 6.3. Tính ElevationCnoScore

```text
ElevationCnoScore = average score của các elevation bin có use_for_qc = true
```

Điểm mỗi bin:

```text
bin_residual = measured_median_cno - expected_median_cno

residual >= 0 dB     => 100 điểm
-3 dB <= residual < 0 => 85–100 điểm
-6 dB <= residual < -3 => 60–85 điểm
-10 dB <= residual < -6 => 30–60 điểm
residual < -10 dB    => 0–30 điểm
```

Pseudo-code:

```cpp
double residualToScore(double residual_db) {
    if (residual_db >= 0.0) return 100.0;
    if (residual_db >= -3.0) return interpolate(residual_db, -3.0, 0.0, 85.0, 100.0);
    if (residual_db >= -6.0) return interpolate(residual_db, -6.0, -3.0, 60.0, 85.0);
    if (residual_db >= -10.0) return interpolate(residual_db, -10.0, -6.0, 30.0, 60.0);
    return std::max(0.0, 30.0 + residual_db * 3.0);
}
```

---

## 7. Static Stability Diagnosis bổ sung

### 7.1. Rule bắt buộc

```text
IF StaticStabilityScore < warning_threshold
THEN add STATIC_STABILITY_LOW
```

Không được báo “No issue found” khi static score thấp.

### 7.2. ScoreBreakdown bắt buộc

`ScoringEngine` phải xuất breakdown:

```cpp
namespace gnss {

struct StabilityScoreBreakdown {
    double score_total = 100.0;

    double cep95_m = 0.0;
    double cep95_penalty = 0.0;

    double max_drift_m = 0.0;
    double max_drift_penalty = 0.0;

    double rms_jitter_m = 0.0;
    double rms_jitter_penalty = 0.0;

    double avg_static_speed_kmh = 0.0;
    double avg_static_speed_penalty = 0.0;

    double max_static_speed_kmh = 0.0;
    double max_static_speed_penalty = 0.0;

    int position_jump_count = 0;
    double position_jump_penalty = 0.0;

    std::vector<std::string> penalty_reasons;
};

}
```

### 7.3. Static Stability Config dùng chung

```json
{
  "static_stability": {
    "profile": "open_sky_qc",
    "profiles": {
      "open_sky_qc": {
        "score_warning_below": 75,
        "score_poor_below": 60,
        "score_critical_below": 40,
        "cep95": {
          "ideal_m": 2.0,
          "warning_m": 3.0,
          "poor_m": 5.0,
          "critical_m": 10.0,
          "penalty_per_meter_after_ideal": 10.0
        },
        "max_drift": {
          "warning_m": 8.0,
          "poor_m": 15.0,
          "critical_m": 30.0
        },
        "static_speed": {
          "warning_kmh": 0.5,
          "poor_kmh": 2.0,
          "critical_kmh": 5.0
        }
      },
      "field_vehicle": {
        "score_warning_below": 75,
        "score_poor_below": 60,
        "score_critical_below": 40,
        "cep95": {
          "ideal_m": 5.0,
          "warning_m": 8.0,
          "poor_m": 15.0,
          "critical_m": 30.0,
          "penalty_per_meter_after_ideal": 4.0
        },
        "max_drift": {
          "warning_m": 15.0,
          "poor_m": 30.0,
          "critical_m": 50.0
        },
        "static_speed": {
          "warning_kmh": 1.0,
          "poor_kmh": 3.0,
          "critical_kmh": 8.0
        }
      }
    }
  }
}
```

### 7.4. Guard Clause: Invalid Static Test

Không được kết luận `INVALID_STATIC_TEST` chỉ vì GNSS speed cao.

Chỉ đánh dấu invalid nếu có bằng chứng độc lập:

```text
- IMU báo di chuyển
- vehicle speed pulse
- wheel speed
- operator flag
- external reference
```

Rule:

```text
IF static_test_enabled
AND external_motion_evidence_available = true
AND external_motion_detected = true
THEN result = INVALID_STATIC_TEST
```

Khi đó:

```text
Static Stability Score = N/A hoặc excluded khỏi Overall Score.
Không chẩn đoán lỗi GNSS.
Báo bối cảnh test không hợp lệ.
```

Nếu chỉ có GNSS speed cao:

```text
Không invalid.
Báo STATIC_SPEED_ANOMALY.
Giữ trong Static Stability Diagnosis.
```

---

## 8. Diagnosis Engine bổ sung

### 8.1. Diagnosis Code

```cpp
namespace gnss {

enum class DiagnosisCode {
    NONE,

    DATA_QUALITY_INVALID,
    INVALID_STATIC_TEST,

    STATIC_STABILITY_LOW,
    STATIC_SPEED_ANOMALY,
    POSITION_JUMP_DETECTED,

    WEAK_GNSS_SIGNAL,
    SYSTEM_RF_PATH_WEAK,
    ANTENNA_OR_RF_PATH_WEAK,
    MODULE_OR_RF_INPUT_PATH_WEAK,

    HIGH_ELEVATION_SIGNAL_WEAK,
    HIGH_ELEVATION_BELOW_QC_EXPECTATION,
    LOW_ELEVATION_MULTIPATH_OR_NLOS,
    DIRECTIONAL_BLOCKAGE_OR_PATTERN_DISTORTION,

    POOR_SATELLITE_GEOMETRY,
    RF_INTERFERENCE_OR_JAMMING,
    CHASSIS_COUPLED_NOISE_OR_PATTERN_DISTORTION,

    SERIAL_OR_PARSER_ISSUE,
    STATIC_STABILITY_LOW_UNKNOWN_CAUSE
};

enum class Severity {
    Info,
    Warning,
    Poor,
    Critical
};

struct DiagnosisFinding {
    DiagnosisCode code;
    Severity severity;
    double confidence = 0.0;

    std::string title;
    std::string description;
    std::vector<std::string> evidence;
    std::string impact;
    std::string recommended_action;
};

}
```

### 8.2. Rule tổng quát

```text
1. Kiểm tra data quality.
2. Kiểm tra invalid static test bằng external evidence.
3. Thêm symptom findings.
4. Thêm root cause findings.
5. Nếu có symptom nhưng không có root cause, thêm UNKNOWN_CAUSE.
6. Sắp xếp findings theo severity và confidence.
```

### 8.3. Rule: Data Quality Invalid

```text
IF SerialQualityScore < 80
OR parser_error_rate cao
OR insufficient_samples
OR NMEA epoch alignment lỗi
THEN add DATA_QUALITY_INVALID
```

Impact:

```text
Kết quả chấm điểm có thể không đáng tin.
```

Recommended Action:

```text
Kiểm tra baudrate, RS232 converter, checksum, parser, timestamp alignment.
```

### 8.4. Rule: Static Stability Low

```text
IF StaticStabilityScore < profile.score_warning_below
THEN add STATIC_STABILITY_LOW
```

Evidence lấy từ `StabilityScoreBreakdown`:

```text
- CEP95 = ... m, penalty = ... điểm
- Max drift = ... m, penalty = ... điểm
- RMS jitter = ... m, penalty = ... điểm
- Static speed max = ... km/h, penalty = ... điểm
```

### 8.5. Rule: Weak GNSS Signal

```text
IF StaticStabilityScore < threshold
AND SignalQualityScore < 70
AND CnoScore < 70
AND GoodSatelliteCount thấp
THEN add WEAK_GNSS_SIGNAL
```

### 8.6. Rule: System RF Path Weak

```text
IF test_type = radiated_open_sky
AND high_elevation_median_cno thấp
AND cno_residual high-elevation âm lớn
AND nhiều constellation/signal cùng yếu
THEN add SYSTEM_RF_PATH_WEAK
```

Recommended Action:

```text
- kiểm tra anten
- kiểm tra cáp/đầu nối RF
- kiểm tra nguồn active antenna
- kiểm tra matching RF
- kiểm tra layout RF
- so sánh Golden Device
- nếu cần, chạy conducted RF test
```

### 8.7. Rule: Module/RF Input Path Weak

Chỉ dùng cho Conducted RF Test.

```text
IF test_type = conducted_rf
AND DUT_CNO thấp hơn GoldenDevice_CNO > 3 dB-Hz
THEN add MODULE_OR_RF_INPUT_PATH_WEAK warning

IF chênh lệch > 6 dB-Hz
THEN severity = Poor/Critical
```

Không dùng rule này cho outdoor radiated test.

### 8.8. Rule: High Elevation Signal Weak

```text
IF test_type = radiated_open_sky
AND median C/N₀ elevation >= 60° < 40 dB-Hz
THEN add HIGH_ELEVATION_SIGNAL_WEAK
```

QC nghiêm:

```text
IF median C/N₀ elevation >= 60° < 45 dB-Hz
THEN add HIGH_ELEVATION_BELOW_QC_EXPECTATION
```

Chỉ tăng confidence cao khi:

```text
- môi trường open-sky xác nhận
- đủ sample
- Golden Device cùng vị trí đạt tốt
```

### 8.9. Rule: Low Elevation Multipath/NLOS

```text
IF high-elevation C/N₀ good
AND low-elevation prRes high
AND position jump hoặc CEP95 cao
THEN add LOW_ELEVATION_MULTIPATH_OR_NLOS
```

Giải thích:

```text
Tín hiệu góc cao tốt nhưng vị trí vẫn dao động.
Low-elevation có prRes cao, nghi phản xạ/NLOS hoặc axial ratio/pattern ở góc thấp kém.
```

### 8.10. Rule: Directional Blockage / Pattern Distortion

```text
IF một azimuth sector có C/N₀ residual âm rõ rệt
AND hiện tượng lặp lại qua nhiều vệ tinh/elevation
THEN add DIRECTIONAL_BLOCKAGE_OR_PATTERN_DISTORTION
```

### 8.11. Rule: Poor Satellite Geometry

```text
IF AccuracyScore thấp
AND CnoScore khá
AND HDOP > threshold OR PDOP > threshold
THEN add POOR_SATELLITE_GEOMETRY
```

### 8.12. Rule: RF Interference / Jamming

```text
IF RF warning/jamming/noise abnormal
AND C/N₀ dao động/tụt theo window
THEN add RF_INTERFERENCE_OR_JAMMING
```

### 8.13. Rule: Chassis Coupled Noise

```text
IF test_type = radiated_ab_chassis
AND chassis_touching case xấu hơn baseline rõ rệt
THEN add CHASSIS_COUPLED_NOISE_OR_PATTERN_DISTORTION
```

Evidence:

```text
- C/N₀ residual giảm ... dB
- CEP95 tăng ... m
- fix loss tăng
- RF warning xuất hiện
- high-elevation C/N₀ giảm
```

### 8.14. Rule: Unknown Cause

```text
IF StaticStabilityScore thấp
AND không root cause nào đủ confidence
THEN add STATIC_STABILITY_LOW_UNKNOWN_CAUSE
```

Recommended Action:

```text
- test lại open-sky 5 phút
- bật proprietary message để lấy hAcc/EPE/prRes/RF status
- so sánh Golden Device
- kiểm tra raw log và serial quality
```

---

## 9. UI cần bổ sung

### 9.1. Test Context Panel

Các trường:

```text
Test Type:
  Radiated Open-Sky
  Radiated In-Vehicle
  A/B Chassis

Environment:
  Open Sky
  Urban Canyon
  In Vehicle
  Under Dashboard

Antenna Type:
  Active External
  Active Patch
  Passive Patch
  Embedded PCB

Static Test:
  On/Off

External Motion Evidence:
  None
  IMU
  Vehicle Speed
  Operator Flag

Chassis State:
  Not touching
  Touching chassis
```

### 9.2. Elevation-C/N₀ Table

```text
Elevation Bin | Tracked | Used | Good >=30 | Median C/N₀ | Expected | Residual | prRes | QC
0–10°         | ...     | ...  | ...       | ...          | ...      | ...      | ...   | ignored
10–20°        | ...     | ...  | ...       | ...          | ...      | ...      | ...   | reference
20–40°        | ...     | ...  | ...       | ...          | ...      | ...      | ...   | used
40–60°        | ...     | ...  | ...       | ...          | ...      | ...      | ...   | used
60–90°        | ...     | ...  | ...       | ...          | ...      | ...      | ...   | used
```

### 9.3. Skyplot

Hiển thị:

```text
- vệ tinh theo azimuth/elevation
- màu theo C/N₀
- viền/marker used-in-fix
- marker prRes cao
- marker unhealthy hoặc not used
```

### 9.4. Diagnosis Panel

Tách thành 2 vùng:

```text
Observed Symptoms
Suspected Root Causes
```

Ví dụ:

```text
[Warning] Static Stability Low
Score: 63/100
Evidence:
- CEP95 = 4.385 m, penalty = 23.85
- Static speed max = 2.4 km/h

[Suspected] Low Elevation Multipath/NLOS
Confidence: 72%
Evidence:
- High-elevation C/N₀ good
- Low-elevation prRes high
- Position jump count = 3
```

### 9.5. A/B Compare View

Cho phép so sánh hai session:

```text
Baseline: enclosure not touching chassis
Compare : enclosure touching chassis
```

Hiển thị delta:

```text
Δ C/N₀ high elevation
Δ C/N₀ residual
Δ CEP95
Δ max drift
Δ fix loss count
Δ RF warning count
```

---

## 10. Logging bổ sung

### 10.1. Raw Log

Bổ sung các trường:

```text
elevation_deg
azimuth_deg
cno_dbhz
used_in_fix
tracked
constellation
signal_type
pseudorange_residual_m
rf_status
antenna_status
```

### 10.2. Elevation Summary Log

File:

```text
logs/YYYY-MM-DD/elevation/YYYYMMDD_HHMMSS_IMEI.elevation.csv
```

Cột:

```text
session_id
window_index
bin_min_deg
bin_max_deg
tracked_count
used_count
good_cno_count
avg_cno_dbhz
median_cno_dbhz
expected_cno_dbhz
median_cno_residual_db
avg_pr_residual_m
median_pr_residual_m
use_for_qc
```

### 10.3. Azimuth Summary Log

File:

```text
logs/YYYY-MM-DD/azimuth/YYYYMMDD_HHMMSS_IMEI.azimuth.csv
```

Cột:

```text
session_id
window_index
sector_min_deg
sector_max_deg
tracked_count
used_count
median_cno_dbhz
median_cno_residual_db
median_pr_residual_m
```

### 10.4. Diagnosis Log

File:

```text
logs/YYYY-MM-DD/diagnosis/YYYYMMDD_HHMMSS_IMEI.diagnosis.json
```

Nội dung:

```json
{
  "findings": [
    {
      "code": "STATIC_STABILITY_LOW",
      "severity": "Warning",
      "confidence": 1.0,
      "title": "Static position stability is low",
      "evidence": [
        "Static Stability Score = 63/100",
        "CEP95 = 4.385 m, penalty = 23.85"
      ],
      "recommended_action": "Run open-sky test and compare with golden device."
    }
  ]
}
```

---

## 11. Module/Class cần bổ sung

### 11.1. Core modules

```text
src/core/model/TestContext.h
src/core/model/SatelliteSignal.h
src/core/model/ElevationBinSummary.h
src/core/model/AzimuthSectorSummary.h
src/core/model/DiagnosisFinding.h

src/core/analysis/ElevationCnoAnalyzer.h/.cpp
src/core/analysis/AzimuthCnoAnalyzer.h/.cpp
src/core/analysis/StaticStabilityAnalyzer.h/.cpp

src/core/scoring/CnoScoreCalculator.h/.cpp
src/core/scoring/ElevationCnoScoreCalculator.h/.cpp
src/core/scoring/StaticStabilityScorer.h/.cpp
src/core/scoring/SignalQualityScorer.h/.cpp

src/core/diagnosis/DiagnosisEngine.h/.cpp
src/core/diagnosis/StaticStabilityDiagnosisRule.h/.cpp
src/core/diagnosis/ElevationCnoDiagnosisRule.h/.cpp
src/core/diagnosis/RfPathDiagnosisRule.h/.cpp
src/core/diagnosis/ChassisDiagnosisRule.h/.cpp
src/core/diagnosis/DataQualityDiagnosisRule.h/.cpp
```

### 11.2. Qt UI adapters

```text
src/ui/models/ElevationBinTableModel.h/.cpp
src/ui/models/AzimuthSectorTableModel.h/.cpp
src/ui/models/DiagnosisFindingModel.h/.cpp

src/ui/widgets/TestContextPanel.h/.cpp
src/ui/widgets/ElevationCnoPanel.h/.cpp
src/ui/widgets/SkyplotWidget.h/.cpp
src/ui/widgets/DiagnosisPanel.h/.cpp
src/ui/widgets/AbComparePanel.h/.cpp
```

---

## 12. Processing Flow

### 12.1. Runtime flow

```text
Serial RX
  ↓
Protocol Parser
  ↓
Epoch Builder
  ↓
Satellite Signal Store
  ↓
Realtime Analyzer
  ├── C/N₀ Core Analysis
  ├── Elevation-C/N₀ Analysis
  ├── Azimuth-C/N₀ Analysis
  ├── Accuracy Analysis
  ├── Fix Stability Analysis
  └── Static Stability Analysis
  ↓
Scoring Engine
  ├── Signal Quality Score
  ├── Position Accuracy Score
  ├── Fix Stability Score
  └── Static Stability Score
  ↓
Diagnosis Engine
  ├── Symptom Findings
  └── Root Cause Findings
  ↓
UI + Logs
```

### 12.2. Diagnosis flow

```text
1. Validate data quality.
2. Check invalid static test guard.
3. Generate symptom findings:
   - signal low
   - accuracy low
   - fix unstable
   - static stability low
4. Generate root cause findings:
   - weak signal
   - system RF weak
   - multipath/NLOS
   - poor geometry
   - RF interference
   - chassis effect
   - serial/parser issue
5. If symptom exists but root cause unknown:
   - add UNKNOWN_CAUSE.
6. Sort by severity and confidence.
```

---

## 13. Thuật toán mẫu

### 13.1. ElevationCnoAnalyzer

```cpp
std::vector<ElevationBinSummary> ElevationCnoAnalyzer::analyze(
    const std::vector<SatelliteSignal>& signals,
    const ElevationCnoConfig& config
) {
    std::vector<ElevationBinSummary> result;

    for (const auto& bin_cfg : config.bins) {
        std::vector<SatelliteSignal> bin_signals;

        for (const auto& sig : signals) {
            if (sig.elevation_deg >= bin_cfg.min_deg &&
                sig.elevation_deg < bin_cfg.max_deg &&
                sig.tracked) {
                bin_signals.push_back(sig);
            }
        }

        ElevationBinSummary summary;
        summary.elevation_min_deg = bin_cfg.min_deg;
        summary.elevation_max_deg = bin_cfg.max_deg;
        summary.use_for_qc = bin_cfg.use_for_qc;
        summary.expected_median_cno_dbhz = bin_cfg.expected_median_cno;

        summary.tracked_count = static_cast<int>(bin_signals.size());
        summary.used_count = countUsed(bin_signals);
        summary.good_cno_count = countCnoGe(bin_signals, config.good_cno_threshold);
        summary.median_cno_dbhz = medianCno(bin_signals);
        summary.avg_cno_dbhz = avgCno(bin_signals);
        summary.median_cno_residual_db =
            summary.median_cno_dbhz - summary.expected_median_cno_dbhz;

        result.push_back(summary);
    }

    return result;
}
```

### 13.2. ElevationCnoScoreCalculator

```cpp
double ElevationCnoScoreCalculator::calculate(
    const std::vector<ElevationBinSummary>& bins
) {
    double weighted_sum = 0.0;
    double weight_sum = 0.0;

    for (const auto& bin : bins) {
        if (!bin.use_for_qc) {
            continue;
        }

        if (bin.tracked_count < 2) {
            continue;
        }

        double score = residualToScore(bin.median_cno_residual_db);
        double weight = bin.tracked_count;

        weighted_sum += score * weight;
        weight_sum += weight;
    }

    if (weight_sum <= 0.0) {
        return 0.0;
    }

    return weighted_sum / weight_sum;
}
```

### 13.3. DiagnosisEngine

```cpp
std::vector<DiagnosisFinding> DiagnosisEngine::evaluate(
    const TestSummary& summary,
    const DiagnosisConfig& config
) {
    std::vector<DiagnosisFinding> findings;

    evaluateDataQuality(summary, config, findings);

    if (isInvalidStaticTest(summary)) {
        findings.push_back(makeInvalidStaticTestFinding(summary));
        return findings;
    }

    evaluateSymptoms(summary, config, findings);
    evaluateWeakSignal(summary, config, findings);
    evaluateSystemRfPath(summary, config, findings);
    evaluateElevationMultipath(summary, config, findings);
    evaluatePoorGeometry(summary, config, findings);
    evaluateRfInterference(summary, config, findings);
    evaluateChassisEffect(summary, config, findings);
    evaluateSerialParserIssue(summary, config, findings);
    evaluateUnknownCause(summary, config, findings);

    sortFindings(findings);
    return findings;
}
```

---

## 14. Kế hoạch triển khai theo giai đoạn

### Giai đoạn 1 — Data model và config

Mục tiêu:

- Bổ sung `TestContext`.
- Bổ sung `SatelliteSignal` đầy đủ elevation/azimuth/C/N₀/used/prRes.
- Bổ sung config cho elevation bins, expected C/N₀ curve, static stability profile.

Deliverables:

```text
TestContext model
ElevationCnoConfig
StaticStabilityConfig
DiagnosisConfig
JSON loader
Unit test config parsing
```

### Giai đoạn 2 — Elevation-C/N₀ Analyzer

Mục tiêu:

- Tính summary theo elevation bin.
- Tính C/N₀ residual.
- Tính high-elevation metric.
- Tính azimuth sector summary.

Deliverables:

```text
ElevationCnoAnalyzer
AzimuthCnoAnalyzer
ElevationBinSummary log
AzimuthSectorSummary log
Unit test với dữ liệu giả lập
```

### Giai đoạn 3 — Scoring Engine update

Mục tiêu:

- Giữ `CnoScore` đã chốt.
- Bổ sung `ElevationCnoScore`.
- Cập nhật `SignalQualityScore`.
- Bổ sung `StabilityScoreBreakdown`.

Deliverables:

```text
CnoScoreCalculator
ElevationCnoScoreCalculator
SignalQualityScorer
StaticStabilityScorer breakdown
Unit test các case biên
```

### Giai đoạn 4 — Diagnosis Engine update

Mục tiêu:

- Thêm Symptom/Root Cause findings.
- Thêm rule stability thấp.
- Thêm rule elevation-C/N₀.
- Thêm rule test mode.
- Thêm rule chassis A/B.

Deliverables:

```text
DiagnosisFinding model std::string
DiagnosisEngine
Diagnosis rules
Diagnosis JSON output
Unit test rule matching
```

### Giai đoạn 5 — UI update

Mục tiêu:

- Thêm Test Context Panel.
- Thêm Elevation-C/N₀ table.
- Thêm Skyplot.
- Thêm Diagnosis Panel 2 lớp.
- Thêm A/B Compare View.

Deliverables:

```text
TestContextPanel
ElevationCnoPanel
SkyplotWidget
DiagnosisPanel
AbComparePanel
```

### Giai đoạn 6 — Logging và báo cáo

Mục tiêu:

- Log elevation summary.
- Log azimuth summary.
- Log diagnosis findings.
- Bổ sung vào summary JSON/CSV.

Deliverables:

```text
.elevation.csv
.azimuth.csv
.diagnosis.json
summary.json updated
```

### Giai đoạn 7 — Hiệu chỉnh bằng dữ liệu thực tế

Mục tiêu:

- Thu dữ liệu Golden Device.
- Thu dữ liệu thiết bị lỗi.
- Thu test open-sky.
- Thu test in-vehicle.
- Thu A/B chassis.
- Hiệu chỉnh expected C/N₀ curve và threshold.

Deliverables:

```text
Golden baseline config
Open-sky QC profile
Field vehicle profile
A/B chassis threshold
Pass/Fail criteria v1.0
```

---

## 15. Test cases cần có

### 15.1. Elevation-C/N₀ test cases

```text
Case 1:
  High-elevation C/N₀ tốt, low-elevation yếu.
  Expected: SignalQuality không fail nặng, báo low-elevation multipath/obstruction possible.

Case 2:
  High-elevation C/N₀ thấp trên nhiều vệ tinh.
  Expected: SYSTEM_RF_PATH_WEAK.

Case 3:
  Một azimuth sector yếu rõ rệt.
  Expected: DIRECTIONAL_BLOCKAGE_OR_PATTERN_DISTORTION.

Case 4:
  C/N₀ tốt nhưng prRes cao và CEP95 cao.
  Expected: MULTIPATH_OR_NLOS.
```

### 15.2. Static stability test cases

```text
Case 1:
  StaticStabilityScore = 63, CEP95 penalty cao.
  Expected: STATIC_STABILITY_LOW có evidence.

Case 2:
  Static score thấp nhưng không root cause rõ.
  Expected: STATIC_STABILITY_LOW_UNKNOWN_CAUSE.

Case 3:
  GNSS speed cao nhưng không có external motion evidence.
  Expected: STATIC_SPEED_ANOMALY, không INVALID_STATIC_TEST.

Case 4:
  IMU/vehicle speed xác nhận di chuyển.
  Expected: INVALID_STATIC_TEST, static score excluded.
```

### 15.3. Test mode cases

```text
Case 1:
  Conducted RF test, DUT thấp hơn Golden 5 dB.
  Expected: MODULE_OR_RF_INPUT_PATH_WEAK.

Case 2:
  Radiated open-sky, high-elevation C/N₀ thấp.
  Expected: SYSTEM_RF_PATH_WEAK, không kết luận module-only.

Case 3:
  A/B chassis, case touching xấu hơn rõ.
  Expected: CHASSIS_COUPLED_NOISE_OR_PATTERN_DISTORTION.
```

---

## 16. Tiêu chí hoàn thành

Tính năng được xem là hoàn thành khi:

1. Phần mềm hiển thị được bảng Elevation-C/N₀ theo bin.
2. Phần mềm tính được `ElevationCnoScore`.
3. `SignalQualityScore` có xét elevation-aware logic.
4. Static Stability thấp luôn có Diagnosis finding.
5. Diagnosis hiển thị được Symptom và Root Cause riêng.
6. Core Logic không phụ thuộc Qt.
7. Conducted/Radiated/In-Vehicle/A-B Chassis test mode được phân biệt.
8. Không kết luận module lỗi từ outdoor radiated test nếu chưa có conducted test.
9. Log có elevation summary, azimuth summary và diagnosis JSON.
10. Unit test bao phủ các case chính.

---

## 17. Kết luận thiết kế

Các phần bổ sung này giúp phần mềm đánh giá GNSS theo đúng bản chất hệ thống:

```text
C/N₀ tuyệt đối:
  cho biết tín hiệu mạnh/yếu.

Elevation-C/N₀:
  cho biết tín hiệu mạnh/yếu có hợp lý theo vị trí vệ tinh hay không.

prRes + CEP95 + position jump:
  cho biết tín hiệu có sạch và nghiệm vị trí có ổn định không.

Test Mode:
  ngăn phần mềm kết luận sai giữa module, anten, vỏ/chassis và môi trường.

Diagnosis Engine:
  biến điểm số thành thông tin kỹ thuật có thể hành động được.
```

Phần quan trọng nhất cần chốt trong mã nguồn:

```text
Elevation-C/N₀ ảnh hưởng trực tiếp đến Signal Quality.
Accuracy/Fix/Static Stability dùng Elevation-C/N₀ như evidence để chẩn đoán nguyên nhân.
Conducted test mới được dùng để đánh giá riêng module/RF input path.
Radiated test chỉ đánh giá toàn hệ thống GNSS.
Static Stability thấp bắt buộc phải có diagnosis, không được silent failure.
```
