# Kế hoạch phát triển phần mềm đọc RS232 và phân tích chất lượng GPS/GNSS

## 1. Mục tiêu phần mềm

Phần mềm dùng để kết nối với thiết bị ngoại vi qua cổng **RS232**, gửi lệnh đọc thông tin thiết bị, gửi lệnh kích hoạt bản tin NMEA/proprietary GNSS, thu dữ liệu GNSS trong một khoảng thời gian cấu hình được, phân tích chất lượng tín hiệu GPS/GNSS, đánh giá độ ổn định định vị, hiển thị kết quả realtime và lưu log phục vụ kiểm thử sản xuất, kiểm tra lỗi phần cứng hoặc đánh giá anten/GPS.

Phần mềm cần hỗ trợ:

```text
- Đọc thông tin thiết bị: IMEI, loại thiết bị.
- Chọn loại module GNSS: NMEA only / u-blox / Quectel / Auto detect.
- Gửi lệnh kích hoạt NMEA.
- Gửi lệnh kích hoạt bản tin proprietary nếu chọn u-blox hoặc Quectel.
- Chỉ áp dụng cấu hình proprietary tạm thời cho lần test hiện tại.
- Thu dữ liệu liên tục trong 1 phút, 2 phút hoặc 5 phút.
- Mặc định thời gian test là 2 phút.
- Phân tích realtime chất lượng GPS/GNSS.
- Hiển thị chất lượng đường truyền RS232 trên giao diện.
- Tính điểm thành phần và Overall Score.
- Cho phép cấu hình trọng số chấm điểm.
- Lưu Raw log và Summary log theo ngày.
- Đưa ra đánh giá nguyên nhân nghi ngờ khi GPS kém hoặc không ổn định.
```

---

## 2. Phạm vi chức năng chính

### 2.1. Kết nối RS232

Phần mềm cho phép người dùng chọn:

```text
COM Port
Baudrate
Data bits
Parity
Stop bits
Flow control
```

Mặc định đề xuất:

```text
Baudrate   : 115200
Data bits  : 8
Parity     : None
Stop bits  : 1
Flow       : None
```

Sau khi kết nối thành công, phần mềm hiển thị trạng thái:

```text
RS232 Connected / Disconnected
RX byte count
TX byte count
Valid message count
Invalid checksum count
Parser error count
Timeout count
Message gap count
```

Nếu có thể lấy từ driver hoặc API serial, bổ sung:

```text
Framing error count
Parity error count
Overrun error count
Break condition count
```

---

### 2.2. Đọc thông tin thiết bị

Sau khi mở cổng RS232, phần mềm gửi lệnh đọc thông tin thiết bị.

Thiết bị trả về một lần các thông tin:

```text
IMEI
Device Type
Firmware thiết bị nếu có
Hardware version nếu có
```

Thông tin này được hiển thị trên giao diện và lưu vào Summary log.

Ví dụ:

```text
IMEI        : 867123456789012
Device Type : VCS-GPS-4G
FW Version  : 1.2.8
HW Version  : Rev.B
```

---

### 2.3. Nhận dạng module GNSS

Phần mềm cần có cơ chế nhận dạng module GNSS.

Các chế độ lựa chọn:

```text
1. Auto detect
2. NMEA only
3. u-blox
4. Quectel
```

#### Auto detect

Phần mềm thử nhận dạng bằng:

```text
- Boot message nếu module có xuất ra.
- NMEA talker ID.
- Lệnh truy vấn version/module.
- Phản hồi từ UBX-MON-VER nếu nghi u-blox.
- Phản hồi từ PQTM/PAIR/PMTK nếu nghi Quectel.
```

Nếu không xác định được, phần mềm chuyển về chế độ:

```text
NMEA only
```

và cảnh báo:

```text
Không nhận dạng được module GNSS. Phần mềm sẽ chỉ phân tích NMEA chuẩn.
```

#### u-blox

Nếu chọn u-blox, phần mềm đọc thêm:

```text
UBX-MON-VER
UBX-NAV-PVT
UBX-NAV-SAT
UBX-NAV-SIG
UBX-NAV-STATUS
UBX-MON-RF
UBX-MON-IO
UBX-MON-MSGPP nếu hỗ trợ
```

#### Quectel

Nếu chọn Quectel, phần mềm đọc thêm bản tin proprietary theo profile module cụ thể:

```text
PQTM / PAIR / PMTK / PQ tùy dòng module
EPE / accuracy estimate nếu hỗ trợ
GNSS status nếu hỗ trợ
RF / jamming / antenna status nếu hỗ trợ
```

Không hard-code một bộ lệnh Quectel duy nhất cho tất cả module. Cần có file profile riêng theo model/family.

---

## 3. Cấu hình thời gian test

Phần mềm cho phép người dùng chọn thời gian test:

```text
1 phút
2 phút
5 phút
```

Giá trị mặc định:

```text
2 phút
```

Cấu hình:

```yaml
test_config:
  duration_seconds: 120      # 60 | 120 | 300
  default_duration_seconds: 120
  window_seconds: 30
```

Số pha phân tích theo từng thời gian test:

```text
1 phút  -> 2 window, mỗi window 30 giây
2 phút  -> 4 window, mỗi window 30 giây
5 phút  -> 10 window, mỗi window 30 giây
```

Mục đích của phân tích theo pha 30 giây là phát hiện lỗi ngắn hạn:

```text
- C/N0 tụt trong 1 pha.
- Mất fix trong 1 pha.
- Jamming warning xuất hiện ngắn hạn.
- RS232 checksum error tăng bất thường.
- Vị trí nhảy mạnh trong một khoảng ngắn.
```

---

## 4. Quy trình hoạt động tổng thể

```text
1. Người dùng mở phần mềm.
2. Chọn COM port và thông số RS232.
3. Chọn thời gian test: 1 phút / 2 phút / 5 phút.
4. Chọn GNSS module profile:
   - Auto detect
   - NMEA only
   - u-blox
   - Quectel
5. Nhấn Connect.
6. Phần mềm mở cổng RS232.
7. Gửi lệnh đọc thông tin thiết bị.
8. Nhận IMEI và loại thiết bị.
9. Nhận dạng module GNSS, firmware, protocol version.
10. Gửi lệnh kích hoạt NMEA.
11. Nếu chọn u-blox hoặc Quectel:
    - Gửi lệnh kích hoạt proprietary message.
    - Chỉ Apply temporary for this test only.
12. Bắt đầu test.
13. Thu dữ liệu liên tục.
14. Parse dữ liệu realtime.
15. Cập nhật giao diện realtime.
16. Mỗi 30 giây tạo một window summary.
17. Hết thời gian test:
    - Dừng thu test.
    - Tính điểm thành phần.
    - Tính Overall Score.
    - Đánh giá nguyên nhân nghi ngờ.
    - Ghi Raw log.
    - Ghi Summary log.
    - Ghi Window log.
    - Ghi Event log.
18. Khôi phục/tắt bản tin proprietary nếu cần.
19. Hiển thị kết quả cuối cùng.
```

---

## 5. Các nhóm dữ liệu cần phân tích

## 5.1. Dữ liệu NMEA chuẩn

Các bản tin chính:

```text
GGA
GSA
GSV
RMC
VTG
GST nếu có
```

### GGA

Lấy:

```text
UTC time
Latitude
Longitude
Fix quality
Number of satellites
HDOP
Altitude
```

Dùng để đánh giá:

```text
Có fix hay không
Số vệ tinh đang dùng
HDOP
Độ ổn định cao độ
```

### GSA

Lấy:

```text
Fix mode: no fix / 2D / 3D
PRN/SV used in solution
PDOP
HDOP
VDOP
```

Dùng để đánh giá:

```text
Độ tốt hình học vệ tinh
Trạng thái 2D/3D fix
Vệ tinh nào được dùng trong nghiệm định vị
```

### GSV

Lấy theo từng vệ tinh:

```text
GNSS system
Satellite ID
Elevation
Azimuth
C/N0 hoặc SNR
```

Dùng để đánh giá:

```text
Cường độ tín hiệu
Số vệ tinh nhìn thấy
Số vệ tinh có C/N0 tốt
Phân bố vệ tinh trên bầu trời
```

### RMC

Lấy:

```text
UTC date/time
Status valid/invalid
Latitude
Longitude
Speed over ground
Course over ground
```

Dùng để đánh giá:

```text
Trạng thái định vị
Tốc độ khi đứng yên
Độ nhảy vị trí
Timestamp GNSS
```

### VTG

Lấy:

```text
Course
Speed knots
Speed km/h
```

Dùng để kiểm tra:

```text
Tốc độ khi thiết bị đứng yên
Độ ổn định hướng khi di chuyển
```

---

## 5.2. Dữ liệu proprietary u-blox

Nếu chọn u-blox, phần mềm cần hỗ trợ parse các nhóm sau nếu module trả về.

### UBX-MON-VER

Lấy:

```text
Module name
Firmware version
Protocol version
Supported GNSS
Extension strings
Antenna supervisor capability nếu có
```

### UBX-NAV-PVT

Lấy:

```text
Fix type
Fix valid flags
numSV
Latitude
Longitude
Height
hAcc
vAcc
Ground speed
sAcc
Heading
headAcc
pDOP
```

Dùng để đánh giá accuracy estimate thay vì chỉ dùng HDOP.

### UBX-NAV-SAT

Lấy theo vệ tinh:

```text
gnssId
svId
C/N0
Elevation
Azimuth
Pseudorange residual
Satellite used flag
Signal quality indicator
Health flag
```

### UBX-NAV-SIG

Lấy theo từng tín hiệu:

```text
gnssId
svId
sigId
freqId
C/N0
Pseudorange residual
Signal quality indicator
Correction source
Ionospheric model
prUsed
crUsed
doUsed
```

Dữ liệu này giúp đánh giá:

```text
C/N0 theo từng vệ tinh
C/N0 theo từng tín hiệu
C/N0 theo từng hệ GNSS
Tín hiệu nào thực sự được dùng trong nghiệm định vị
```

### UBX-NAV-STATUS

Lấy:

```text
gpsFix
fixOk
diffSoln
wknSet
towSet
timeToFirstFix
uptime
```

Dùng để đánh giá:

```text
Fix validity
Fix stability
TTFF
Reacquisition sau mất fix
```

### UBX-MON-RF

Lấy:

```text
RF block
Jamming state
Antenna status
Antenna power
Noise per ms
```

Dùng để đánh giá:

```text
Nhiễu RF
Jamming
Anten open/short
Bất thường nguồn active antenna
```

### UBX-MON-IO / UBX-MON-MSGPP

Lấy:

```text
RX bytes
TX bytes
Parity errors
Framing errors
Overrun errors
Break conditions
Parsed messages
Skipped bytes
Message processing counter
```

Dùng để đánh giá chất lượng đường truyền serial và parser.

---

## 5.3. Dữ liệu proprietary Quectel

Nếu chọn Quectel, phần mềm cần dùng profile theo đúng model module.

Các nhóm dữ liệu cần ưu tiên nếu module hỗ trợ:

```text
Module information
Firmware version
Protocol version
Accuracy estimate / EPE
GNSS status
Satellite/signal status
RF/jamming status
Antenna status nếu có
```

Với Quectel, cần thiết kế file profile dạng:

```yaml
quectel_profiles:
  LC76G:
    protocol_family: "PAIR/PQTM"
    enable_messages:
      - message_name: "EPE"
        command: "..."
      - message_name: "GNSS_STATUS"
        command: "..."
  LG290P:
    protocol_family: "PQTM"
    enable_messages:
      - message_name: "PQTMEPE"
        command: "..."
```

Nếu chưa có profile chính xác, phần mềm chỉ bật NMEA và cảnh báo:

```text
Chưa có profile proprietary chính xác cho module Quectel này.
Phần mềm sẽ chỉ dùng NMEA để tránh gửi sai lệnh cấu hình.
```

---

## 6. Kích hoạt proprietary message ở chế độ temporary only

Yêu cầu bắt buộc:

```text
Không ghi cấu hình vĩnh viễn vào flash/NVM.
Không thay đổi baudrate vĩnh viễn.
Không thay đổi cấu hình hoạt động lâu dài của module GNSS.
Chỉ kích hoạt bản tin cần dùng trong thời gian test.
Sau test, khôi phục/tắt bản tin test nếu có thể.
```

### 6.1. Với u-blox

Nguyên tắc:

```text
Chỉ cấu hình RAM layer.
Không ghi BBR.
Không ghi Flash.
Không gửi save config.
```

Ví dụ logic:

```text
Set output rate UBX-NAV-PVT -> RAM only
Set output rate UBX-NAV-SAT -> RAM only
Set output rate UBX-NAV-SIG -> RAM only
Set output rate UBX-MON-RF  -> RAM only
```

Sau khi test:

```text
Khôi phục rate cũ nếu đã đọc được trước đó.
Hoặc tắt các bản tin test nếu profile yêu cầu.
```

### 6.2. Với Quectel

Nguyên tắc:

```text
Chỉ dùng lệnh cấu hình tạm thời nếu protocol hỗ trợ.
Không gửi lệnh save.
Không ghi NVM.
Không đổi baudrate vĩnh viễn.
```

Nếu không chắc một lệnh có ghi NVM hay không:

```text
Không gửi lệnh đó.
Hiển thị cảnh báo cho người dùng.
Chỉ dùng NMEA chuẩn.
```

---

## 7. Phân tích realtime

Trong quá trình test, phần mềm cần cập nhật realtime các nhóm thông tin sau.

### 7.1. Trạng thái định vị

```text
Fix status: No Fix / 2D / 3D / DR / GNSS+DR
Fix valid: Yes / No
Latitude
Longitude
Speed
Heading
Altitude
Used satellites
Visible satellites
HDOP
PDOP
hAcc / EPE_2D nếu có
vAcc / EPE_3D nếu có
```

### 7.2. Chất lượng tín hiệu

```text
Average C/N0 of used satellites
Median C/N0 of used satellites
Max C/N0
Min C/N0
C/N0 standard deviation
Satellites C/N0 >= 20
Satellites C/N0 >= 30
Satellites C/N0 >= 35
Satellites C/N0 >= 40
C/N0 by constellation
C/N0 by signal
```

### 7.3. Độ chính xác

```text
HDOP
PDOP
VDOP
hAcc
vAcc
EPE_2D
EPE_3D
sAcc
headAcc
Pseudorange residual
```

### 7.4. Độ ổn định fix

```text
3D fix ratio
2D fix ratio
No fix ratio
Fix loss count
Longest outage
Total no-fix duration
TTFF
Reacquisition time
Fix mode transition count
```

### 7.5. RF / antenna

```text
Jamming state
RF warning count
RF critical count
Antenna status
Antenna power
Noise per ms
Antenna open event count
Antenna short event count
```

### 7.6. RS232 link quality

```text
RX bytes
TX bytes
Valid NMEA count
Invalid checksum count
Valid proprietary count
Invalid proprietary count
Unknown message count
Parser error count
Message gap count
Timeout count
Framing error count
Parity error count
Overrun error count
Serial quality score
```

---

## 8. Phân tích theo window 30 giây

Mỗi 30 giây, phần mềm tạo một bản ghi window summary.

Với test 1 phút:

```text
Window 1: 0–30s
Window 2: 30–60s
```

Với test 2 phút:

```text
Window 1: 0–30s
Window 2: 30–60s
Window 3: 60–90s
Window 4: 90–120s
```

Với test 5 phút:

```text
Window 1 : 0–30s
Window 2 : 30–60s
...
Window 10: 270–300s
```

Mỗi window cần tính:

```text
Average C/N0 used
Median C/N0 used
Average used satellites
Average visible satellites
Average HDOP
Average PDOP
Average hAcc / EPE_2D
Average pseudorange residual
3D fix ratio
No fix duration
RF warning count
RF critical count
Serial checksum error count
Message gap count
Position drift
Window score
```

Mục đích:

```text
- So sánh chất lượng GPS theo từng pha.
- Phát hiện lỗi ngắn hạn.
- Phát hiện thời điểm tín hiệu tụt.
- Phát hiện thời điểm mất fix.
- Phát hiện tương quan giữa RF warning, C/N0 tụt và mất fix.
```

---

## 9. Phân tích độ ổn định khi thiết bị đứng yên

Thêm tùy chọn:

```text
Static position test: On / Off
```

Nếu bật, phần mềm giả định thiết bị không di chuyển trong thời gian test.

Các chỉ số cần tính:

```text
Mean latitude
Mean longitude
CEP50
CEP95
RMS horizontal jitter
Max horizontal drift
Average speed while static
Max speed while static
Heading variation while static
Position jump count
```

Đánh giá:

```text
CEP95 nhỏ, tốc độ gần 0:
  Vị trí ổn định.

CEP95 lớn, tốc độ nhảy dù thiết bị đứng yên:
  Định vị không ổn định.

C/N0 tốt nhưng vị trí nhảy:
  Nghi multipath hoặc tín hiệu phản xạ.

C/N0 thấp và vị trí nhảy:
  Nghi anten kém, che khuất hoặc nhiễu RF.

RF warning xuất hiện cùng lúc vị trí nhảy:
  Nghi nhiễu RF hoặc ảnh hưởng từ chassis/enclosure.
```

---

## 10. Thuật toán chấm điểm

Không dùng một điểm tổng duy nhất ngay từ đầu. Phần mềm cần tính các điểm thành phần.

### 10.1. Các điểm thành phần

```text
Signal Score
Accuracy Score
Fix Score
Stability Score
RF Health Score
Serial Quality Score
Overall Score
```

### 10.2. Signal Score

Dựa trên:

```text
Average C/N0 used
Median C/N0 used
Number of used satellites
Number of satellites C/N0 >= 30
Constellation diversity
C/N0 stability
```

### 10.3. Accuracy Score

Dựa trên:

```text
hAcc / EPE_2D
vAcc / EPE_3D
HDOP
PDOP
Pseudorange residual
Speed accuracy
Heading accuracy
```

### 10.4. Fix Score

Dựa trên:

```text
3D fix ratio
Fix valid ratio
No fix ratio
Fix loss count
Longest outage
TTFF nếu có
Reacquisition time
```

### 10.5. Stability Score

Dựa trên:

```text
CEP50
CEP95
RMS jitter
Max drift
Static speed error
Window score variation
```

### 10.6. RF Health Score

Dựa trên:

```text
Jamming state
RF warning count
RF critical count
Antenna status
Antenna power
Noise per ms
```

### 10.7. Serial Quality Score

Dựa trên:

```text
Checksum error rate
Parser error rate
Framing error rate
Parity error rate
Overrun error rate
Message gap rate
Timeout rate
```

---

## 11. Cấu hình trọng số Overall Score

Phần mềm cần có file cấu hình cho phép điều chỉnh tỉ trọng.

Ví dụ:

```yaml
score_config:
  normalize_weights: true

  overall_weights:
    signal_score: 0.25
    accuracy_score: 0.25
    fix_score: 0.20
    stability_score: 0.15
    rf_health_score: 0.10
    serial_quality_score: 0.05

  signal_score_weights:
    avg_cno_used: 0.35
    median_cno_used: 0.20
    used_satellite_count: 0.20
    constellation_diversity: 0.10
    cno_stability: 0.15

  accuracy_score_weights:
    hacc_or_epe2d: 0.40
    pdop_hdop: 0.25
    pseudorange_residual: 0.25
    speed_accuracy: 0.10

  fix_score_weights:
    fix_3d_ratio: 0.35
    fix_valid_ratio: 0.25
    fix_loss_count: 0.20
    longest_outage: 0.20

  stability_score_weights:
    cep95_static: 0.30
    max_drift_static: 0.20
    static_speed_error: 0.20
    cno_variation: 0.15
    window_score_variation: 0.15

  rf_health_score_weights:
    jamming_state: 0.35
    antenna_status: 0.30
    noise_per_ms: 0.25
    rf_event_count: 0.10

  serial_quality_score_weights:
    checksum_error_rate: 0.30
    framing_error_rate: 0.25
    parity_error_rate: 0.15
    overrun_error_rate: 0.15
    message_gap_rate: 0.15
```

Nếu tổng trọng số không bằng 1.0, phần mềm tự normalize và hiển thị cảnh báo:

```text
Score weights were normalized automatically.
```

---

## 12. Phân loại kết quả

Đề xuất phân loại:

```text
90–100 : Excellent
80–89  : Good
70–79  : Fair
50–69  : Poor
< 50   : Fail
```

Ngoài điểm tổng, bắt buộc hiển thị điểm thành phần để tránh kết luận sai.

Ví dụ:

```text
Overall Score        : 82 / 100 - Good
Signal Score         : 76 / 100
Accuracy Score       : 88 / 100
Fix Score            : 96 / 100
Stability Score      : 79 / 100
RF Health Score      : 70 / 100
Serial Quality Score : 99 / 100
```

Trường hợp trên không nên kết luận GPS hoàn toàn tốt, vì Signal Score và RF Health Score thấp hơn các nhóm khác.

---

## 13. Đánh giá nguyên nhân nghi ngờ

Phần mềm cần có module Diagnosis Engine.

Kết quả diagnosis gồm:

```text
Suspected Cause
Confidence
Evidence
Recommended Action
```

### 13.1. Anten yếu hoặc nguồn active antenna kém

Điều kiện gợi ý:

```text
Average C/N0 used thấp
Số vệ tinh used ít
hAcc/EPE xấu
Không có serial error đáng kể
Không có RF jamming critical
```

Kết luận:

```text
Nghi anten yếu, cáp anten suy hao, vị trí anten kém hoặc nguồn cấp active antenna không ổn định.
```

### 13.2. Nhiễu RF hoặc ảnh hưởng chassis/enclosure

Điều kiện gợi ý:

```text
C/N0 tụt theo từng pha
Jamming state warning/critical
Noise per ms tăng
Fix loss xuất hiện cùng thời điểm RF warning
Chỉ xảy ra khi vỏ chạm chassis
```

Kết luận:

```text
Nghi nhiễu RF/common-mode từ chassis hoặc enclosure ảnh hưởng tới GNSS front-end.
```

### 13.3. Multipath hoặc phản xạ tín hiệu

Điều kiện gợi ý:

```text
C/N0 không thấp
Số vệ tinh nhìn thấy đủ
Pseudorange residual cao
hAcc/EPE xấu
Vị trí đứng yên bị trôi mạnh
```

Kết luận:

```text
Nghi multipath hoặc tín hiệu phản xạ.
```

### 13.4. Lỗi đường truyền RS232

Điều kiện gợi ý:

```text
Checksum error cao
Parser error cao
Framing/parity/overrun error cao
Message gap bất thường
Dữ liệu GNSS không tương quan với lỗi RF
```

Kết luận:

```text
Nghi lỗi đường truyền RS232, converter, dây kết nối, baudrate hoặc parser.
```

### 13.5. Môi trường che khuất

Điều kiện gợi ý:

```text
Số vệ tinh visible ít
C/N0 thấp đồng đều
Elevation vệ tinh thấp
Không có RF warning
Không có serial error
```

Kết luận:

```text
Nghi môi trường test bị che khuất, không đủ open-sky.
```

---

## 14. Giao diện người dùng

Giao diện nên chia thành các vùng chính.

### 14.1. Connection Panel

Hiển thị:

```text
COM port
Baudrate
Connect / Disconnect
RX bytes
TX bytes
RS232 status
Serial quality score
```

### 14.2. Test Configuration Panel

Cho chọn:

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

Không cho người dùng chọn ghi vĩnh viễn ở phiên bản đầu để tránh rủi ro.

### 14.3. Device Information Panel

Hiển thị:

```text
IMEI
Device Type
Device Firmware
GNSS Vendor
GNSS Module
GNSS Firmware
GNSS Protocol Version
Supported Constellations
Supported Signals
```

### 14.4. Live GNSS Panel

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
hAcc / EPE_2D
vAcc / EPE_3D
```

### 14.5. Signal Panel

Hiển thị:

```text
C/N0 average
C/N0 median
C/N0 max
C/N0 min
C/N0 by GNSS system
C/N0 by signal
Satellite table
Used/not used status
```

Bảng vệ tinh:

```text
GNSS | SV ID | Signal | C/N0 | Elevation | Azimuth | Used | prRes | Quality
```

### 14.6. RF / Antenna Panel

Hiển thị:

```text
Jamming state
Noise per ms
Antenna status
Antenna power
RF warning count
RF critical count
```

### 14.7. RS232 Link Quality Panel

Hiển thị:

```text
Valid NMEA
Invalid checksum
Valid UBX/PQTM/PAIR/PMTK
Invalid proprietary checksum
Parser errors
Message gaps
Timeouts
Framing errors
Parity errors
Overrun errors
Serial quality score
```

### 14.8. Window Analysis Panel

Hiển thị bảng 30 giây:

```text
Window | C/N0 | Used SV | hAcc/EPE | HDOP | Fix Ratio | RF | Serial | Score
```

### 14.9. Diagnosis Panel

Hiển thị:

```text
Overall result
Suspected cause
Confidence
Evidence
Recommended action
```

### 14.10. Log Panel

Hiển thị:

```text
Raw log path
Summary log path
Window log path
Event log path
Export CSV
Export JSON
```

---

## 15. Cấu trúc log

Log lưu theo ngày.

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

---

## 16. Raw log

Raw log lưu toàn bộ dữ liệu thô RX/TX.

Trường dữ liệu:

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

Ví dụ:

```csv
pc_time,direction,protocol,message,raw_ascii,raw_hex,checksum_status,parser_status
2026-07-07T09:00:01.120+07:00,RX,NMEA,GNGGA,"$GNGGA,...*hh","",OK,OK
2026-07-07T09:00:01.135+07:00,RX,UBX,NAV-PVT,"","B5620107...",OK,OK
2026-07-07T09:00:01.200+07:00,TX,UBX,CFG-VALSET,"","B562068A...",OK,SENT
```

---

## 17. Summary log

Summary log lưu kết quả cuối cùng.

Ví dụ:

```json
{
  "device": {
    "imei": "867123456789012",
    "device_type": "VCS-GPS-4G",
    "device_firmware": "1.2.8"
  },
  "gnss": {
    "vendor": "u-blox",
    "module": "unknown",
    "firmware_version": "...",
    "protocol_version": "...",
    "profile": "ublox",
    "proprietary_apply_mode": "temporary_only"
  },
  "test": {
    "start_time": "2026-07-07T09:00:00+07:00",
    "duration_seconds": 120,
    "window_seconds": 30,
    "static_position_test": true
  },
  "signal": {
    "avg_cno_used": 38.5,
    "median_cno_used": 39.0,
    "max_cno": 48.0,
    "min_cno": 18.0,
    "avg_used_satellites": 14.2,
    "avg_visible_satellites": 23.6
  },
  "accuracy": {
    "avg_hacc_m": 1.4,
    "p95_hacc_m": 2.8,
    "avg_hdop": 0.85,
    "avg_pdop": 1.35,
    "avg_abs_prres_m": 0.7
  },
  "fix": {
    "fix_3d_ratio": 0.987,
    "fix_loss_count": 2,
    "longest_outage_s": 2.4,
    "total_no_fix_duration_s": 3.1
  },
  "static_stability": {
    "cep50_m": 0.8,
    "cep95_m": 2.4,
    "rms_jitter_m": 0.9,
    "max_drift_m": 3.6,
    "avg_static_speed_kmh": 0.2,
    "max_static_speed_kmh": 1.1
  },
  "rf": {
    "jamming_warning_count": 0,
    "jamming_critical_count": 0,
    "antenna_status": "OK",
    "max_noise_per_ms": null
  },
  "serial": {
    "rx_bytes": 2456322,
    "valid_nmea_count": 18420,
    "checksum_error_count": 3,
    "parser_error_count": 0,
    "message_gap_count": 1,
    "framing_error_count": 0,
    "parity_error_count": 0,
    "overrun_error_count": 0
  },
  "score": {
    "signal_score": 91,
    "accuracy_score": 88,
    "fix_score": 96,
    "stability_score": 90,
    "rf_health_score": 100,
    "serial_quality_score": 99,
    "overall_score": 92,
    "result": "Excellent"
  },
  "diagnosis": {
    "suspected_cause": "None",
    "confidence": 0.92,
    "evidence": [],
    "recommended_action": "No action required"
  }
}
```

---

## 18. Window log

Window log lưu từng block 30 giây.

Ví dụ:

```csv
window_index,start_s,end_s,avg_cno_used,used_sv,visible_sv,avg_hacc_m,avg_hdop,fix_3d_ratio,rf_warning,serial_errors,window_score
1,0,30,38.5,15,24,1.2,0.8,1.0,0,0,94
2,30,60,37.9,14,23,1.5,0.9,1.0,0,1,92
3,60,90,31.2,10,21,4.8,1.8,0.92,1,0,72
4,90,120,39.1,15,24,1.3,0.8,1.0,0,0,94
```

---

## 19. Event log

Event log lưu các sự kiện bất thường.

Ví dụ:

```csv
time,event_type,severity,message
2026-07-07T09:01:04.100+07:00,FIX_LOST,WARNING,"GNSS fix lost for 1.2 seconds"
2026-07-07T09:01:05.300+07:00,FIX_RECOVERED,INFO,"3D fix recovered"
2026-07-07T09:01:12.000+07:00,RF_WARNING,WARNING,"Jamming warning detected"
2026-07-07T09:01:30.500+07:00,SERIAL_CHECKSUM_ERROR,WARNING,"Invalid NMEA checksum"
```

---

## 20. Các module phần mềm

### 20.1. UI Module

Nhiệm vụ:

```text
Hiển thị giao diện người dùng.
Cho chọn COM port, baudrate, thời gian test, GNSS profile.
Hiển thị dữ liệu realtime.
Hiển thị kết quả phân tích.
Hiển thị cảnh báo.
Hiển thị đường dẫn log.
```

Thành phần:

```text
Connection View
Test Config View
Device Info View
Live GNSS View
Signal View
RF/Antenna View
RS232 Quality View
Window Analysis View
Diagnosis View
Log View
```

---

### 20.2. Serial Communication Module

Nhiệm vụ:

```text
Mở/đóng cổng RS232.
Đọc dữ liệu liên tục.
Gửi lệnh xuống thiết bị.
Quản lý timeout.
Đếm RX/TX bytes.
Ghi nhận lỗi đường truyền nếu có.
Đẩy dữ liệu raw sang Parser Module và Logger Module.
```

---

### 20.3. Device Command Module

Nhiệm vụ:

```text
Gửi lệnh đọc thông tin thiết bị.
Parse phản hồi chứa IMEI và loại thiết bị.
Quản lý lệnh kích hoạt NMEA.
Quản lý lệnh kích hoạt proprietary theo profile.
Đảm bảo proprietary command chỉ temporary only.
```

---

### 20.4. GNSS Profile Manager

Nhiệm vụ:

```text
Quản lý profile NMEA only / u-blox / Quectel / Auto detect.
Load profile từ file cấu hình.
Chọn danh sách bản tin cần bật.
Chọn parser tương ứng.
Kiểm tra lệnh nào an toàn để gửi.
Không gửi lệnh có nguy cơ ghi vĩnh viễn nếu chưa xác định rõ.
```

---

### 20.5. Protocol Parser Module

Nhiệm vụ:

```text
Parse NMEA.
Parse UBX.
Parse PQTM/PAIR/PMTK/PQ nếu có profile.
Kiểm tra checksum.
Phát hiện message không hợp lệ.
Chuẩn hóa dữ liệu về common data model.
```

Parser con:

```text
NMEA Parser
UBX Parser
Quectel Proprietary Parser
Raw Binary Parser
Unknown Message Handler
```

---

### 20.6. GNSS Data Model Module

Nhiệm vụ:

```text
Lưu trạng thái GNSS mới nhất.
Lưu dữ liệu vệ tinh.
Lưu dữ liệu tín hiệu.
Lưu fix status.
Lưu accuracy estimate.
Lưu RF status.
Lưu serial statistics.
```

Các object chính:

```text
DeviceInfo
GnssModuleInfo
GnssFixState
SatelliteInfo
SignalInfo
AccuracyInfo
RfStatus
SerialStatus
WindowSummary
TestSummary
DiagnosisResult
```

---

### 20.7. Realtime Analysis Module

Nhiệm vụ:

```text
Tính toán realtime các chỉ số GNSS.
Cập nhật used satellites.
Tính C/N0 average/median/stddev.
Tính hAcc/EPE.
Tính fix ratio.
Tính serial quality.
Tính RF health.
Phát hiện event bất thường.
```

---

### 20.8. Window Analysis Module

Nhiệm vụ:

```text
Chia dữ liệu thành các window 30 giây.
Tính summary từng window.
Tính window score.
So sánh biến động giữa các window.
Phát hiện pha bị lỗi.
```

---

### 20.9. Static Stability Module

Nhiệm vụ:

```text
Tính CEP50.
Tính CEP95.
Tính RMS jitter.
Tính max drift.
Tính static speed error.
Phát hiện position jump.
```

Module này chỉ chạy đầy đủ khi bật:

```text
Static position test = On
```

---

### 20.10. Scoring Engine

Nhiệm vụ:

```text
Load score_config.
Tính Signal Score.
Tính Accuracy Score.
Tính Fix Score.
Tính Stability Score.
Tính RF Health Score.
Tính Serial Quality Score.
Normalize trọng số nếu cần.
Tính Overall Score.
Phân loại Excellent / Good / Fair / Poor / Fail.
```

---

### 20.11. Diagnosis Engine

Nhiệm vụ:

```text
Phân tích nguyên nhân nghi ngờ.
Tìm tương quan giữa C/N0, fix loss, RF warning, prRes, serial error.
Xuất suspected cause.
Xuất confidence.
Xuất evidence.
Xuất recommended action.
```

---

### 20.12. Logging Module

Nhiệm vụ:

```text
Tạo thư mục log theo ngày.
Ghi Raw log.
Ghi Summary log.
Ghi Window log.
Ghi Event log.
Đảm bảo log có timestamp chính xác.
Đảm bảo không mất dữ liệu raw khi parser lỗi.
```

---

### 20.13. Configuration Module

Nhiệm vụ:

```text
Quản lý cấu hình phần mềm.
Quản lý cấu hình thời gian test.
Quản lý score weights.
Quản lý profile module.
Quản lý thư mục log.
Quản lý ngưỡng đánh giá.
```

File cấu hình chính:

```yaml
app_config:
  default_baudrate: 115200
  default_test_duration_seconds: 120
  allowed_test_durations_seconds: [60, 120, 300]
  window_seconds: 30
  default_gnss_profile: "auto"
  static_position_test_default: true
  log_root: "logs"
  proprietary_apply_mode: "temporary_only"
```

---

## 21. Ngưỡng đánh giá đề xuất ban đầu

Các ngưỡng này nên cho phép chỉnh trong config.

```yaml
thresholds:
  cno:
    excellent_avg_used: 38
    good_avg_used: 33
    fair_avg_used: 28
    poor_avg_used: 22

  used_satellites:
    excellent: 12
    good: 9
    fair: 6
    poor: 4

  hdop:
    excellent: 1.0
    good: 1.5
    fair: 2.5
    poor: 5.0

  hacc_m:
    excellent: 2.0
    good: 5.0
    fair: 10.0
    poor: 20.0

  fix:
    excellent_3d_ratio: 0.98
    good_3d_ratio: 0.95
    fair_3d_ratio: 0.90
    poor_3d_ratio: 0.80

  serial:
    max_good_checksum_error_rate: 0.001
    max_fair_checksum_error_rate: 0.01
```

Lưu ý: các ngưỡng này là giá trị khởi tạo để thử nghiệm. Sau khi có dữ liệu thực tế từ thiết bị chuẩn và thiết bị lỗi, cần hiệu chỉnh lại.

---

## 22. Yêu cầu an toàn khi phân tích

Phần mềm không được kết luận cứng khi thiếu dữ liệu.

Ví dụ:

```text
Nếu không có hAcc/EPE:
  Không tính Accuracy Score dựa trên hAcc.
  Dùng HDOP/PDOP thay thế.
  Ghi chú: Accuracy estimate unavailable.

Nếu không có UBX-MON-RF hoặc Quectel jamming status:
  Không kết luận chắc chắn không có nhiễu RF.
  Chỉ ghi: RF interference data unavailable.

Nếu không có prRes:
  Không kết luận chắc chắn không có multipath.
  Chỉ ghi: Pseudorange residual unavailable.

Nếu serial checksum error cao:
  Giảm độ tin cậy của toàn bộ kết quả GNSS.
```

---

## 23. Kết quả cuối cùng trên giao diện

Sau khi test xong, phần mềm hiển thị:

```text
Test Result
-----------
IMEI                : 867123456789012
Device Type         : VCS-GPS-4G
GNSS Module         : u-blox / Quectel / Unknown
Firmware            : ...
Protocol            : ...
Test Duration       : 120 s
Static Test         : Yes

Overall Score       : 92 / 100
Result              : Excellent

Signal Score        : 91
Accuracy Score      : 88
Fix Score           : 96
Stability Score     : 90
RF Health Score     : 100
Serial Quality      : 99

Diagnosis
---------
Suspected Cause     : None
Confidence          : 92 %
Recommended Action  : No action required

Logs
----
Raw Log             : logs/2026-07-07/raw/...
Summary Log         : logs/2026-07-07/summary/...
Window Log          : logs/2026-07-07/windows/...
Event Log           : logs/2026-07-07/events/...
```

---

## 24. Thứ tự phát triển đề xuất

### Giai đoạn 1: Core RS232 + NMEA

```text
- Kết nối RS232.
- Gửi lệnh đọc IMEI/device type.
- Gửi lệnh kích hoạt NMEA.
- Parse GGA/GSA/GSV/RMC/VTG.
- Test duration 1/2/5 phút, mặc định 2 phút.
- Hiển thị live GNSS.
- Ghi raw log và summary log.
```

### Giai đoạn 2: Phân tích chất lượng cơ bản

```text
- C/N0 average/median/max/min.
- Used/visible satellites.
- HDOP/PDOP.
- Fix ratio.
- Position stability.
- RS232 checksum/parser error.
- Window 30 giây.
- Score cơ bản.
```

### Giai đoạn 3: u-blox proprietary

```text
- Parse UBX-MON-VER.
- Parse UBX-NAV-PVT.
- Parse UBX-NAV-SAT.
- Parse UBX-NAV-SIG.
- Parse UBX-NAV-STATUS.
- Parse UBX-MON-RF.
- Parse UBX-MON-IO.
- Temporary only config.
```

### Giai đoạn 4: Quectel proprietary

```text
- Xây dựng profile theo từng module Quectel.
- Parse PQTM/PAIR/PMTK/PQ theo model.
- Thêm EPE/accuracy estimate nếu hỗ trợ.
- Thêm GNSS/RF/antenna status nếu hỗ trợ.
- Temporary only config.
```

### Giai đoạn 5: Diagnosis + scoring nâng cao

```text
- Score config có trọng số.
- Diagnosis Engine.
- Suspected cause.
- Confidence.
- Recommended action.
- Export CSV/JSON.
```

---

## 25. Kết luận thiết kế

Phần mềm cần được thiết kế theo kiến trúc module hóa, trong đó RS232, parser, GNSS profile, realtime analysis, scoring, diagnosis và logging là các module độc lập. Cách thiết kế này giúp phần mềm có thể bắt đầu từ NMEA chuẩn, sau đó mở rộng dần sang u-blox UBX và Quectel proprietary mà không làm thay đổi phần lõi.

Yêu cầu quan trọng nhất là không chỉ đọc dữ liệu GPS, mà phải phân tích được:

```text
- Tín hiệu có mạnh không.
- Vệ tinh có được dùng trong nghiệm định vị không.
- Sai số định vị có tốt không.
- Fix có ổn định không.
- Vị trí khi đứng yên có bị nhảy không.
- Có dấu hiệu nhiễu RF/jamming không.
- Anten có bất thường không.
- Đường truyền RS232 có đáng tin cậy không.
- Kết quả kém do nguyên nhân nào.
```

Thời gian test mặc định nên là **2 phút**, vì đủ dài để quan sát độ ổn định cơ bản nhưng vẫn phù hợp cho kiểm thử nhanh. Chế độ **1 phút** phù hợp kiểm tra sản xuất nhanh, còn **5 phút** phù hợp kiểm tra lỗi khó, so sánh A/B hoặc đánh giá ảnh hưởng của chassis/enclosure.

---

# 26. Quectel Proprietary Command Profiles

## 26.1. Nguyên tắc chung

Phần mềm không nên có một bộ lệnh Quectel duy nhất. Cần chia theo **module family profile**:

```yaml
quectel_profile:
  family: "auto"       # lg29xp_lgx80p | lc29h_lc79h | lc26g_lc76g_lc86g | legacy_pmtk | l89_r2 | nmea_only
  apply_mode: "temporary_only"
  require_ack: true
  restore_after_test: true
  never_save_to_flash: true
```

Tất cả checksum nên được phần mềm tự tính động. Với NMEA/PMTK/PQTM/PAIR dạng ASCII, checksum là XOR các byte nằm giữa `$` và `*`.

Quy tắc bắt buộc:

```text
- Không gửi lệnh save config.
- Không ghi flash/NVM.
- Không đổi baudrate vĩnh viễn.
- Không đổi GNSS search mode nếu không cần.
- Trước khi test: query cấu hình output hiện tại nếu module hỗ trợ.
- Trong khi test: bật bản tin cần dùng.
- Sau test: restore cấu hình cũ hoặc disable các bản tin proprietary test.
```

---

## 26.2. Blacklist lệnh không được gửi mặc định

Các lệnh sau **không gửi trong chế độ test mặc định**:

```text
PQTMSAVEPAR
PAIR513
PAIR511
PQBAUD
PQTMCFGUART
PMTK251
Các lệnh save-to-flash/NVM khác
Các lệnh đổi baudrate
Các lệnh cold start / full reset
Các lệnh đổi GNSS constellation/search mode
```

Lý do:

```text
PQTMSAVEPAR:
  Có thể lưu tham số vào bộ nhớ không mất dữ liệu/NVDM.

PQBAUD:
  Một số dòng legacy Quectel mô tả lệnh này tự động lưu vào flash.

PAIR513 / PAIR511:
  Là nhóm lệnh lưu cấu hình/current data trên một số dòng PAIR.
```

---

## 26.3. Profile A — Quectel LG29xP / LGx80P

Áp dụng cho nhóm:

```text
LG290P
LG293P
LG580P
LG680P
Các biến thể cùng họ LG29xP/LGx80P
```

Nhóm này dùng **PQTM commands**, hỗ trợ NMEA 0183, RTCM output và nhiều bản tin proprietary như `PQTMEPE`, `PQTMPVT`, `PQTMDOP`, `PQTMNAV`, `PQTMANTENNASTATUS`, `PQTMJAMMINGSTATUS`.

### 26.3.1. Lệnh nhận dạng module

```text
$PQTMVERNO*58
```

Dùng để lấy:

```text
Firmware version
Build date
Build time
```

### 26.3.2. Lệnh query cấu hình output hiện tại

```text
$PQTMLSTMSG*0A
```

Dùng để lấy danh sách bản tin đang output và rate hiện tại trên serial port.

### 26.3.3. Bật NMEA chuẩn bằng PQTM

```text
$PQTMCFGMSGRATE,W,GGA,1*0A
$PQTMCFGMSGRATE,W,GSA,1*1E
$PQTMCFGMSGRATE,W,GSV,1*09
$PQTMCFGMSGRATE,W,RMC,1*17
$PQTMCFGMSGRATE,W,VTG,1*0E
$PQTMCFGMSGRATE,W,GST,1*0B
```

Ý nghĩa:

```text
GGA : fix quality, số vệ tinh, HDOP, altitude
GSA : fix mode, satellite used, PDOP/HDOP/VDOP
GSV : C/N0 từng vệ tinh
RMC : position/time/speed/status
VTG : speed/course
GST : sai số thống kê nếu module hỗ trợ
```

### 26.3.4. Bật proprietary message phục vụ phân tích

```text
$PQTMCFGMSGRATE,W,PQTMEPE,1,2*1D
$PQTMCFGMSGRATE,W,PQTMPVT,1,1*1C
$PQTMCFGMSGRATE,W,PQTMDOP,1,1*15
$PQTMCFGMSGRATE,W,PQTMPL,1,1*52
$PQTMCFGMSGRATE,W,PQTMNAV,1,1*17
$PQTMCFGMSGRATE,W,PQTMJAMMINGSTATUS,1,1*11
```

Nếu đúng module hỗ trợ antenna status, có thể bật thêm:

```text
$PQTMCFGMSGRATE,W,PQTMANTENNASTATUS,1,1*05
```

`PQTMANTENNASTATUS` có thể là model-specific, không nên bật mặc định cho mọi module LG29xP/LGx80P nếu chưa xác minh đúng biến thể.

### 26.3.5. Thông tin phân tích lấy được

#### `$PQTMEPE`

Lấy:

```text
EPE_North
EPE_East
EPE_Down
EPE_2D
EPE_3D
```

Dùng để đánh giá accuracy estimate thay vì chỉ dùng HDOP.

#### `$PQTMPVT`

Lấy:

```text
Fix type
NumSV
Latitude
Longitude
Altitude
Velocity
HDOP
PDOP
```

#### `$PQTMDOP`

Lấy:

```text
GDOP
PDOP
TDOP
VDOP
HDOP
NDOP
EDOP
```

#### `$PQTMNAV`

Lấy:

```text
Solution type
Latitude
Longitude
Altitude
Position standard deviation
Satellites in view
Satellites used
```

#### `$PQTMJAMMINGSTATUS`

Lấy:

```text
Jamming status:
0 = unknown
1 = no jamming / healthy
2 = warning
3 = critical
```

#### `$PQTMANTENNASTATUS`

Lấy:

```text
Antenna status:
0 = unknown
1 = normal
2 = open
3 = short

Antenna power:
0 = off
1 = on
2 = unknown
```

### 26.3.6. Disable sau test

Sau khi test xong, nếu không restore được cấu hình cũ, disable các bản tin proprietary đã bật:

```text
$PQTMCFGMSGRATE,W,PQTMEPE,0,2*1C
$PQTMCFGMSGRATE,W,PQTMPVT,0,1*1D
$PQTMCFGMSGRATE,W,PQTMDOP,0,1*14
$PQTMCFGMSGRATE,W,PQTMPL,0,1*53
$PQTMCFGMSGRATE,W,PQTMNAV,0,1*16
$PQTMCFGMSGRATE,W,PQTMJAMMINGSTATUS,0,1*10
$PQTMCFGMSGRATE,W,PQTMANTENNASTATUS,0,1*04
```

---

## 26.4. Profile B — Quectel LC29H / LC79H(AL)

Áp dụng cho nhóm:

```text
LC29H series
LC79H(AL)
```

Nhóm này thường dùng **PAIR/PQTM**.

### 26.4.1. Lệnh nhận dạng module

```text
$PQTMVERNO*58
```

### 26.4.2. Query NMEA output rate

```text
$PAIR063,-1*0F
```

Dùng để query toàn bộ NMEA output rate hiện tại.

### 26.4.3. Bật NMEA chuẩn bằng PAIR062

```text
$PAIR062,0,1*3F    # GGA
$PAIR062,2,1*3D    # GSA
$PAIR062,3,1*3C    # GSV
$PAIR062,4,1*3B    # RMC
$PAIR062,5,1*3A    # VTG
```

### 26.4.4. Bật proprietary message phục vụ phân tích

```text
$PQTMCFGMSGRATE,W,PQTMEPE,1,2*1D
$PQTMCFGMSGRATE,W,PQTMPVT,1,1*1C
$PQTMCFGMSGRATE,W,PQTMDOP,1,1*15
$PQTMCFGMSGRATE,W,PQTMPL,1,1*52
$PQTMCFGMSGRATE,W,PQTMVEL,1,1*11
```

### 26.4.5. Thông tin phân tích lấy được

```text
PQTMEPE:
  EPE_North
  EPE_East
  EPE_Down
  EPE_2D
  EPE_3D

PQTMPVT:
  FixMode
  NumSatUsed
  Latitude
  Longitude
  Velocity
  HDOP
  PDOP

PQTMDOP:
  GDOP
  PDOP
  TDOP
  VDOP
  HDOP
  NDOP
  EDOP

PQTMPL:
  Protection level position/velocity nếu module hỗ trợ
```

### 26.4.6. Lưu ý hạn chế

Nếu profile chưa xác minh có bản tin jamming hoặc antenna electrical status, UI nên hiển thị:

```text
RF/Jamming Status     : Unavailable
Antenna Status        : Unavailable
```

Không được kết luận “không có nhiễu RF”; chỉ được ghi:

```text
RF/jamming proprietary data unavailable for this profile.
```

---

## 26.5. Profile C — Quectel LC26G(AB) / LC76G / LC86G

Áp dụng cho nhóm:

```text
LC26G(AB)
LC76G
LC86G
```

Nhóm này thường dùng **PAIR và PQTM**, hỗ trợ NMEA 0183 và một số bản tin proprietary.

### 26.5.1. Lệnh nhận dạng firmware

```text
$PQTMVERNO*58
```

### 26.5.2. Bật NMEA chuẩn bằng PAIR062

```text
$PAIR062,0,1*3F    # GGA
$PAIR062,2,1*3D    # GSA
$PAIR062,3,1*3C    # GSV
$PAIR062,4,1*3B    # RMC
$PAIR062,5,1*3A    # VTG
```

Nếu muốn bật thêm GST để lấy sai số thống kê NMEA:

```text
$PAIR062,8,1*37    # GST
```

### 26.5.3. Query NMEA output rate

```text
$PAIR063,-1*0F
```

### 26.5.4. Bật EPE proprietary

```text
$PQTMCFGMSGRATE,W,PQTMEPE,1,2*1D
```

`$PQTMEPE` trả về:

```text
EPE_North
EPE_East
EPE_Down
EPE_2D
EPE_3D
```

### 26.5.5. Jamming status

Nếu bản tin `PAIRSPF` tự xuất hiện hoặc profile model cụ thể xác minh có lệnh bật, parse:

```text
PAIRSPF status:
0 = unknown
1 = no jamming / healthy
2 = warning
3 = critical
```

Nguyên tắc:

```text
- Nếu PAIRSPF tự xuất hiện: parse và hiển thị.
- Nếu profile model cụ thể có lệnh enable jamming được xác minh: mới gửi.
- Nếu chưa có profile chính xác: không gửi lệnh enable jamming.
```

### 26.5.6. Disable sau test

```text
$PQTMCFGMSGRATE,W,PQTMEPE,0,2*1C
```

Tuyệt đối không gửi:

```text
$PQTMSAVEPAR
```

vì đây là lệnh có thể lưu cấu hình vào NVDM.

---

## 26.6. Profile D — Legacy Quectel L70 / L80 / L26 / L76 / L86 / L96 / LC86L / LG77L

Áp dụng cho nhóm cũ hơn:

```text
L70
L80
L26
L76
L76-L
L86
L96
L26-LB
L76-LB
LC86L
LG77L
```

Nhóm này thường dùng **MTK PMTK proprietary messages** và **Quectel PQ commands**.

### 26.6.1. Lệnh nhận dạng firmware

```text
$PMTK605*31
```

Phản hồi thường có dạng:

```text
$PMTK705,<Release String>,<Build ID>,<Product Model>,<SDK Version>*CS
```

### 26.6.2. Query NMEA output setting

```text
$PMTK414*33
```

### 26.6.3. Bật NMEA chuẩn bằng PMTK314

Đề xuất bật các bản tin cần phân tích:

```text
$PMTK314,0,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0*34
```

Ý nghĩa theo thứ tự field chính:

```text
GLL = 0
RMC = 1
VTG = 1
GGA = 1
GSA = 1
GSV = 1
...
GBS = 1
```

Nếu muốn khôi phục default của module:

```text
$PMTK314,-1*04
```

### 26.6.4. Bật EPE tạm thời bằng PQEPE

```text
$PQEPE,W,1,0*2B
```

Disable sau test:

```text
$PQEPE,W,0,0*2A
```

`PQEPE` có tham số save. Với chế độ temporary chỉ dùng `Save = 0`.

Bản tin EPE legacy lấy được:

```text
EPE_Hori
EPE_Vert
```

### 26.6.5. Jamming detection legacy

#### Với L70 / L80

```text
$PMTK838,1*2C    # enable jamming detection
$PMTK838,0*2D    # disable jamming detection
```

Phản hồi status:

```text
PMTKSPF:
1 = healthy
2 = warning
3 = critical
```

#### Với các module legacy có hỗ trợ PQJAM

```text
$PQJAM,R*39        # query
$PQJAM,W,1,0*3D    # enable, không save
$PQJAM,W,0,0*3C    # disable, không save
```

`PQJAM` có tham số save; với chế độ temporary chỉ dùng `Save = 0`.

### 26.6.6. Các lệnh legacy không gửi mặc định

Không gửi:

```text
$PQBAUD,...
$PMTK251,...
$PMTK353,...
```

Lý do:

```text
PQBAUD:
  Có thể auto-save vào flash.

PMTK251:
  Đổi baudrate.

PMTK353:
  Đổi GNSS search mode/constellation, có thể làm thay đổi điều kiện test.
```

---

## 26.7. Profile E — Quectel L89 R2.0

Áp dụng cho:

```text
L89 R2.0
```

Nhóm này dùng NMEA chuẩn và MTK/PAIR proprietary messages.

### 26.7.1. Lệnh nhận dạng firmware

```text
$PAIR020*38
```

### 26.7.2. Bật NMEA chuẩn

```text
$PAIR062,0,1*3F    # GGA
$PAIR062,2,1*3D    # GSA
$PAIR062,3,1*3C    # GSV
$PAIR062,4,1*3B    # RMC
$PAIR062,5,1*3A    # VTG
```

Query:

```text
$PAIR063,-1*0F
```

Restore default nếu cần:

```text
$PAIR062,-1*0E
```

### 26.7.3. Bật jamming detection

```text
$PAIR391,1*2C    # enable jamming detection
```

Disable sau test:

```text
$PAIR391,0*2D
```

Output là `PAIRSPF`, trong đó:

```text
1 = healthy
2 = warning
3 = critical
```

### 26.7.4. Antenna status

L89 R2.0 có thể có bản tin:

```text
$PQTMANTENNASTATUS,...
```

Thông tin lấy được:

```text
Antenna status:
0 = normal
1 = open
2 = short

Antenna mode indicator
Antenna power indicator
```

Ngoài ra có lệnh đọc/cấu hình antenna:

```text
$PQTMCFGANTENNA,0*19
```

Phần mềm chỉ nên dùng lệnh read trong chế độ mặc định, không set antenna mode nếu không có yêu cầu rõ.

---

## 26.8. Bảng tóm tắt profile Quectel

| Profile | Module phổ biến | Giao thức | Lệnh nhận dạng | Accuracy estimate | Jamming | Antenna status |
|---|---|---|---|---|---|---|
| LG29xP/LGx80P | LG290P, LG293P, LG580P, LG680P | PQTM | `$PQTMVERNO*58` | `$PQTMEPE` | `$PQTMJAMMINGSTATUS` | Có, nhưng model-specific |
| LC29H/LC79H | LC29H, LC79H(AL) | PAIR/PQTM | `$PQTMVERNO*58` | `$PQTMEPE`, `$PQTMPL` | Chưa xác minh chung | Chưa xác minh chung |
| LC26G/LC76G/LC86G | LC26G, LC76G, LC86G | PAIR/PQTM | `$PQTMVERNO*58` | `$PQTMEPE` | Parse `PAIRSPF` nếu có | Chưa xác minh chung |
| Legacy PMTK/PQ | L70, L80, L26, L76, L86, L96 | PMTK/PQ | `$PMTK605*31` | `$PQEPE` | PMTK838/PQJAM tùy module | Không chuẩn chung |
| L89 R2.0 | L89 R2.0 | PAIR/MTK | `$PAIR020*38` | NMEA/PAIR tùy hỗ trợ | `$PAIR391` + `PAIRSPF` | `$PQTMANTENNASTATUS` |

---

## 26.9. Cấu hình profile đề xuất cho phần mềm

```yaml
quectel_profiles:

  lg29xp_lgx80p:
    detect_commands:
      - "$PQTMVERNO*58"
    query_output_commands:
      - "$PQTMLSTMSG*0A"
    enable_nmea:
      - "$PQTMCFGMSGRATE,W,GGA,1*0A"
      - "$PQTMCFGMSGRATE,W,GSA,1*1E"
      - "$PQTMCFGMSGRATE,W,GSV,1*09"
      - "$PQTMCFGMSGRATE,W,RMC,1*17"
      - "$PQTMCFGMSGRATE,W,VTG,1*0E"
      - "$PQTMCFGMSGRATE,W,GST,1*0B"
    enable_proprietary:
      - "$PQTMCFGMSGRATE,W,PQTMEPE,1,2*1D"
      - "$PQTMCFGMSGRATE,W,PQTMPVT,1,1*1C"
      - "$PQTMCFGMSGRATE,W,PQTMDOP,1,1*15"
      - "$PQTMCFGMSGRATE,W,PQTMPL,1,1*52"
      - "$PQTMCFGMSGRATE,W,PQTMNAV,1,1*17"
      - "$PQTMCFGMSGRATE,W,PQTMJAMMINGSTATUS,1,1*11"
    optional_model_specific:
      LG680P_03:
        - "$PQTMCFGMSGRATE,W,PQTMANTENNASTATUS,1,1*05"
    disable_after_test:
      - "$PQTMCFGMSGRATE,W,PQTMEPE,0,2*1C"
      - "$PQTMCFGMSGRATE,W,PQTMPVT,0,1*1D"
      - "$PQTMCFGMSGRATE,W,PQTMDOP,0,1*14"
      - "$PQTMCFGMSGRATE,W,PQTMPL,0,1*53"
      - "$PQTMCFGMSGRATE,W,PQTMNAV,0,1*16"
      - "$PQTMCFGMSGRATE,W,PQTMJAMMINGSTATUS,0,1*10"

  lc29h_lc79h:
    detect_commands:
      - "$PQTMVERNO*58"
    query_output_commands:
      - "$PAIR063,-1*0F"
    enable_nmea:
      - "$PAIR062,0,1*3F"
      - "$PAIR062,2,1*3D"
      - "$PAIR062,3,1*3C"
      - "$PAIR062,4,1*3B"
      - "$PAIR062,5,1*3A"
    enable_proprietary:
      - "$PQTMCFGMSGRATE,W,PQTMEPE,1,2*1D"
      - "$PQTMCFGMSGRATE,W,PQTMPVT,1,1*1C"
      - "$PQTMCFGMSGRATE,W,PQTMDOP,1,1*15"
      - "$PQTMCFGMSGRATE,W,PQTMPL,1,1*52"
      - "$PQTMCFGMSGRATE,W,PQTMVEL,1,1*11"
    disable_after_test:
      - "$PQTMCFGMSGRATE,W,PQTMEPE,0,2*1C"
      - "$PQTMCFGMSGRATE,W,PQTMPVT,0,1*1D"
      - "$PQTMCFGMSGRATE,W,PQTMDOP,0,1*14"
      - "$PQTMCFGMSGRATE,W,PQTMPL,0,1*53"
      - "$PQTMCFGMSGRATE,W,PQTMVEL,0,1*10"

  lc26g_lc76g_lc86g:
    detect_commands:
      - "$PQTMVERNO*58"
    query_output_commands:
      - "$PAIR063,-1*0F"
    enable_nmea:
      - "$PAIR062,0,1*3F"
      - "$PAIR062,2,1*3D"
      - "$PAIR062,3,1*3C"
      - "$PAIR062,4,1*3B"
      - "$PAIR062,5,1*3A"
      - "$PAIR062,8,1*37"
    enable_proprietary:
      - "$PQTMCFGMSGRATE,W,PQTMEPE,1,2*1D"
    parse_if_present:
      - "PAIRSPF"
    disable_after_test:
      - "$PQTMCFGMSGRATE,W,PQTMEPE,0,2*1C"

  legacy_pmtk_pq:
    modules:
      - "L70"
      - "L80"
      - "L26"
      - "L76"
      - "L86"
      - "L96"
      - "LC86L"
      - "LG77L"
    detect_commands:
      - "$PMTK605*31"
    query_output_commands:
      - "$PMTK414*33"
    enable_nmea:
      - "$PMTK314,0,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0*34"
    enable_proprietary:
      - "$PQEPE,W,1,0*2B"
    optional_model_specific:
      L70_L80:
        - "$PMTK838,1*2C"
      PQJAM_supported:
        - "$PQJAM,W,1,0*3D"
    disable_after_test:
      - "$PQEPE,W,0,0*2A"
      - "$PMTK838,0*2D"
      - "$PQJAM,W,0,0*3C"

  l89_r2:
    detect_commands:
      - "$PAIR020*38"
    query_output_commands:
      - "$PAIR063,-1*0F"
    enable_nmea:
      - "$PAIR062,0,1*3F"
      - "$PAIR062,2,1*3D"
      - "$PAIR062,3,1*3C"
      - "$PAIR062,4,1*3B"
      - "$PAIR062,5,1*3A"
    enable_proprietary:
      - "$PAIR391,1*2C"
    read_only_commands:
      - "$PQTMCFGANTENNA,0*19"
    parse_if_present:
      - "PAIRSPF"
      - "PQTMANTENNASTATUS"
    disable_after_test:
      - "$PAIR391,0*2D"
```

---

## 26.10. Logic auto-detect Quectel đề xuất

```text
1. Gửi lệnh đọc thông tin thiết bị chính để lấy IMEI/device type.
2. Nếu người dùng chọn Quectel Auto:
   a. Gửi $PQTMVERNO*58.
      - Nếu có response PQTMVERNO:
        - Ưu tiên phân loại LG29xP/LGx80P, LC29H/LC79H, LC26G/LC76G/LC86G theo version string.
   b. Nếu không có response:
      - Gửi $PMTK605*31.
      - Nếu có PMTK705:
        - Phân loại legacy PMTK/PQ.
   c. Nếu không có response:
      - Gửi $PAIR020*38.
      - Nếu có PAIR020 response:
        - Phân loại L89 R2 hoặc nhóm PAIR tương ứng.
   d. Nếu vẫn không nhận dạng được:
      - Chuyển về NMEA only.
```

Không nên gửi hàng loạt lệnh cấu hình trước khi nhận dạng được family, vì có nguy cơ một số module hiểu lệnh theo cách khác hoặc trả về lỗi.

---

## 26.11. Cập nhật giao diện khi dùng Quectel profile

Trong UI nên hiển thị rõ:

```text
Quectel Profile
---------------
Detected Family     : LG29xP/LGx80P / LC29H / LC76G / Legacy PMTK / L89 / Unknown
Detect Command      : ...
Firmware            : ...
Protocol            : ...
NMEA Config Method  : PQTMCFGMSGRATE / PAIR062 / PMTK314
EPE Available       : Yes / No
Jamming Available   : Yes / No / Parse only
Antenna Status      : Yes / No / Model-specific
Apply Mode          : Temporary only
Save to Flash       : Disabled
```

Nếu bản tin không hỗ trợ:

```text
RF/Jamming Status:
  Unavailable for this Quectel profile.

Antenna Status:
  Unavailable or model-specific.

Accuracy Estimate:
  Using HDOP/PDOP fallback because EPE is unavailable.
```

---

## 26.12. Cập nhật Diagnosis Engine cho Quectel

Khi dùng Quectel profile, Diagnosis Engine nên xét thêm:

```text
Nếu có PQTMEPE:
  Ưu tiên EPE_2D/EPE_3D cho Accuracy Score.

Nếu có PQTMJAMMINGSTATUS hoặc PAIRSPF:
  Dùng jamming status cho RF Health Score.

Nếu có PQTMANTENNASTATUS:
  Dùng antenna open/short/normal cho RF Health Score.

Nếu chỉ có NMEA:
  Không kết luận chắc chắn về RF/jamming/antenna.
  Chỉ đánh giá gián tiếp qua C/N0, fix stability, HDOP/PDOP, position jitter.
```

Kết luận cần có mức độ tin cậy:

```text
Suspected cause: RF interference
Confidence: High
Evidence:
  - Jamming status = critical
  - C/N0 used giảm mạnh
  - Fix lost cùng thời điểm

Suspected cause: Antenna open/short
Confidence: High
Evidence:
  - PQTMANTENNASTATUS báo open/short

Suspected cause: Weak antenna / poor sky view
Confidence: Medium
Evidence:
  - C/N0 thấp
  - Used satellites ít
  - Không có jamming data
  - Không có antenna status data
```

---

## 26.13. Kết luận bổ sung về Quectel

Phần Quectel nên được triển khai theo thứ tự ưu tiên:

```text
Ưu tiên 1:
  - NMEA bằng PAIR062 / PMTK314 / PQTMCFGMSGRATE tùy profile.
  - Firmware detection bằng PQTMVERNO / PMTK605 / PAIR020.
  - EPE bằng PQTMEPE hoặc PQEPE nếu có.

Ưu tiên 2:
  - PVT/DOP/Protection Level cho LC29H/LG29xP.
  - Jamming status cho LG29xP/LGx80P, L89, L70/L80, hoặc module có profile xác minh.

Ưu tiên 3:
  - Antenna status cho LG680P(03), L89 R2.0 hoặc module Quectel có tài liệu xác nhận.
  - Restore cấu hình output trước test dựa trên query snapshot.

Ưu tiên 4:
  - Tự động nhận dạng model cụ thể từ version string.
  - Cảnh báo nếu profile chưa đủ dữ liệu proprietary.
```

Với yêu cầu “temporary only”, phần mềm cần mặc định **không gửi bất kỳ lệnh save nào**. Các lệnh có tham số save phải luôn dùng `Save = 0`. Nếu không xác minh được lệnh có ghi NVM/flash hay không, phần mềm phải bỏ qua lệnh đó và chuyển sang phân tích NMEA chuẩn.

---

## 27. Ghi chú về độ tin cậy của lệnh proprietary

Thông tin lệnh Quectel trong kế hoạch này cần được đối chiếu lại với đúng tài liệu của module thực tế đang dùng trước khi triển khai vào sản phẩm. Lý do là Quectel có nhiều họ module và nhiều biến thể firmware; cùng tên lệnh có thể khác mức hỗ trợ giữa các model.

Quy tắc triển khai an toàn:

```text
- Tự tính checksum thay vì hard-code checksum.
- Gửi lệnh query/detect trước, chỉ enable khi có phản hồi phù hợp.
- Nếu module trả ERROR hoặc không ACK, dừng gửi nhóm lệnh đó.
- Không gửi save/baudrate/reset/constellation config trong chế độ test.
- Raw log phải ghi lại toàn bộ TX/RX để truy vết nếu module phản hồi bất thường.
```
