#include "config/TranslationManager.h"
#include <QDebug>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QCoreApplication>

namespace GnssAnalyzer::Config {

TranslationManager& TranslationManager::instance() {
    static TranslationManager inst;
    return inst;
}

TranslationManager::TranslationManager() {
    initTranslations();
}

void TranslationManager::setLanguage(const QString& lang) {
    if (m_currentLang != lang && (lang == "EN" || lang == "VI")) {
        m_currentLang = lang;
        emit languageChanged(m_currentLang);
    }
}

QString TranslationManager::currentLanguage() const {
    return m_currentLang;
}

QString TranslationManager::translate(const QString& key) const {
    if (m_translations.contains(m_currentLang) && m_translations[m_currentLang].contains(key)) {
        return m_translations[m_currentLang].value(key);
    }
    if (m_currentLang != "EN" && m_translations.contains("EN") && m_translations["EN"].contains(key)) {
        return m_translations["EN"].value(key);
    }
    return key;
}


void TranslationManager::initTranslations() {
    // English
    QMap<QString, QString>& en = m_translations["EN"];
    // MainWindow
    en["title"] = "GNSS RS232 Quality Analyzer - Production Suite";
    en["tab_dashboard"] = "📊 Test Dashboard";
    en["tab_analysis"] = "📈 Analysis & Reports";
    en["tab_settings"] = "⚙️ Configuration";
    en["tab_about"] = "ℹ️ About";
    en["status_disconnected"] = "Disconnected";
    en["status_idle"] = "Test idle";
    en["status_running"] = "Test running...";
    en["status_waiting_nmea"] = "Waiting for NMEA data...";
    en["status_testing"] = "Testing: %1% (%2s/%3s)";
    en["status_completed"] = "Completed: Score %1/100 (%2)";
    en["status_aborted"] = "Test Aborted";
    en["status_connected_virtual"] = "Connected (Virtual Simulator)";
    en["status_connected_hardware"] = "Connected (Hardware COM)";
    en["about_group_title"] = "Software Information";
    en["about_title"] = "GNSS Signal Evaluation Support Software";
    en["about_description_label"] = "Description:";
    en["about_description_value"] = "GNSS signal evaluation support software";
    en["about_author_label"] = "Author:";
    en["about_author_value"] = "Dung Nguyen";
    en["about_email_label"] = "Email:";
    en["about_email_value"] = "nguyentiendungqnvn@gmail.com";
    en["about_version_label"] = "Version:";
    en["about_version_value"] = "1.2.1";
    en["about_time_label"] = "Time:";
    en["about_copyright_label"] = "Copyright:";
    en["about_copyright_value"] = "Copyright (c) 2026 Dung Nguyen. All rights reserved.";
    en["btn_user_guide"] = "User Manual";
    en["btn_close"] = "Close";
    en["guide_file_missing"] = "User guide file not found: %1\n\nPlease make sure this file exists in the application directory.";

    // DashboardTab - Connection & Control
    en["conn_control"] = "Connection & Test Control";
    en["lbl_com_port"] = "Default COM Port:";
    en["lbl_connect_port"] = "COM Port:";
    en["lbl_baudrate"] = "Default Baudrate:";
    en["lbl_profile"] = "Default Profile:";
    en["profile_auto"] = "Auto Detect";
    en["profile_nmea"] = "NMEA Only";
    en["duration_1m"] = "1 Minute (60s)";
    en["duration_2m"] = "2 Minutes (120s)";
    en["duration_5m"] = "5 Minutes (300s)";
    en["lbl_duration"] = "Default Test Duration (s):";
    en["lbl_window_size"] = "Window Size (s):";
    en["lbl_nmea_cmd"] = "NMEA Activation CMD:";
    en["lbl_cno_target_profile"] = "C/N0 Target Profile:";
    en["lbl_cno_scoring_enabled"] = "Advanced C/N0 Scoring:";
    en["lbl_static_stability_profile"] = "Static Stability Profile:";
    en["lbl_weather"] = "Weather Condition:";
    en["weather_unselected"] = "Unselected";
    en["weather_good"] = "Good / Clear";
    en["weather_cloudy"] = "Cloudy";
    en["weather_rain"] = "Rain / Storm";
    en["msg_weather_required"] = "Please select a Weather Condition before starting the test.";
    en["chk_static_test"] = "Static Position Test";
    en["btn_connect"] = "Connect COM";
    en["btn_connect_port"] = "Connect to COM";
    en["btn_disconnect"] = "Disconnect";
    en["btn_start"] = "Start Test";
    en["btn_abort"] = "Abort Test";
    en["btn_device_info"] = "Get Device Info";
    en["vendor_auto"] = "Auto Detecting...";
    en["vendor_nmea"] = "Standard NMEA";
    en["protocol_standard"] = "Standard Protocol";

    // DashboardTab - Device Info
    en["device_info"] = "Device Hardware Info";
    en["lbl_imei"] = "IMEI:";
    en["lbl_dev_type"] = "Device Type:";
    en["lbl_firmware"] = "Firmware:";
    en["lbl_gnss_vendor"] = "GNSS Vendor:";
    en["lbl_gnss_module"] = "GNSS Module:";
    en["lbl_gnss_protocol"] = "GNSS Protocol:";

    // DashboardTab - Live GNSS
    en["live_gnss"] = "Live GNSS Info";
    en["lbl_fix_mode"] = "Fix Mode:";
    en["lbl_lat"] = "Latitude:";
    en["lbl_lon"] = "Longitude:";
    en["lbl_alt"] = "Altitude:";
    en["lbl_svs"] = "Used SVs / Visible:";
    en["lbl_dop"] = "HDOP / PDOP:";
    en["lbl_accuracy"] = "Accuracy (m):";
    en["lbl_motion"] = "Estimated Motion:";

    // DashboardTab - RS232 Link
    en["rs232_link"] = "RS232 Link Stats";
    en["lbl_rx_bytes"] = "RX Raw Bytes:";
    en["lbl_tx_bytes"] = "TX Raw Bytes:";
    en["lbl_valid_msg"] = "Valid Messages:";
    en["lbl_chk_err"] = "Checksum Errors:";
    en["lbl_prs_err"] = "Parser Errors:";
    en["lbl_gap_err"] = "Message Gaps:";

    // DashboardTab - Miscellaneous
    en["raw_terminal"] = "Raw RS232 Data Terminal Log";
    en["sat_chart"] = "Satellite Signal Quality (C/N0)";
    en["no_sat_data"] = "No satellite signal data received.";
    
    // Visual Tabs
    en["tab_visual_bars"] = "📊 Signal Bars";
    en["tab_visual_skyplot"] = "🛰️ Skyplot Map";
    en["tab_visual_elev_bins"] = "📈 Elevation Bins";

    // Elevation Bin Columns
    en["elev_bin_col_bin"] = "Elevation Bin";
    en["elev_bin_col_tracked"] = "Tracked";
    en["elev_bin_col_used"] = "Used";
    en["elev_bin_col_good"] = "Good >=30";
    en["elev_bin_col_median"] = "Median C/N₀";
    en["elev_bin_col_expected"] = "Expected";
    en["elev_bin_col_residual"] = "Residual";
    en["elev_bin_col_qc"] = "QC Status";
    en["qc_ignored"] = "Ignored";
    en["qc_reference"] = "Reference";
    en["qc_used"] = "QC Active";
    
    // AnalysisTab - Quality Metrics
    en["quality_metrics"] = "Quality Evaluation Metrics";
    en["metric_signal"] = "Signal Quality:";
    en["metric_accuracy"] = "Position Accuracy:";
    en["metric_fix"] = "Fix Stability:";
    en["metric_stability"] = "Static Stability:";
    en["metric_rf"] = "RF & Antenna:";
    en["metric_cw_suppression"] = "CW Jamming\nIndicator:";
    en["metric_noise_per_ms"] = "Noise\nLevel:";
    en["metric_agc_monitor"] = "AGC:";
    en["metric_serial"] = "RS232 Serial:";
    en["gauge_pending"] = "PENDING";
    en["gauge_running"] = "RUNNING";

    en["noise_ideal"] = "ideal";
    en["noise_very_clean"] = "very clean";
    en["noise_normal"] = "normal";
    en["noise_increased"] = "increased noise";
    en["noise_poor"] = "poor RF environment";
    en["noise_tooltip"] = "Noise Level (Noise per ms):\n- 0~40: Ideal\n- 40~70: Very clean\n- 70~100: Normal\n- 100~150: Noise increased\n- >150: Poor RF environment";

    // AnalysisTab - Diagnosis
    en["diag_report"] = "Analysis Diagnosis Engine Report";
    en["diag_cause"] = "Suspected Cause: %1";
    en["diag_confidence"] = "Confidence: %1%";
    en["diag_evidence"] = "Key Evidence: %1";
    en["diag_action"] = "Recommended Action: %1";
    en["diag_cause_none"] = "None";
    en["diag_confidence_none"] = "--";
    en["diag_evidence_none"] = "No data gathered.";
    en["diag_action_none"] = "Connect device and start test cycle.";

    // AnalysisTab - Logs
    en["log_outputs"] = "Logs Outputs";
    en["lbl_log_path"] = "Logs destination: Ready";
    en["lbl_log_path_val"] = "Logs destination: %1";
    en["btn_open_logs"] = "Open Log Directory";
    en["btn_export_csv"] = "Export Summary CSV";

    // AnalysisTab - Right tables
    en["win_analysis"] = "Window Analysis (30s Phase Breakdown)";
    en["ev_log"] = "Events Log list";

    // SettingsTab
    en["serial_params"] = "Serial Connection Parameters";
    en["score_weights"] = "Overall Score Weights Settings";
    en["weight_signal"] = "Signal Quality Weight:";
    en["weight_accuracy"] = "Position Accuracy Weight:";
    en["weight_fix"] = "Fix Stability Weight:";
    en["weight_stability"] = "Static Stability Weight:";
    en["weight_rf"] = "RF & Antenna Weight:";
    en["weight_serial"] = "RS232 Serial Weight:";
    en["lbl_weights_sum"] = "Total Weights Sum: %1";
    en["btn_normalize"] = "Normalize Weights";
    en["quality_limits"] = "Quality Limits & General Options";
    en["log_dirs"] = "Test Logs Target Directories";
    en["lbl_raw_dir"] = "Raw logs directory:";
    en["lbl_summary_dir"] = "Summary logs directory:";
    en["lbl_window_dir"] = "Window logs directory:";
    en["lbl_event_dir"] = "Event logs directory:";
    en["btn_reset"] = "Reset Defaults";
    en["btn_save"] = "Save Configuration Settings";
    en["lbl_language"] = "Language / Ngôn ngữ:";
    en["cno_profile_single_gnss"] = "Single GNSS";
    en["cno_profile_multi_gnss_field"] = "Multi-GNSS Field";
    en["cno_profile_multi_gnss_open_sky_qc"] = "Multi-GNSS Open Sky QC";
    en["cno_profile_multi_gnss_strict_lab"] = "Multi-GNSS Strict Lab";
    en["static_profile_open_sky_qc"] = "Open Sky QC";
    en["static_profile_field_vehicle"] = "Field Vehicle";
    en["win_analysis_header_1"] = "Win";
    en["win_analysis_header_2"] = "Time";
    en["win_analysis_header_3"] = "Avg C/N0";
    en["win_analysis_header_4"] = "SVs (U/V)";
    en["win_analysis_header_5"] = "hAcc (m)";
    en["win_analysis_header_6"] = "HDOP";
    en["win_analysis_header_7"] = "3D Fix %";
    en["win_analysis_header_8"] = "RF Warn";
    en["win_analysis_header_9"] = "Score";
    en["event_header_1"] = "Timestamp";
    en["event_header_2"] = "Event Type";
    en["event_header_3"] = "Severity";
    en["event_header_4"] = "Message";
    en["msg_export_fail_title"] = "Export Fail";
    en["msg_export_fail_text"] = "No completed test logs to export. Run a test first.";
    en["msg_export_save_title"] = "Save Summary CSV";
    en["msg_export_success_title"] = "Success";
    en["msg_export_success_text"] = "Summary exported to CSV successfully.";
    en["msg_success_title"] = "Success";
    en["msg_fail_title"] = "Fail";
    en["msg_save_success"] = "Configuration settings saved successfully!";
    en["msg_save_fail"] = "Failed to save configuration settings to config.json";
    en["msg_confirm_reset_title"] = "Confirm Reset";
    en["msg_confirm_reset_text"] = "Reset config values to defaults?";
    en["lbl_data_bits"] = "Data Bits:";
    en["lbl_parity_link"] = "Parity Link:";
    en["lbl_stop_bits"] = "Stop Bits:";
    en["lbl_flow_control"] = "Flow Control:";

    // Event Log Types
    en["ev_FIX_LOST"] = "GNSS position lock lost.";
    en["ev_FIX_RECOVERED"] = "GNSS position lock restored.";
    en["ev_RF_WARNING"] = "Jamming warning threshold crossed.";
    en["ev_RF_CRITICAL"] = "Critical RF jamming interference detected!";
    en["ev_ANTENNA_OPEN"] = "Antenna supervisor reports Open Circuit.";
    en["ev_ANTENNA_SHORT"] = "Antenna supervisor reports Short Circuit!";

    // Diagnosis Report
    en["diag_cause_serial"] = "RS232 Serial Link Failure";
    en["diag_evidence_serial"] = "RS232 link quality score dropped to %1/100. Checksum error count is %2 with %3 parser exceptions.";
    en["diag_action_serial"] = "Check RS232 converters, check loose connection wires, verify matching baudrate settings, or check for noise coupling on TX/RX lines.";

    en["diag_cause_rf"] = "RF Interference / Jamming";
    en["diag_evidence_rf"] = "Antenna Supervisor/Receiver flags detected critical RF warnings. Jamming warning counter is %1. Used satellites C/N0 average dropped to %2 dB-Hz.";
    en["diag_action_rf"] = "Verify active shield layers on chassis, check nearby high-frequency clocks/dcdc converters, and verify clean power filters to active antenna components.";

    en["diag_cause_antenna"] = "Active Antenna %1 Fault";
    en["diag_evidence_antenna"] = "Antenna electrical supervisor status returned a hardware fault flag. Used satellites average: %1.";
    en["diag_action_antenna"] = "Inspect active antenna cable integrity, check RF feedline circuit board trace path, and check active antenna supply voltage lines (V_ANT).";

    en["diag_cause_obstructed"] = "Weak GNSS Signal / Antenna Obstructed";
    en["diag_evidence_obstructed"] = "Used satellites C/N0 average is extremely low (%1 dB-Hz). Used satellites average: %2. Fix quality stability index is %3%.";
    en["diag_action_obstructed"] = "Verify device placement has open sky visibility, verify low cable attenuation losses, or inspect active/passive antenna gain specifications.";

    en["diag_cause_multipath"] = "Multipath Reflection Interference";
    en["diag_evidence_multipath"] = "Used satellites C/N0 levels are adequate (%1 dB-Hz) but stationary positioning jitter CEP95 drift is high (%2 meters). Static speed variation has reached %3/100.";
    en["diag_action_multipath"] = "Verify test environment does not contain nearby large metallic obstacles or concrete walls reflecting signals.";

    en["diag_cause_none"] = "None";
    en["diag_evidence_none"] = "All GNSS signal attributes, positioning fixes, accuracy estimate figures, and serial link lines conform to optimal design specifications.";
    en["diag_action_none"] = "No hardware adjustments required. Device has successfully passed.";
    en["diag_cause_static_low"] = "Static stability is low";
    en["diag_action_static_low"] = "Review the static test environment, antenna placement, and motion context. Only conclude invalid static test when independent external motion evidence is available.";
    en["diag_ev_static_score"] = "Static Stability Score = %1/100 (%2).";
    en["diag_ev_static_disabled"] = "Static position test is disabled.";
    en["diag_ev_cep95_penalty"] = "CEP95 = %1 m exceeds the ideal threshold %2 m, penalty %3 points.";
    en["diag_ev_avg_speed_penalty"] = "Average static speed = %1 km/h exceeds threshold %2 km/h, penalty %3 points.";
    en["diag_ev_max_speed_penalty"] = "Peak static speed = %1 km/h exceeds threshold %2 km/h, penalty %3 points.";
    en["diag_ev_fix_score"] = "Fix Stability Score = %1/100.";
    en["diag_ev_fix_ratio_penalty"] = "3D Fix Ratio is %1% (not 100%), penalty %2 points.";
    en["diag_ev_fix_loss_penalty"] = "Fix loss occurred %1 times, penalty %2 points.";
    en["diag_ev_fix_outage_penalty"] = "Longest fix outage lasted %1 seconds, penalty %2 points.";
    en["diag_possible_weak_signal"] = "Possible cause: weak GNSS signal (avg C/N0 = %1, good satellites = %2).";
    en["diag_possible_multipath"] = "Possible cause: multipath/reflection (C/N0 remains usable while static position jitter is high).";
    en["diag_possible_geometry"] = "Possible cause: poor satellite geometry (HDOP = %1).";
    en["diag_possible_motion_or_jitter"] = "Possible movement or GNSS jitter: avg static speed = %1 km/h, max static speed = %2 km/h. Do not conclude INVALID_STATIC_TEST from GNSS speed alone.";
    en["diag_possible_rf"] = "Possible cause: RF interference/jamming warnings detected (%1 warning, %2 critical).";
    en["diag_possible_unknown"] = "Cause remains unknown. Keep STATIC_STABILITY_LOW and review environment, antenna placement, and motion context.";
    
    // Additional Diagnosis Codes
    en["diag_cause_data_quality_invalid"] = "Data Quality Invalid [DATA_QUALITY_INVALID]";
    en["diag_evidence_data_quality_invalid"] = "Evaluation results may be unreliable. Serial Quality Score is %1/100, Checksum error count is %2, and Parser exception count is %3.";
    en["diag_action_data_quality_invalid"] = "Check baudrate, COM port, RS232 converter, checksum parser rules, and timestamp alignment.";

    en["diag_cause_system_rf_path_weak"] = "System RF Path Weak [SYSTEM_RF_PATH_WEAK]";
    en["diag_evidence_system_rf_path_weak"] = "Severe signal attenuation across multiple constellations. Average C/N0 is %1 dB-Hz, and high-elevation C/N0 is below target.";
    en["diag_action_system_rf_path_weak"] = "Check antenna, RF cable/connectors, active antenna power supply, RF matching circuit, layout, and compare with a Golden Device.";

    // Fuzzy logic translations
    en["fuzzy_diag_header"] = "--- Fuzzy Logic Diagnosis ---";
    en["fuzzy_antenna_health"] = "Antenna Health: %1";
    en["fuzzy_position_quality"] = "Position Quality: %1";
    en["fuzzy_external_interf"] = "External Interference: %1";
    en["fuzzy_hint"] = "Hint: %1";
    en["fuzzy_val_good"] = "Good";
    en["fuzzy_val_suspect"] = "Suspect";
    en["fuzzy_val_fault"] = "Fault";
    en["fuzzy_val_poor"] = "Poor";
    en["fuzzy_val_marginal"] = "Marginal";
    en["fuzzy_val_severe"] = "Severe";
    en["fuzzy_val_moderate"] = "Moderate";
    en["fuzzy_val_none"] = "None";
    en["fuzzy_val_indeterminate"] = "Indeterminate";
    en["fuzzy_val_masked"] = "Indeterminate (masked by interference)";
    en["fuzzy_val_na_dummy"] = "N/A (No dummy load)";
    en["fuzzy_hint_turn_off"] = "Turn off interference sources (charger/dashcam) and re-test.";

    en["diag_cause_high_elevation_weak"] = "High Elevation Signal Weak [HIGH_ELEVATION_SIGNAL_WEAK]";
    en["diag_evidence_high_elevation_weak"] = "Median C/N0 of satellites with elevation >= 60\u00b0 is only %1 dB-Hz, well below the expected threshold for the active profile.";
    en["diag_action_high_elevation_weak"] = "Inspect sky visibility directly above the antenna. Check antenna gain specifications and potential direct overhead shielding.";

    en["diag_cause_high_elevation_below_qc"] = "High Elevation Below QC Expectation [HIGH_ELEVATION_BELOW_QC_EXPECTATION]";
    en["diag_evidence_high_elevation_below_qc"] = "Median C/N0 of satellites with elevation >= 60\u00b0 is only %1 dB-Hz, below the QC expectation for the active profile (%2 dB-Hz).";
    en["diag_action_high_elevation_below_qc"] = "Ensure optimal laboratory shield chamber environment, check RF generator calibration, or verify active antenna power level.";

    en["diag_cause_low_elevation_multipath"] = "Low Elevation Multipath / NLOS [LOW_ELEVATION_MULTIPATH_OR_NLOS]";
    en["diag_evidence_low_elevation_multipath"] = "High-elevation C/N0 is good (median: %1 dB-Hz) but stationary position jitter is high (CEP95: %2 m). Risk of reflection/NLOS or poor low-elevation antenna gain pattern.";
    en["diag_action_low_elevation_multipath"] = "Relocate antenna away from concrete walls, metal surfaces, or buildings reflecting low-angle signals. Review antenna axial ratio/gain at low elevation.";

    en["diag_cause_poor_geometry"] = "Poor Satellite Geometry [POOR_SATELLITE_GEOMETRY]";
    en["diag_evidence_poor_geometry"] = "Position accuracy is low, but satellite C/N0 is adequate. HDOP is %1 (target <= 2.5), suggesting poor geometric dilution of precision.";
    en["diag_action_poor_geometry"] = "Wait for constellation geometry to change, or ensure the antenna has a wider sky visibility sector to track more distributed satellites.";

    en["diag_cause_rf_interference"] = "RF Interference or Jamming [RF_INTERFERENCE_OR_JAMMING]";
    en["diag_evidence_rf_interference"] = "Abnormal RF environment. Detected %1 warnings and %2 critical jamming alerts. C/N0 fluctuations observed over sliding windows.";
    en["diag_action_rf_interference"] = "Identify and isolate local RF emitters, check nearby high-frequency clocks/DCDC switchers, and check shielding on the chassis.";

    en["diag_cause_unknown_stability"] = "Static Stability Low (Unknown Cause) [STATIC_STABILITY_LOW_UNKNOWN_CAUSE]";
    en["diag_evidence_unknown_stability"] = "Static stability score is low (%1/100) but no root cause could be diagnosed with high confidence. CEP95: %2 m.";
    en["diag_action_unknown_stability"] = "Rerun test in a clear open-sky environment for 5 minutes, enable proprietary messages for hAcc/EPE/RF status, and compare against a Golden Device.";
    
    en["diag_sys_error_connect"] = "System Error: Could not connect to selected serial port!";
    en["diag_sys_error_device_info"] = "System Error: Could not connect to selected serial port to get device info!";
    en["terminal_clock_elapsed"] = "[SYSTEM] Clock: %1 seconds elapsed.";
    en["sat_col_sys"] = "SYS";
    en["sat_col_sv"] = "SV";
    en["sat_col_signal"] = "Signal";
    en["sat_col_cno"] = "C/N0";
    en["sat_col_elev"] = "Elev";
    en["sat_col_used"] = "Used";
    en["yes"] = "Yes";
    en["no"] = "No";

    en["diag_sat_cno_summary"] = "Satellite signal profile: Average C/N0 is %1 dB-Hz (%2).";
    en["diag_sat_elev_summary"] = "Elevation distribution: High (>30°): %1, Mid (15°-30°): %2, Low (<15°): %3.";
    en["diag_sat_elev_warn"] = "Warning: Too many low-elevation satellites (%1). High risk of multipath or obstruction!";
    en["cno_status_strong"] = "Strong";
    en["cno_status_normal"] = "Normal";
    en["cno_status_weak"] = "Weak";


    // Vietnamese
    QMap<QString, QString>& vi = m_translations["VI"];
    // MainWindow
    vi["title"] = "Thiết bị phân tích chất lượng GNSS RS232";
    vi["tab_dashboard"] = "📊 Bảng điều khiển";
    vi["tab_analysis"] = "📈 Phân tích & Báo cáo";
    vi["tab_settings"] = "⚙️ Cấu hình thiết lập";
    vi["tab_about"] = "ℹ️ Giới thiệu";
    vi["status_disconnected"] = "Đã ngắt kết nối";
    vi["status_idle"] = "Trạng thái rảnh";
    vi["status_running"] = "Đang kiểm thử...";
    vi["status_waiting_nmea"] = "Chờ nhận dữ liệu GNSS...";
    vi["status_testing"] = "Đang test: %1% (%2s/%3s)";
    vi["status_completed"] = "Hoàn thành: Điểm %1/100 (%2)";
    vi["status_aborted"] = "Đã hủy kiểm thử";
    vi["status_connected_virtual"] = "Đã kết nối (Giả lập ảo)";
    vi["status_connected_hardware"] = "Đã kết nối (Cổng COM cứng)";
    vi["about_group_title"] = "Thông tin phần mềm";
    vi["about_title"] = "Phần mềm hỗ trợ đánh giá tín hiệu GNSS";
    vi["about_description_label"] = "Mô tả:";
    vi["about_description_value"] = "Phần mềm hỗ trợ đánh giá tín hiệu GNSS";
    vi["about_author_label"] = "Tác giả:";
    vi["about_author_value"] = "Dũng Nguyễn";
    vi["about_email_label"] = "Email:";
    vi["about_email_value"] = "nguyentiendungqnvn@gmail.com";
    vi["about_version_label"] = "Phiên bản:";
    vi["about_version_value"] = "1.2.1";
    vi["about_time_label"] = "Thời gian:";
    vi["about_copyright_label"] = "Thông tin bản quyền:";
    vi["about_copyright_value"] = "Ban quyen (c) 2026 Dung Nguyen. Bao luu moi quyen.";
    vi["btn_user_guide"] = "Hướng dẫn sử dụng";
    vi["btn_close"] = "Đóng";
    vi["guide_file_missing"] = "Không tìm thấy tệp hướng dẫn sử dụng: %1\n\nVui lòng đảm bảo tệp này tồn tại trong thư mục ứng dụng.";

    // DashboardTab - Connection & Control
    vi["conn_control"] = "Kết nối & Điều khiển Kiểm thử";
    vi["lbl_com_port"] = "Cổng COM mặc định:";
    vi["lbl_connect_port"] = "Cổng COM:";
    vi["lbl_baudrate"] = "Baudrate mặc định:";
    vi["lbl_profile"] = "Profile mặc định:";
    vi["profile_auto"] = "Tự động nhận diện";
    vi["profile_nmea"] = "Chỉ NMEA";
    vi["duration_1m"] = "1 Phút (60 giây)";
    vi["duration_2m"] = "2 Phút (120 giây)";
    vi["duration_5m"] = "5 Phút (300 giây)";
    vi["lbl_duration"] = "Thời gian test mặc định (s):";
    vi["lbl_window_size"] = "Kích thước cửa sổ (s):";
    vi["lbl_nmea_cmd"] = "Lệnh kích hoạt NMEA:";
    vi["lbl_cno_target_profile"] = "Profile mục tiêu C/N0:";
    vi["lbl_cno_scoring_enabled"] = "Thuật toán C/N0 nâng cao:";
    vi["lbl_static_stability_profile"] = "Profile ổn định tĩnh:";
    vi["lbl_weather"] = "Điều kiện thời tiết:";
    vi["weather_unselected"] = "Chưa chọn";
    vi["weather_good"] = "Trời tốt";
    vi["weather_cloudy"] = "Mây mù";
    vi["weather_rain"] = "Mưa";
    vi["msg_weather_required"] = "Vui lòng chọn Điều kiện thời tiết trước khi bắt đầu bài kiểm thử.";
    vi["chk_static_test"] = "Kiểm thử vị trí tĩnh";
    vi["btn_connect"] = "Kết nối COM";
    vi["btn_connect_port"] = "Kết nối cổng COM";
    vi["btn_disconnect"] = "Ngắt kết nối";
    vi["btn_start"] = "Bắt đầu Test";
    vi["btn_abort"] = "Hủy Test";
    vi["btn_device_info"] = "Đọc TT Thiết bị";
    vi["vendor_auto"] = "Đang nhận diện...";
    vi["vendor_nmea"] = "NMEA chuẩn";
    vi["protocol_standard"] = "Giao thức chuẩn";

    // DashboardTab - Device Info
    vi["device_info"] = "Thông tin phần cứng thiết bị";
    vi["lbl_imei"] = "Mã IMEI:";
    vi["lbl_dev_type"] = "Loại thiết bị:";
    vi["lbl_firmware"] = "Firmware:";
    vi["lbl_gnss_vendor"] = "Hãng GNSS:";
    vi["lbl_gnss_module"] = "Module GNSS:";
    vi["lbl_gnss_protocol"] = "Giao thức GNSS:";

    // DashboardTab - Live GNSS
    vi["live_gnss"] = "Thông tin GNSS trực tiếp";
    vi["lbl_fix_mode"] = "Chế độ Fix:";
    vi["lbl_lat"] = "Vĩ độ:";
    vi["lbl_lon"] = "Kinh độ:";
    vi["lbl_alt"] = "Cao độ:";
    vi["lbl_svs"] = "Sử dụng / Nhìn thấy:";
    vi["lbl_dop"] = "HDOP / PDOP:";
    vi["lbl_accuracy"] = "Độ chính xác (m):";
    vi["lbl_motion"] = "Trạng thái di chuyển:";

    // DashboardTab - RS232 Link
    vi["rs232_link"] = "Thống kê liên kết RS232";
    vi["lbl_rx_bytes"] = "Số byte nhận RX:";
    vi["lbl_tx_bytes"] = "Số byte gửi TX:";
    vi["lbl_valid_msg"] = "Số bản tin hợp lệ:";
    vi["lbl_chk_err"] = "Lỗi Checksum:";
    vi["lbl_prs_err"] = "Lỗi Parser:";
    vi["lbl_gap_err"] = "Khoảng trống bản tin:";

    // DashboardTab - Miscellaneous
    vi["raw_terminal"] = "Dòng log dữ liệu RS232 trực tiếp";
    vi["sat_chart"] = "Chất lượng tín hiệu vệ tinh (C/N0)";
    vi["no_sat_data"] = "Chưa nhận được dữ liệu tín hiệu vệ tinh.";

    // Visual Tabs
    vi["tab_visual_bars"] = "📊 Cường độ";
    vi["tab_visual_skyplot"] = "🛰️ Bản đồ vệ tinh";
    vi["tab_visual_elev_bins"] = "📈 Phân tích góc ngẩng";

    // Elevation Bin Columns
    vi["elev_bin_col_bin"] = "Khoảng góc ngẩng";
    vi["elev_bin_col_tracked"] = "Nhìn thấy";
    vi["elev_bin_col_used"] = "Sử dụng";
    vi["elev_bin_col_good"] = "Tốt >=30";
    vi["elev_bin_col_median"] = "C/N₀ trung vị";
    vi["elev_bin_col_expected"] = "Kỳ vọng";
    vi["elev_bin_col_residual"] = "Độ lệch (Residual)";
    vi["elev_bin_col_qc"] = "Trạng thái QC";
    vi["qc_ignored"] = "Bỏ qua";
    vi["qc_reference"] = "Tham chiếu";
    vi["qc_used"] = "Áp dụng QC";

    // AnalysisTab - Quality Metrics
    vi["quality_metrics"] = "Các chỉ số đánh giá chất lượng";
    vi["metric_signal"] = "Chất lượng tín hiệu:";
    vi["metric_accuracy"] = "Độ chính xác định vị:";
    vi["metric_fix"] = "Độ ổn định Fix:";
    vi["metric_stability"] = "Độ ổn định tĩnh:";
    vi["metric_rf"] = "Tín hiệu RF & Anten:";
    vi["metric_cw_suppression"] = "CW Jamming\nIndicator:";
    vi["metric_noise_per_ms"] = "Mức độ\nnhiễu:";
    vi["metric_agc_monitor"] = "AGC:";
    vi["metric_serial"] = "Truyền thông RS232:";
    vi["gauge_pending"] = "ĐANG CHỜ";
    vi["gauge_running"] = "ĐANG TEST";

    vi["noise_ideal"] = "lý tưởng";
    vi["noise_very_clean"] = "rất sạch";
    vi["noise_normal"] = "bình thường";
    vi["noise_increased"] = "nhiễu tăng";
    vi["noise_poor"] = "môi trường RF xấu";
    vi["noise_tooltip"] = "Mức độ nhiễu (Noise per ms):\n- 0~40: Lý tưởng\n- 40~70: Rất sạch\n- 70~100: Bình thường\n- 100~150: Nhiễu tăng\n- >150: Môi trường RF xấu";

    // AnalysisTab - Diagnosis
    vi["diag_report"] = "Báo cáo của hệ thống phân tích chẩn đoán lỗi";
    vi["diag_cause"] = "Nguyên nhân nghi ngờ: %1";
    vi["diag_confidence"] = "Độ tin cậy: %1%";
    vi["diag_evidence"] = "Bằng chứng chính: %1";
    vi["diag_action"] = "Hành động khuyến nghị: %1";
    vi["diag_cause_none"] = "Không có";
    vi["diag_confidence_none"] = "--";
    vi["diag_evidence_none"] = "Chưa có đủ dữ liệu thu thập.";
    vi["diag_action_none"] = "Vui lòng kết nối thiết bị và chạy kiểm thử.";

    // AnalysisTab - Logs
    vi["log_outputs"] = "Dữ liệu đầu ra file log";
    vi["lbl_log_path"] = "Thư mục lưu log: Sẵn sàng";
    vi["lbl_log_path_val"] = "Thư mục lưu log: %1";
    vi["btn_open_logs"] = "Mở thư mục log";
    vi["btn_export_csv"] = "Xuất file báo cáo CSV";

    // AnalysisTab - Right tables
    vi["win_analysis"] = "Phân tích cửa sổ thời gian (Phân rã mỗi 30s)";
    vi["ev_log"] = "Nhật ký sự kiện phát sinh";

    // SettingsTab
    vi["serial_params"] = "Tham số kết nối cổng RS232";
    vi["score_weights"] = "Trọng số chấm điểm tổng thể";
    vi["weight_signal"] = "Trọng số chất lượng tín hiệu:";
    vi["weight_accuracy"] = "Trọng số độ chính xác:";
    vi["weight_fix"] = "Trọng số độ ổn định Fix:";
    vi["weight_stability"] = "Trọng số độ ổn định tĩnh:";
    vi["weight_rf"] = "Trọng số RF & Anten:";
    vi["weight_serial"] = "Trọng số cổng RS232:";
    vi["lbl_weights_sum"] = "Tổng các trọng số: %1";
    vi["btn_normalize"] = "Chuẩn hóa trọng số";
    vi["quality_limits"] = "Cấu hình chung & Giới hạn chất lượng";
    vi["log_dirs"] = "Thư mục đích lưu trữ log kiểm thử";
    vi["lbl_raw_dir"] = "Thư mục log raw:";
    vi["lbl_summary_dir"] = "Thư mục log summary:";
    vi["lbl_window_dir"] = "Thư mục log window:";
    vi["lbl_event_dir"] = "Thư mục log event:";
    vi["btn_reset"] = "Thiết lập lại mặc định";
    vi["btn_save"] = "Lưu cấu hình thiết lập";
    vi["lbl_language"] = "Ngôn ngữ / Language:";
    vi["cno_profile_single_gnss"] = "Một hệ GNSS";
    vi["cno_profile_multi_gnss_field"] = "Đa GNSS thực địa";
    vi["cno_profile_multi_gnss_open_sky_qc"] = "Đa GNSS ngoài trời thoáng QC";
    vi["cno_profile_multi_gnss_strict_lab"] = "Đa GNSS phòng lab nghiêm ngặt";
    vi["static_profile_open_sky_qc"] = "Ngoài trời thoáng (QC)";
    vi["static_profile_field_vehicle"] = "Thực địa / gắn xe";
    vi["win_analysis_header_1"] = "Cửa sổ";
    vi["win_analysis_header_2"] = "Thời gian";
    vi["win_analysis_header_3"] = "C/N0 TB";
    vi["win_analysis_header_4"] = "Vệ tinh (U/V)";
    vi["win_analysis_header_5"] = "Sai số hAcc (m)";
    vi["win_analysis_header_6"] = "HDOP";
    vi["win_analysis_header_7"] = "% Fix 3D";
    vi["win_analysis_header_8"] = "Cảnh báo RF";
    vi["win_analysis_header_9"] = "Điểm số";
    vi["event_header_1"] = "Thời điểm";
    vi["event_header_2"] = "Loại sự kiện";
    vi["event_header_3"] = "Mức độ";
    vi["event_header_4"] = "Chi tiết sự kiện";
    vi["msg_export_fail_title"] = "Xuất báo cáo thất bại";
    vi["msg_export_fail_text"] = "Không có dữ liệu kiểm thử để xuất báo cáo. Vui lòng chạy kiểm thử trước.";
    vi["msg_export_save_title"] = "Lưu báo cáo CSV";
    vi["msg_export_success_title"] = "Thành công";
    vi["msg_export_success_text"] = "Đã xuất báo cáo CSV thành công.";
    vi["msg_success_title"] = "Thành công";
    vi["msg_fail_title"] = "Thất bại";
    vi["msg_save_success"] = "Đã lưu cấu hình thiết lập thành công!";
    vi["msg_save_fail"] = "Lưu cấu hình thiết lập vào file config.json thất bại";
    vi["msg_confirm_reset_title"] = "Xác nhận";
    vi["msg_confirm_reset_text"] = "Bạn có chắc chắn muốn khôi phục cài đặt mặc định?";
    vi["lbl_data_bits"] = "Số bit dữ liệu (Data bits):";
    vi["lbl_parity_link"] = "Parity:";
    vi["lbl_stop_bits"] = "Số bit dừng (Stop bits):";
    vi["lbl_flow_control"] = "Điều khiển luồng (Flow):";

    // Event Log Types
    vi["ev_FIX_LOST"] = "Mất định vị GNSS.";
    vi["ev_FIX_RECOVERED"] = "Đã khôi phục định vị GNSS.";
    vi["ev_RF_WARNING"] = "Vượt ngưỡng cảnh báo nhiễu vô tuyến (Jamming).";
    vi["ev_RF_CRITICAL"] = "Phát hiện nhiễu vô tuyến nghiêm trọng!";
    vi["ev_ANTENNA_OPEN"] = "Cảnh báo hở mạch Anten (Open Circuit).";
    vi["ev_ANTENNA_SHORT"] = "Cảnh báo chập mạch Anten (Short Circuit)!";

    // Diagnosis Report
    vi["diag_cause_serial"] = "Lỗi kết nối cổng RS232";
    vi["diag_evidence_serial"] = "Điểm chất lượng truyền thông RS232 giảm xuống %1/100. Số gói tin sai Checksum là %2 và phát hiện %3 ngoại lệ phân tích cú pháp.";
    vi["diag_action_serial"] = "Kiểm tra bộ chuyển đổi RS232, các mối nối dây lỏng lẻo, kiểm tra cấu hình baudrate hoặc nhiễu điện từ ghép trên đường truyền TX/RX.";

    vi["diag_cause_rf"] = "Nhiễu tần số vô tuyến (RF Interference / Jamming)";
    vi["diag_evidence_rf"] = "Bộ giám sát anten phát hiện cảnh báo nhiễu vô tuyến nghiêm trọng. Số lần cảnh báo nhiễu là %1. Mức tín hiệu vệ tinh C/N0 trung bình giảm xuống còn %2 dB-Hz.";
    vi["diag_action_rf"] = "Kiểm tra lớp vỏ bọc chống nhiễu, các nguồn xung/DCDC nhiễu gần đó, và lọc nhiễu nguồn cấp cho bộ Anten tích cực.";

    vi["diag_cause_antenna"] = "Lỗi Anten tích cực (%1)";
    vi["diag_evidence_antenna"] = "Bộ giám sát điện áp Anten phát hiện trạng thái lỗi phần cứng. Số vệ tinh sử dụng trung bình: %1.";
    vi["diag_action_antenna"] = "Kiểm tra tính toàn vẹn của cáp anten, đường mạch RF trên bo mạch và điện áp cấp cho Anten (V_ANT).";

    vi["diag_cause_obstructed"] = "Tín hiệu GNSS yếu / Anten bị che khuất";
    vi["diag_evidence_obstructed"] = "Mức tín hiệu C/N0 trung bình quá thấp (%1 dB-Hz). Số vệ tinh sử dụng trung bình: %2. Tỷ lệ Fix 3D đạt %3%.";
    vi["diag_action_obstructed"] = "Đảm bảo thiết bị được đặt ở vị trí thoáng đãng (thấy trời), kiểm tra suy hao cáp truyền dẫn hoặc thay thế Anten có độ nhạy/độ lợi cao hơn.";

    vi["diag_cause_multipath"] = "Nhiễu phản xạ đa đường (Multipath)";
    vi["diag_evidence_multipath"] = "Mức tín hiệu C/N0 trung bình tốt (%1 dB-Hz) nhưng sai số định vị tĩnh CEP95 cao (%2 mét). Mức biến động vận tốc tĩnh đạt %3/100.";
    vi["diag_action_multipath"] = "Kiểm tra xem môi trường xung quanh có chướng ngại vật kim loại lớn hoặc tường bê tông phản xạ tín hiệu hay không.";

    vi["diag_cause_none"] = "Không phát hiện lỗi";
    vi["diag_evidence_none"] = "Tất cả các thông số tín hiệu GNSS, trạng thái Fix, sai số vị trí và đường truyền RS232 đều đạt tiêu chuẩn kỹ thuật tối ưu.";
    vi["diag_action_none"] = "Không cần điều chỉnh phần cứng. Thiết bị đã vượt qua bài kiểm tra thành công.";
    vi["diag_cause_static_low"] = "Độ ổn định tĩnh thấp";
    vi["diag_action_static_low"] = "Kiểm tra lại môi trường test tĩnh, vị trí đặt anten và bối cảnh chuyển động. Chỉ kết luận bài test tĩnh không hợp lệ khi có bằng chứng chuyển động độc lập ngoài dữ liệu GNSS.";
    vi["diag_ev_static_score"] = "Điểm độ ổn định tĩnh = %1/100 (%2).";
    vi["diag_ev_static_disabled"] = "Bài kiểm thử vị trí tĩnh đang bị tắt.";
    vi["diag_ev_cep95_penalty"] = "CEP95 = %1 m vượt ngưỡng lý tưởng %2 m, bị trừ %3 điểm.";
    vi["diag_ev_avg_speed_penalty"] = "Tốc độ tĩnh trung bình = %1 km/h vượt ngưỡng %2 km/h, bị trừ %3 điểm.";
    vi["diag_ev_max_speed_penalty"] = "Tốc độ tĩnh cực đại = %1 km/h vượt ngưỡng %2 km/h, bị trừ %3 điểm.";
    vi["diag_ev_fix_score"] = "Điểm độ ổn định Fix = %1/100.";
    vi["diag_ev_fix_ratio_penalty"] = "Tỷ lệ 3D Fix đạt %1% (không đạt 100%), bị trừ %2 điểm.";
    vi["diag_ev_fix_loss_penalty"] = "Mất Fix xảy ra %1 lần, bị trừ %2 điểm.";
    vi["diag_ev_fix_outage_penalty"] = "Thời gian mất Fix lâu nhất là %1 giây, bị trừ %2 điểm.";
    vi["diag_possible_weak_signal"] = "Nguyên nhân có thể: tín hiệu GNSS yếu (C/N0 trung bình = %1, số vệ tinh tốt = %2).";
    vi["diag_possible_multipath"] = "Nguyên nhân có thể: phản xạ đa đường (C/N0 vẫn dùng được nhưng vị trí tĩnh dao động lớn).";
    vi["diag_possible_geometry"] = "Nguyên nhân có thể: hình học vệ tinh kém (HDOP = %1).";
    vi["diag_possible_motion_or_jitter"] = "Có thể thiết bị di chuyển hoặc GNSS bị jitter: tốc độ tĩnh trung bình = %1 km/h, tốc độ tĩnh cực đại = %2 km/h. Không kết luận INVALID_STATIC_TEST chỉ từ tốc độ GNSS.";
    vi["diag_possible_rf"] = "Nguyên nhân có thể: phát hiện cảnh báo nhiễu RF/jamming (%1 cảnh báo, %2 mức nghiêm trọng).";
    vi["diag_possible_unknown"] = "Chưa xác định rõ nguyên nhân. Giữ kết luận STATIC_STABILITY_LOW và kiểm tra thêm môi trường, vị trí anten và điều kiện chuyển động.";

    // Additional Diagnosis Codes (Vietnamese)
    vi["diag_cause_data_quality_invalid"] = "Chất lượng dữ liệu không hợp lệ [DATA_QUALITY_INVALID]";
    vi["diag_evidence_data_quality_invalid"] = "Kết quả đánh giá có thể không đáng tin cậy. Điểm truyền thông đạt %1/100, Lỗi Checksum là %2, và số lỗi phân tích cú pháp là %3.";
    vi["diag_action_data_quality_invalid"] = "Kiểm tra cấu hình baudrate, cáp kết nối, bộ chuyển đổi RS232, các quy tắc parser và đồng bộ thời gian.";

    vi["diag_cause_system_rf_path_weak"] = "Đường truyền RF hệ thống yếu [SYSTEM_RF_PATH_WEAK]";
    vi["diag_evidence_system_rf_path_weak"] = "Tín hiệu bị suy hao mạnh trên nhiều hệ vệ tinh/dải tần. C/N0 trung bình %1 dB-Hz, mức tín hiệu góc cao thấp hơn mục tiêu.";
    vi["diag_action_system_rf_path_weak"] = "Kiểm tra anten, cáp/đầu nối RF, nguồn cấp cho anten tích cực, mạch phối hợp trở kháng RF, sơ đồ layout mạch RF, hoặc so sánh với thiết bị chuẩn Golden Device.";

    // Fuzzy logic translations (Vietnamese)
    vi["fuzzy_diag_header"] = "--- Chẩn đoán Logic Mờ ---";
    vi["fuzzy_antenna_health"] = "Sức khỏe Anten: %1";
    vi["fuzzy_position_quality"] = "Chất lượng định vị: %1";
    vi["fuzzy_external_interf"] = "Nhiễu ngoại vi: %1";
    vi["fuzzy_hint"] = "Gợi ý: %1";
    vi["fuzzy_val_good"] = "Tốt";
    vi["fuzzy_val_suspect"] = "Nghi ngờ";
    vi["fuzzy_val_fault"] = "Lỗi";
    vi["fuzzy_val_poor"] = "Kém";
    vi["fuzzy_val_marginal"] = "Trung bình";
    vi["fuzzy_val_severe"] = "Nghiêm trọng";
    vi["fuzzy_val_moderate"] = "Trung bình";
    vi["fuzzy_val_none"] = "Không";
    vi["fuzzy_val_indeterminate"] = "Không xác định";
    vi["fuzzy_val_masked"] = "Không xác định (bị che bởi nhiễu)";
    vi["fuzzy_val_na_dummy"] = "N/A (Không tải giả)";
    vi["fuzzy_hint_turn_off"] = "Tắt nguồn nhiễu (sạc tẩu/dashcam) rồi đo lại.";

    vi["diag_cause_high_elevation_weak"] = "Tín hiệu góc ngẩng cao yếu [HIGH_ELEVATION_SIGNAL_WEAK]";
    vi["diag_evidence_high_elevation_weak"] = "Cường độ C/N0 trung vị của các vệ tinh góc cao >= 60° rất yếu, chỉ đạt %1 dB-Hz, thấp hơn đáng kể so với ngưỡng kỳ vọng của profile hiện tại.";
    vi["diag_action_high_elevation_weak"] = "Kiểm tra tầm nhìn bầu trời trực tiếp phía trên anten. Kiểm tra độ lợi anten và vật cản che khuất đỉnh đầu.";

    vi["diag_cause_high_elevation_below_qc"] = "Tín hiệu góc cao dưới mức QC [HIGH_ELEVATION_BELOW_QC_EXPECTATION]";
    vi["diag_evidence_high_elevation_below_qc"] = "Cường độ C/N0 trung vị của các vệ tinh góc cao >= 60° chỉ đạt %1 dB-Hz, chưa đạt tiêu chuẩn phòng lab nghiêm ngặt (%2 dB-Hz).";
    vi["diag_action_high_elevation_below_qc"] = "Đảm bảo buồng hấp thụ sóng (shield chamber) tối ưu, hiệu chuẩn bộ phát tín hiệu RF hoặc kiểm tra nguồn nuôi anten tích cực.";

    vi["diag_cause_low_elevation_multipath"] = "Nhiễu đa đường góc thấp [LOW_ELEVATION_MULTIPATH_OR_NLOS]";
    vi["diag_evidence_low_elevation_multipath"] = "Tín hiệu góc ngẩng cao đạt mức tốt (trung vị %1 dB-Hz) nhưng vị trí tĩnh vẫn dao động lớn (CEP95: %2 m). Nguy cơ phản xạ đa đường/NLOS hoặc giản đồ hướng anten góc thấp kém.";
    vi["diag_action_low_elevation_multipath"] = "Đặt anten tránh xa tường bê tông, bề mặt kim loại hoặc các toà nhà phản xạ sóng tầm thấp. Đánh giá lại tỷ số trục (axial ratio)/độ lợi anten ở góc thấp.";

    vi["diag_cause_poor_geometry"] = "Hình học chùm vệ tinh kém [POOR_SATELLITE_GEOMETRY]";
    vi["diag_evidence_poor_geometry"] = "Độ chính xác định vị thấp nhưng cường độ tín hiệu vệ tinh vẫn tốt. Chỉ số HDOP đạt %1 (vượt ngưỡng lý tưởng 2.5), gây suy giảm độ chính xác định vị do hình học.";
    vi["diag_action_poor_geometry"] = "Chờ chùm vệ tinh di chuyển thay đổi cấu trúc hình học, hoặc đảm bảo anten có góc mở bầu trời rộng hơn để thu bắt các vệ tinh phân bố đều.";

    vi["diag_cause_rf_interference"] = "Nhiễu hoặc giả mạo RF [RF_INTERFERENCE_OR_JAMMING]";
    vi["diag_evidence_rf_interference"] = "Môi trường sóng RF bất thường. Phát hiện %1 cảnh báo nhiễu và %2 cảnh báo nghiêm trọng (Jamming). Mức tín hiệu C/N0 dao động mạnh.";
    vi["diag_action_rf_interference"] = "Tìm và cách ly các nguồn phát nhiễu cục bộ, kiểm tra các nguồn xung DCDC/mạch tạo dao động gần đó, và tăng cường bọc chống nhiễu vỏ máy.";

    vi["diag_cause_unknown_stability"] = "Độ ổn định tĩnh thấp (Chưa rõ nguyên nhân) [STATIC_STABILITY_LOW_UNKNOWN_CAUSE]";
    vi["diag_evidence_unknown_stability"] = "Điểm ổn định tĩnh thấp (%1/100) nhưng không có nguyên nhân gốc nào đủ độ tin cậy để kết luận. Sai số CEP95: %2 m.";
    vi["diag_action_unknown_stability"] = "Đo lại trong môi trường trời thoáng trong 5 phút, bật bản tin proprietary để phân tích chi tiết hAcc/EPE/RF status, và so sánh với thiết bị chuẩn.";
    
    vi["diag_sys_error_connect"] = "Lỗi hệ thống: Không thể kết nối tới cổng serial đã chọn!";
    vi["diag_sys_error_device_info"] = "Lỗi hệ thống: Không thể kết nối tới cổng serial đã chọn để đọc thông tin thiết bị!";
    vi["terminal_clock_elapsed"] = "[HỆ THỐNG] Đồng hồ: đã trôi qua %1 giây.";
    vi["sat_col_sys"] = "Hệ";
    vi["sat_col_sv"] = "SV";
    vi["sat_col_signal"] = "Tín hiệu";
    vi["sat_col_cno"] = "C/N0";
    vi["sat_col_elev"] = "Ngẩng";
    vi["sat_col_used"] = "Dùng";
    vi["yes"] = "Có";
    vi["no"] = "Không";

    vi["diag_sat_cno_summary"] = "Cường độ tín hiệu vệ tinh: C/N0 trung bình %1 dB-Hz (%2).";
    vi["diag_sat_elev_summary"] = "Phân bố góc ngẩng: Cao (>30°): %1, Trung bình (15°-30°): %2, Thấp (<15°): %3.";
    vi["diag_sat_elev_warn"] = "Cảnh báo: Quá nhiều vệ tinh góc ngẩng thấp (%1). Nguy cơ cao bị đa đường hoặc che khuất!";
    vi["cno_status_strong"] = "Mạnh";
    vi["cno_status_normal"] = "Bình thường";
    vi["cno_status_weak"] = "Yếu";
}

} // namespace GnssAnalyzer::Config
