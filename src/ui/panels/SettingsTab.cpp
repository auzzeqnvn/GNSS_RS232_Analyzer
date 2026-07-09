#include "ui/panels/SettingsTab.h"
#include "config/ConfigManager.h"
#include "serial/SerialPortManager.h"
#include "config/TranslationManager.h"
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QFormLayout>
#include <QFileDialog>
#include <QMessageBox>

namespace GnssAnalyzer::Ui {

SettingsTab::SettingsTab(QWidget* parent) : QWidget(parent) {
    setupUI();
    loadSettings();
    checkWeightsSum();
}

void SettingsTab::setupUI() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(15, 15, 15, 15);
    mainLayout->setSpacing(12);

    QGridLayout* grid = new QGridLayout();
    grid->setSpacing(15);

    // Group 1: Serial Connection Parameters
    m_grpSerial = new QGroupBox(this);
    QFormLayout* serialLay = new QFormLayout(m_grpSerial);
    serialLay->setSpacing(8);

    m_portCombo = new QComboBox(this);
    m_baudCombo = new QComboBox(this);
    m_baudCombo->addItems({"9600", "19200", "38400", "57600", "115200", "230400", "460800", "921600"});
    m_dataCombo = new QComboBox(this);
    m_dataCombo->addItems({"7", "8"});
    m_parityCombo = new QComboBox(this);
    m_parityCombo->addItems({"None", "Odd", "Even"});
    m_stopCombo = new QComboBox(this);
    m_stopCombo->addItems({"1", "2"});
    m_flowCombo = new QComboBox(this);
    m_flowCombo->addItems({"None", "Hardware", "Software"});

    m_lblPortTag = new QLabel(this);
    m_lblBaudTag = new QLabel(this);
    m_lblDataTag = new QLabel(this);
    m_lblParityTag = new QLabel(this);
    m_lblStopTag = new QLabel(this);
    m_lblFlowTag = new QLabel(this);

    serialLay->addRow(m_lblPortTag, m_portCombo);
    serialLay->addRow(m_lblBaudTag, m_baudCombo);
    serialLay->addRow(m_lblDataTag, m_dataCombo);
    serialLay->addRow(m_lblParityTag, m_parityCombo);
    serialLay->addRow(m_lblStopTag, m_stopCombo);
    serialLay->addRow(m_lblFlowTag, m_flowCombo);

    grid->addWidget(m_grpSerial, 0, 0);

    // Group 2: Score Weights
    m_grpWeights = new QGroupBox(this);
    QFormLayout* weightLay = new QFormLayout(m_grpWeights);
    weightLay->setSpacing(6);

    m_spinSignal = new QDoubleSpinBox(this);
    m_spinAccuracy = new QDoubleSpinBox(this);
    m_spinFix = new QDoubleSpinBox(this);
    m_spinStability = new QDoubleSpinBox(this);
    m_spinRf = new QDoubleSpinBox(this);

    QVector<QDoubleSpinBox*> spins = {m_spinSignal, m_spinAccuracy, m_spinFix, m_spinStability, m_spinRf};
    for (auto* spin : spins) {
        spin->setRange(0.0, 1.0);
        spin->setSingleStep(0.05);
        spin->setDecimals(2);
        connect(spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &SettingsTab::checkWeightsSum);
    }

    m_lblWeightsSum = new QLabel(this);
    m_lblWeightsSum->setStyleSheet("font-weight: bold; color: #10B981;");

    m_btnNormalize = new QPushButton(this);
    m_btnNormalize->setStyleSheet(
        "QPushButton {"
        "  background-color: #4B5563; color: white; padding: 4px 8px; border-radius: 4px; border: none; font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "  background-color: #6B7280;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #374151; padding-top: 6px; padding-left: 10px;"
        "}"
    );
    connect(m_btnNormalize, &QPushButton::clicked, this, &SettingsTab::handleNormalizeClicked);

    m_lblWeightSignalTag = new QLabel(this);
    m_lblWeightAccuracyTag = new QLabel(this);
    m_lblWeightFixTag = new QLabel(this);
    m_lblWeightStabilityTag = new QLabel(this);
    m_lblWeightRfTag = new QLabel(this);

    weightLay->addRow(m_lblWeightSignalTag, m_spinSignal);
    weightLay->addRow(m_lblWeightAccuracyTag, m_spinAccuracy);
    weightLay->addRow(m_lblWeightFixTag, m_spinFix);
    weightLay->addRow(m_lblWeightStabilityTag, m_spinStability);
    weightLay->addRow(m_lblWeightRfTag, m_spinRf);
    
    QHBoxLayout* wActionLay = new QHBoxLayout();
    wActionLay->addWidget(m_lblWeightsSum);
    wActionLay->addWidget(m_btnNormalize);
    weightLay->addRow(wActionLay);

    grid->addWidget(m_grpWeights, 0, 1);

    // Group 3: General Options & Language
    m_grpGeneral = new QGroupBox(this);
    QFormLayout* genLay = new QFormLayout(m_grpGeneral);
    genLay->setSpacing(8);

    m_profileCombo = new QComboBox(this);
    m_profileCombo->addItems({"auto", "nmea_only", "ublox", "quectel"});
    m_cnoTargetProfileCombo = new QComboBox(this);
    m_cnoTargetProfileCombo->addItem("single_gnss", "single_gnss");
    m_cnoTargetProfileCombo->addItem("multi_gnss_field", "multi_gnss_field");
    m_cnoTargetProfileCombo->addItem("multi_gnss_open_sky_qc", "multi_gnss_open_sky_qc");
    m_cnoTargetProfileCombo->addItem("multi_gnss_strict_lab", "multi_gnss_strict_lab");
    m_staticStabilityProfileCombo = new QComboBox(this);
    m_staticStabilityProfileCombo->addItem("open_sky_qc", "open_sky_qc");
    m_staticStabilityProfileCombo->addItem("field_vehicle", "field_vehicle");
    
    m_txtDuration = new QLineEdit(this);
    m_txtWindowSize = new QLineEdit(this);
    m_txtNmeaActivateCmd = new QLineEdit(this);
    m_txtNmeaActivateCmd->setPlaceholderText("e.g. $PQTMGNSSACTIVATE*22");

    m_langCombo = new QComboBox(this);
    m_langCombo->addItem("English (EN)", "EN");
    m_langCombo->addItem("Tiếng Việt (VI)", "VI");
    
    m_lblProfileTag = new QLabel(this);
    m_lblDurationTag = new QLabel(this);
    m_lblWindowSizeTag = new QLabel(this);
    m_lblNmeaActivateCmdTag = new QLabel(this);
    m_lblCnoTargetProfileTag = new QLabel(this);
    m_lblStaticStabilityProfileTag = new QLabel(this);
    m_lblLanguageTag = new QLabel(this);
    m_lblCnoScoringEnabledTag = new QLabel(this);
    m_chkCnoScoringEnabled = new QCheckBox(this);

    genLay->addRow(m_lblProfileTag, m_profileCombo);
    genLay->addRow(m_lblCnoScoringEnabledTag, m_chkCnoScoringEnabled);
    genLay->addRow(m_lblCnoTargetProfileTag, m_cnoTargetProfileCombo);
    genLay->addRow(m_lblStaticStabilityProfileTag, m_staticStabilityProfileCombo);
    genLay->addRow(m_lblDurationTag, m_txtDuration);
    genLay->addRow(m_lblWindowSizeTag, m_txtWindowSize);
    genLay->addRow(m_lblNmeaActivateCmdTag, m_txtNmeaActivateCmd);
    genLay->addRow(m_lblLanguageTag, m_langCombo);

    grid->addWidget(m_grpGeneral, 1, 0);

    // Group 4: Log Paths
    m_grpPaths = new QGroupBox(this);
    QGridLayout* logLay = new QGridLayout(m_grpPaths);
    logLay->setSpacing(8);

    m_txtRawDir = new QLineEdit(this);
    m_txtSummaryDir = new QLineEdit(this);
    m_txtWindowsDir = new QLineEdit(this);
    m_txtEventsDir = new QLineEdit(this);

    auto* btnRaw = new QPushButton("Browse...", this);
    auto* btnSum = new QPushButton("Browse...", this);
    auto* btnWin = new QPushButton("Browse...", this);
    auto* btnEv = new QPushButton("Browse...", this);

    connect(btnRaw, &QPushButton::clicked, this, &SettingsTab::browseRawDir);
    connect(btnSum, &QPushButton::clicked, this, &SettingsTab::browseSummaryDir);
    connect(btnWin, &QPushButton::clicked, this, &SettingsTab::browseWindowsDir);
    connect(btnEv, &QPushButton::clicked, this, &SettingsTab::browseEventsDir);

    m_lblRawDirTag = new QLabel(this);
    m_lblSummaryDirTag = new QLabel(this);
    m_lblWindowsDirTag = new QLabel(this);
    m_lblEventsDirTag = new QLabel(this);

    logLay->addWidget(m_lblRawDirTag, 0, 0);
    logLay->addWidget(m_txtRawDir, 0, 1);
    logLay->addWidget(btnRaw, 0, 2);

    logLay->addWidget(m_lblSummaryDirTag, 1, 0);
    logLay->addWidget(m_txtSummaryDir, 1, 1);
    logLay->addWidget(btnSum, 1, 2);

    logLay->addWidget(m_lblWindowsDirTag, 2, 0);
    logLay->addWidget(m_txtWindowsDir, 2, 1);
    logLay->addWidget(btnWin, 2, 2);

    logLay->addWidget(m_lblEventsDirTag, 3, 0);
    logLay->addWidget(m_txtEventsDir, 3, 1);
    logLay->addWidget(btnEv, 3, 2);

    grid->addWidget(m_grpPaths, 1, 1);

    mainLayout->addLayout(grid);

    // Bottom Action Buttons
    QHBoxLayout* actions = new QHBoxLayout();
    m_btnReset = new QPushButton(this);
    m_btnReset->setStyleSheet(
        "QPushButton {"
        "  background-color: #F3F4F6; border: 1px solid #D1D5DB; color: #374151; padding: 6px 12px; border-radius: 4px; font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "  background-color: #E5E7EB; border-color: #9CA3AF;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #D1D5DB; padding-top: 8px; padding-left: 14px;"
        "}"
    );

    m_btnSave = new QPushButton(this);
    m_btnSave->setStyleSheet(
        "QPushButton {"
        "  background-color: #2563EB; color: white; font-weight: bold; padding: 6px 12px; border-radius: 4px; border: none;"
        "}"
        "QPushButton:hover {"
        "  background-color: #3B82F6;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #1D4ED8; padding-top: 8px; padding-left: 14px;"
        "}"
    );

    connect(m_btnReset, &QPushButton::clicked, this, &SettingsTab::handleResetClicked);
    connect(m_btnSave, &QPushButton::clicked, this, &SettingsTab::handleSaveClicked);

    actions->addStretch();
    actions->addWidget(m_btnReset);
    actions->addWidget(m_btnSave);

    mainLayout->addLayout(actions);

    retranslateUi();
}

void SettingsTab::loadSettings() {
    // Populate COM ports list
    m_portCombo->clear();
    m_portCombo->addItems(Serial::SerialPortManager::instance().availablePorts());

    const auto& s = Config::ConfigManager::instance().settings();

    // Serial COM Port mapping selection
    int idx = m_portCombo->findText(s.serial.portName);
    if (idx != -1) m_portCombo->setCurrentIndex(idx);
    
    m_baudCombo->setCurrentText(QString::number(s.serial.baudRate));
    m_dataCombo->setCurrentText(QString::number(s.serial.dataBits));
    m_parityCombo->setCurrentText(s.serial.parity);
    m_stopCombo->setCurrentText(QString::number(s.serial.stopBits));
    m_flowCombo->setCurrentText(s.serial.flowControl);

    // Spinboxes Weights
    m_spinSignal->setValue(s.weights.signal);
    m_spinAccuracy->setValue(s.weights.accuracy);
    m_spinFix->setValue(s.weights.fix);
    m_spinStability->setValue(s.weights.stability);
    m_spinRf->setValue(s.weights.rf);

    m_profileCombo->setCurrentText(s.gnssProfile);
    m_chkCnoScoringEnabled->setChecked(s.cnoScoring.enabled);
    m_txtDuration->setText(QString::number(s.testDurationSeconds));
    m_txtWindowSize->setText(QString::number(s.windowSeconds));
    m_txtNmeaActivateCmd->setText(s.nmeaActivationCommand);
    int cnoProfileIdx = m_cnoTargetProfileCombo->findData(s.cnoScoring.availability.nTargetProfile);
    if (cnoProfileIdx != -1) m_cnoTargetProfileCombo->setCurrentIndex(cnoProfileIdx);
    int staticProfileIdx = m_staticStabilityProfileCombo->findData(s.staticStability.profile);
    if (staticProfileIdx != -1) m_staticStabilityProfileCombo->setCurrentIndex(staticProfileIdx);

    int langIdx = m_langCombo->findData(s.language);
    if (langIdx != -1) m_langCombo->setCurrentIndex(langIdx);

    // Paths
    m_txtRawDir->setText(s.logPaths.rawDir);
    m_txtSummaryDir->setText(s.logPaths.summaryDir);
    m_txtWindowsDir->setText(s.logPaths.windowsDir);
    m_txtEventsDir->setText(s.logPaths.eventsDir);
}

void SettingsTab::checkWeightsSum() {
    double sum = m_spinSignal->value() + m_spinAccuracy->value() + m_spinFix->value() + 
                 m_spinStability->value() + m_spinRf->value();

    using Config::TranslationManager;
    m_lblWeightsSum->setText(TranslationManager::instance().translate("lbl_weights_sum").arg(sum, 0, 'f', 2));

    if (std::abs(sum - 1.0) > 0.001) {
        m_lblWeightsSum->setStyleSheet("font-weight: bold; color: #F59E0B;");
    } else {
        m_lblWeightsSum->setStyleSheet("font-weight: bold; color: #10B981;");
    }
}

void SettingsTab::handleNormalizeClicked() {
    double sum = m_spinSignal->value() + m_spinAccuracy->value() + m_spinFix->value() + 
                 m_spinStability->value() + m_spinRf->value();

    if (sum == 0.0) return;

    m_spinSignal->setValue(m_spinSignal->value() / sum);
    m_spinAccuracy->setValue(m_spinAccuracy->value() / sum);
    m_spinFix->setValue(m_spinFix->value() / sum);
    m_spinStability->setValue(m_spinStability->value() / sum);
    m_spinRf->setValue(m_spinRf->value() / sum);

    checkWeightsSum();
}

QString SettingsTab::browseDirectory(const QString& title, QLineEdit* targetEdit) {
    QString dir = QFileDialog::getExistingDirectory(this, title, targetEdit->text(), QFileDialog::ShowDirsOnly);
    if (!dir.isEmpty()) {
        targetEdit->setText(dir);
    }
    return dir;
}

void SettingsTab::browseRawDir() { browseDirectory("Select Raw logs target folder", m_txtRawDir); }
void SettingsTab::browseSummaryDir() { browseDirectory("Select Summary logs target folder", m_txtSummaryDir); }
void SettingsTab::browseWindowsDir() { browseDirectory("Select Window logs target folder", m_txtWindowsDir); }
void SettingsTab::browseEventsDir() { browseDirectory("Select Event logs target folder", m_txtEventsDir); }

void SettingsTab::handleSaveClicked() {
    Config::AppSettings activeSettings = Config::ConfigManager::instance().settings();

    // Build Serial Settings
    activeSettings.serial.portName = m_portCombo->currentText();
    activeSettings.serial.baudRate = m_baudCombo->currentText().toInt();
    activeSettings.serial.dataBits = m_dataCombo->currentText().toInt();
    activeSettings.serial.parity = m_parityCombo->currentText();
    activeSettings.serial.stopBits = m_stopCombo->currentText().toInt();
    activeSettings.serial.flowControl = m_flowCombo->currentText();

    // Auto-normalize if sum != 1.0 before saving
    handleNormalizeClicked();

    // Build Weights Settings
    activeSettings.weights.signal = m_spinSignal->value();
    activeSettings.weights.accuracy = m_spinAccuracy->value();
    activeSettings.weights.fix = m_spinFix->value();
    activeSettings.weights.stability = m_spinStability->value();
    activeSettings.weights.rf = m_spinRf->value();
    activeSettings.weights.serial = 0.0; // Force RS232 Serial weight to 0.0

    // General Settings
    activeSettings.gnssProfile = m_profileCombo->currentText();
    activeSettings.cnoScoring.enabled = m_chkCnoScoringEnabled->isChecked();
    activeSettings.testDurationSeconds = m_txtDuration->text().toInt();
    activeSettings.windowSeconds = m_txtWindowSize->text().toInt();
    activeSettings.nmeaActivationCommand = m_txtNmeaActivateCmd->text();
    activeSettings.cnoScoring.availability.nTargetProfile = m_cnoTargetProfileCombo->currentData().toString();
    activeSettings.staticStability.profile = m_staticStabilityProfileCombo->currentData().toString();
    activeSettings.language = m_langCombo->currentData().toString();

    // Build paths Target folders
    activeSettings.logPaths.rawDir = m_txtRawDir->text();
    activeSettings.logPaths.summaryDir = m_txtSummaryDir->text();
    activeSettings.logPaths.windowsDir = m_txtWindowsDir->text();
    activeSettings.logPaths.eventsDir = m_txtEventsDir->text();

    Config::ConfigManager::instance().setSettings(activeSettings);
    Config::TranslationManager::instance().setLanguage(activeSettings.language);

    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();
    if (Config::ConfigManager::instance().saveConfig()) {
        QMessageBox::information(this, tm.translate("msg_success_title"), tm.translate("msg_save_success"));
    } else {
        QMessageBox::critical(this, tm.translate("msg_fail_title"), tm.translate("msg_save_fail"));
    }
}

void SettingsTab::handleResetClicked() {
    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();
    if (QMessageBox::question(this, tm.translate("msg_confirm_reset_title"), tm.translate("msg_confirm_reset_text")) == QMessageBox::Yes) {
        Config::ConfigManager::instance().resetToDefaults();
        loadSettings();
        checkWeightsSum();
    }
}

void SettingsTab::retranslateUi() {
    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();

    m_grpSerial->setTitle(tm.translate("serial_params"));
    m_lblPortTag->setText(tm.translate("lbl_com_port"));
    m_lblBaudTag->setText(tm.translate("lbl_baudrate"));
    m_lblDataTag->setText(tm.translate("lbl_data_bits"));
    m_lblParityTag->setText(tm.translate("lbl_parity_link"));
    m_lblStopTag->setText(tm.translate("lbl_stop_bits"));
    m_lblFlowTag->setText(tm.translate("lbl_flow_control"));

    m_grpWeights->setTitle(tm.translate("score_weights"));
    m_lblWeightSignalTag->setText(tm.translate("weight_signal"));
    m_lblWeightAccuracyTag->setText(tm.translate("weight_accuracy"));
    m_lblWeightFixTag->setText(tm.translate("weight_fix"));
    m_lblWeightStabilityTag->setText(tm.translate("weight_stability"));
    m_lblWeightRfTag->setText(tm.translate("weight_rf"));
    m_btnNormalize->setText(tm.translate("btn_normalize"));

    m_grpGeneral->setTitle(tm.translate("quality_limits"));
    m_lblProfileTag->setText(tm.translate("lbl_profile"));
    m_lblCnoScoringEnabledTag->setText(tm.translate("lbl_cno_scoring_enabled"));
    m_lblCnoTargetProfileTag->setText(tm.translate("lbl_cno_target_profile"));
    m_lblStaticStabilityProfileTag->setText(tm.translate("lbl_static_stability_profile"));
    m_lblDurationTag->setText(tm.translate("lbl_duration"));
    m_lblWindowSizeTag->setText(tm.translate("lbl_window_size"));
    m_lblNmeaActivateCmdTag->setText(tm.translate("lbl_nmea_cmd"));
    m_lblLanguageTag->setText(tm.translate("lbl_language"));

    m_cnoTargetProfileCombo->setItemText(0, tm.translate("cno_profile_single_gnss"));
    m_cnoTargetProfileCombo->setItemText(1, tm.translate("cno_profile_multi_gnss_field"));
    m_cnoTargetProfileCombo->setItemText(2, tm.translate("cno_profile_multi_gnss_open_sky_qc"));
    m_cnoTargetProfileCombo->setItemText(3, tm.translate("cno_profile_multi_gnss_strict_lab"));
    m_staticStabilityProfileCombo->setItemText(0, tm.translate("static_profile_open_sky_qc"));
    m_staticStabilityProfileCombo->setItemText(1, tm.translate("static_profile_field_vehicle"));

    m_grpPaths->setTitle(tm.translate("log_dirs"));
    m_lblRawDirTag->setText(tm.translate("lbl_raw_dir"));
    m_lblSummaryDirTag->setText(tm.translate("lbl_summary_dir"));
    m_lblWindowsDirTag->setText(tm.translate("lbl_window_dir"));
    m_lblEventsDirTag->setText(tm.translate("lbl_event_dir"));

    m_btnReset->setText(tm.translate("btn_reset"));
    m_btnSave->setText(tm.translate("btn_save"));

    checkWeightsSum();
}

} // namespace GnssAnalyzer::Ui
