#include "ui/panels/DashboardTab.h"
#include "serial/SerialPortManager.h"
#include "app/TestController.h"
#include "protocol/ProtocolDispatcher.h"
#include "config/TranslationManager.h"
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QPainter>
#include <QSignalBlocker>
#include <QScrollBar>
#include <QSet>
#include <QMessageBox>
#include <algorithm>

namespace GnssAnalyzer::Ui {

// --- SatelliteSignalChart implementation ---
SatelliteSignalChart::SatelliteSignalChart(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(180);
}

void SatelliteSignalChart::setSatellites(const QMap<int, Model::SatelliteInfo>& satellites) {
    m_satellites = satellites;
    update();
}

void SatelliteSignalChart::clearSatellites() {
    m_satellites.clear();
    update();
}

void SatelliteSignalChart::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Fill background
    painter.fillRect(rect(), QColor("#101524"));

    // Draw baseline
    int bottomY = height() - 30;
    painter.setPen(QPen(QColor("#26354D"), 2));
    painter.drawLine(15, bottomY, width() - 15, bottomY);

    if (m_satellites.isEmpty()) {
        painter.setPen(QColor("#6B7280"));
        painter.drawText(rect(), Qt::AlignCenter, "No satellite signal data received.");
        return;
    }

    int numSats = m_satellites.size();
    int availWidth = width() - 40;
    int colWidth = qMax(12, qMin(25, availWidth / numSats));
    int colGap = qMax(2, (availWidth - (numSats * colWidth)) / qMax(1, numSats - 1));

    QFont font = painter.font();
    font.setPointSize(7);
    painter.setFont(font);

    int idx = 0;
    for (auto it = m_satellites.cbegin(); it != m_satellites.cend(); ++it) {
        const auto& sat = it.value();

        int x = 20 + idx * (colWidth + colGap);

        bool isLost = (sat.cno <= 0.0);

        // --- Draw bar ---
        if (isLost) {
            // Satellite was visible last cycle but not seen now: draw a thin dimmed stub
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor("#2D3748"));
            painter.drawRect(x, bottomY - 4, colWidth, 4); // tiny stub at baseline
        } else {
            double scale = qBound(0.0, sat.cno / 55.0, 1.0);
            int barHeight = static_cast<int>((bottomY - 25) * scale);
            int y = bottomY - barHeight;

            QColor barColor = sat.usedInFix ? QColor("#10B981") : QColor("#6B7280");
            painter.setPen(Qt::NoPen);
            painter.setBrush(barColor);
            painter.drawRect(x, y, colWidth, barHeight);

            // C/N0 value on top of bar
            painter.setPen(QColor("#9CA3AF"));
            painter.drawText(QRect(x - 5, y - 16, colWidth + 10, 15),
                             Qt::AlignCenter, QString::number(sat.cno, 'f', 0));
        }

        // --- SV ID label below baseline ---
        QColor idColor = isLost ? QColor("#374151")                             // Very dim — out of view
                       : sat.usedInFix ? QColor("#F3F4F6") : QColor("#6B7280"); // Normal
        painter.setPen(idColor);
        QString idStr = QString("%1%2")
            .arg(sat.system == Model::GnssSystem::GPS ? "G"
               : sat.system == Model::GnssSystem::GLONASS ? "R"
               : sat.system == Model::GnssSystem::Galileo ? "E" : "B")
            .arg(sat.svId);
        painter.drawText(QRect(x - 10, bottomY + 4, colWidth + 20, 20), Qt::AlignCenter, idStr);

        idx++;
    }
}


// --- DashboardTab implementation ---
DashboardTab::DashboardTab(QWidget* parent) : QWidget(parent) {
    setupUI();
    refreshPorts();
    
    // Connect serial raw bytes direct output
    connect(&Serial::SerialPortManager::instance(), &Serial::SerialPortManager::rawBytesLogged,
            this, &DashboardTab::appendRawLogLine);
            
    // Update controls when connection status changes
    connect(&Serial::SerialPortManager::instance(), &Serial::SerialPortManager::connectionStatusChanged,
            this, [this](bool /*connected*/, bool /*simulating*/) {
                updateControlsState();
            });
}

void DashboardTab::setupUI() {
    QHBoxLayout* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // --- LEFT COLUMN: Connection & Stats ---
    QVBoxLayout* leftCol = new QVBoxLayout();
    leftCol->setSpacing(10);

    // 1. Connection Panel
    m_connBox = new QGroupBox(this);
    QFormLayout* connLayout = new QFormLayout(m_connBox);
    connLayout->setSpacing(6);

    m_portCombo = new QComboBox(this);
    m_baudCombo = new QComboBox(this);
    m_baudCombo->addItems({"9600", "19200", "38400", "57600", "115200", "230400", "460800", "921600"});
    m_baudCombo->setCurrentText("115200");

    m_profileCombo = new QComboBox(this);
    m_durationCombo = new QComboBox(this);
    m_weatherCombo = new QComboBox(this);
    
    const auto& s = Config::ConfigManager::instance().settings();
    m_weatherCombo->addItem(Config::TranslationManager::instance().translate("weather_unselected"), -1.0);
    m_weatherCombo->addItem(Config::TranslationManager::instance().translate("weather_good"), s.weatherAttenuation.goodDb);
    m_weatherCombo->addItem(Config::TranslationManager::instance().translate("weather_cloudy"), s.weatherAttenuation.cloudyDb);
    m_weatherCombo->addItem(Config::TranslationManager::instance().translate("weather_rain"), s.weatherAttenuation.rainDb);

    m_staticCheck = new QCheckBox(this);
    m_staticCheck->setChecked(true);

    m_btnConnect = new QPushButton(this);
    m_btnConnect->setStyleSheet(
        "QPushButton {"
        "  background-color: #2563EB; color: white; font-weight: bold; padding: 6px; border-radius: 4px; border: none;"
        "}"
        "QPushButton:hover {"
        "  background-color: #3B82F6;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #1D4ED8; padding-top: 8px; padding-left: 8px;"
        "}"
        "QPushButton:disabled {"
        "  background-color: #9CA3AF; color: #E5E7EB;"
        "}"
    );

    m_btnStart = new QPushButton(this);
    m_btnStart->setStyleSheet(
        "QPushButton {"
        "  background-color: #10B981; color: white; font-weight: bold; padding: 6px; border-radius: 4px; border: none;"
        "}"
        "QPushButton:hover {"
        "  background-color: #34D399;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #059669; padding-top: 8px; padding-left: 8px;"
        "}"
        "QPushButton:disabled {"
        "  background-color: #9CA3AF; color: #E5E7EB;"
        "}"
    );
    m_btnStart->setEnabled(false);
    
    m_btnAbort = new QPushButton(this);
    m_btnAbort->setStyleSheet(
        "QPushButton {"
        "  background-color: #DC2626; color: white; font-weight: bold; padding: 6px; border-radius: 4px; border: none;"
        "}"
        "QPushButton:hover {"
        "  background-color: #EF4444;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #B91C1C; padding-top: 8px; padding-left: 8px;"
        "}"
        "QPushButton:disabled {"
        "  background-color: #F3F4F6; color: #D1D5DB;"
        "}"
    );
    m_btnAbort->setEnabled(false);

    m_lblComPortTag = new QLabel(this);
    m_lblBaudrateTag = new QLabel(this);
    m_lblProfileTag = new QLabel(this);
    m_lblDurationTag = new QLabel(this);
    m_lblWeatherTag = new QLabel(this);

    connLayout->addRow(m_lblComPortTag, m_portCombo);
    connLayout->addRow(m_lblBaudrateTag, m_baudCombo);
    connLayout->addRow(m_lblProfileTag, m_profileCombo);
    connLayout->addRow(m_lblDurationTag, m_durationCombo);
    connLayout->addRow(m_lblWeatherTag, m_weatherCombo);
    connLayout->addRow(m_staticCheck);
    
    connLayout->addRow(m_btnConnect);
    
    QHBoxLayout* startStopLay = new QHBoxLayout();
    startStopLay->addWidget(m_btnStart);
    startStopLay->addWidget(m_btnAbort);
    connLayout->addRow(startStopLay);

    // Connect signals
    connect(m_btnConnect, &QPushButton::clicked, this, &DashboardTab::handleConnectClicked);
    connect(m_btnStart, &QPushButton::clicked, this, &DashboardTab::handleStartTestClicked);
    connect(m_btnAbort, &QPushButton::clicked, this, &DashboardTab::handleAbortClicked);
    connect(m_profileCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &DashboardTab::handleProfileChanged);

    leftCol->addWidget(m_connBox);

    // 2. Device Information Panel
    m_infoBox = new QGroupBox(this);
    QFormLayout* infoLayout = new QFormLayout(m_infoBox);
    infoLayout->setSpacing(6);

    m_lblImei = new QLabel("--", this);
    m_lblDeviceType = new QLabel("--", this);
    m_lblDeviceFw = new QLabel("--", this);
    m_lblGnssVendor = new QLabel("--", this);
    m_lblGnssModule = new QLabel("--", this);
    m_lblGnssProtocol = new QLabel("--", this);

    m_lblImeiTag = new QLabel(this);
    m_lblDeviceTypeTag = new QLabel(this);
    m_lblDeviceFwTag = new QLabel(this);
    m_lblGnssVendorTag = new QLabel(this);
    m_lblGnssModuleTag = new QLabel(this);
    m_lblGnssProtocolTag = new QLabel(this);

    infoLayout->addRow(m_lblImeiTag, m_lblImei);
    infoLayout->addRow(m_lblDeviceTypeTag, m_lblDeviceType);
    infoLayout->addRow(m_lblDeviceFwTag, m_lblDeviceFw);
    infoLayout->addRow(m_lblGnssVendorTag, m_lblGnssVendor);
    infoLayout->addRow(m_lblGnssModuleTag, m_lblGnssModule);
    infoLayout->addRow(m_lblGnssProtocolTag, m_lblGnssProtocol);

    m_btnGetDeviceInfo = new QPushButton(this);
    m_btnGetDeviceInfo->setStyleSheet(
        "QPushButton {"
        "  background-color: #1F2937; border: 1px solid #26354D; color: #F3F4F6; padding: 4px; border-radius: 4px; font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "  background-color: #374151; border-color: #3B82F6;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #111827; padding-top: 6px; padding-left: 6px;"
        "}"
    );
    m_btnGetDeviceInfo->setEnabled(true); // Always clickable
    infoLayout->addRow("", m_btnGetDeviceInfo);

    connect(m_btnGetDeviceInfo, &QPushButton::clicked, this, &DashboardTab::handleGetDeviceInfoClicked);

    leftCol->addWidget(m_infoBox);

    // 3. RS232 Link Quality Panel
    m_linkBox = new QGroupBox(this);
    QGridLayout* linkGrid = new QGridLayout(m_linkBox);
    linkGrid->setSpacing(8);

    m_lblRxBytes = new QLabel("0", this);
    m_lblTxBytes = new QLabel("0", this);
    m_lblValidMsg = new QLabel("0", this);
    m_lblChecksumErr = new QLabel("0", this);
    m_lblParserErr = new QLabel("0", this);
    m_lblGapErr = new QLabel("0", this);

    m_lblRxBytesTag = new QLabel(this);
    m_lblTxBytesTag = new QLabel(this);
    m_lblValidMsgTag = new QLabel(this);
    m_lblChecksumErrTag = new QLabel(this);
    m_lblParserErrTag = new QLabel(this);
    m_lblGapErrTag = new QLabel(this);

    linkGrid->addWidget(m_lblRxBytesTag, 0, 0);
    linkGrid->addWidget(m_lblRxBytes, 0, 1);
    linkGrid->addWidget(m_lblTxBytesTag, 0, 2);
    linkGrid->addWidget(m_lblTxBytes, 0, 3);
    
    linkGrid->addWidget(m_lblValidMsgTag, 1, 0);
    linkGrid->addWidget(m_lblValidMsg, 1, 1);
    linkGrid->addWidget(m_lblChecksumErrTag, 1, 2);
    linkGrid->addWidget(m_lblChecksumErr, 1, 3);

    linkGrid->addWidget(m_lblParserErrTag, 2, 0);
    linkGrid->addWidget(m_lblParserErr, 2, 1);
    linkGrid->addWidget(m_lblGapErrTag, 2, 2);
    linkGrid->addWidget(m_lblGapErr, 2, 3);

    leftCol->addWidget(m_linkBox);
    leftCol->addStretch();
    
    mainLayout->addLayout(leftCol, 1);

    // --- RIGHT COLUMN: Live GNSS, Chart, Raw Terminal ---
    QVBoxLayout* rightCol = new QVBoxLayout();
    rightCol->setSpacing(10);

    // 1. Live GNSS Panel
    m_liveBox = new QGroupBox(this);
    QGridLayout* liveGrid = new QGridLayout(m_liveBox);
    liveGrid->setSpacing(8);

    m_lblFixType = new QLabel("NO FIX", this);
    m_lblFixType->setStyleSheet("background-color: #EF4444; color: white; padding: 2px 8px; border-radius: 4px; font-weight: bold;");
    m_lblLat = new QLabel("--", this);
    m_lblLon = new QLabel("--", this);
    m_lblAlt = new QLabel("--", this);
    m_lblSvs = new QLabel("0 / 0", this);
    m_lblDop = new QLabel("-- / --", this);
    m_lblAcc = new QLabel("-- / --", this);
    m_lblMotion = new QLabel("--", this);

    m_lblFixTypeTag = new QLabel(this);
    m_lblSvsTag = new QLabel(this);
    m_lblLatTag = new QLabel(this);
    m_lblLonTag = new QLabel(this);
    m_lblAltTag = new QLabel(this);
    m_lblDopTag = new QLabel(this);
    m_lblAccTag = new QLabel(this);
    m_lblMotionTag = new QLabel(this);

    liveGrid->addWidget(m_lblFixTypeTag, 0, 0);
    liveGrid->addWidget(m_lblFixType, 0, 1);
    liveGrid->addWidget(m_lblSvsTag, 0, 2);
    liveGrid->addWidget(m_lblSvs, 0, 3);

    liveGrid->addWidget(m_lblLatTag, 1, 0);
    liveGrid->addWidget(m_lblLat, 1, 1);
    liveGrid->addWidget(m_lblLonTag, 1, 2);
    liveGrid->addWidget(m_lblLon, 1, 3);

    liveGrid->addWidget(m_lblAltTag, 2, 0);
    liveGrid->addWidget(m_lblAlt, 2, 1);
    liveGrid->addWidget(m_lblDopTag, 2, 2);
    liveGrid->addWidget(m_lblDop, 2, 3);

    liveGrid->addWidget(m_lblAccTag, 3, 0);
    liveGrid->addWidget(m_lblAcc, 3, 1);
    liveGrid->addWidget(m_lblMotionTag, 3, 2);
    liveGrid->addWidget(m_lblMotion, 3, 3);
    rightCol->addWidget(m_liveBox);

    // 2. Tab Widget for Visualizations (Signal Bars, Skyplot, Elevation Bins)
    m_visualTabs = new QTabWidget(this);
    
    // Tab 1: Signal Bars & List
    QWidget* tab1 = new QWidget(this);
    QVBoxLayout* tab1Lay = new QVBoxLayout(tab1);
    tab1Lay->setContentsMargins(4, 4, 4, 4);
    
    m_signalChart = new SatelliteSignalChart(this);
    tab1Lay->addWidget(m_signalChart);

    m_satelliteTable = new QTableWidget(this);
    m_satelliteTable->setColumnCount(6);
    m_satelliteTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_satelliteTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_satelliteTable->setFocusPolicy(Qt::NoFocus);
    m_satelliteTable->setAlternatingRowColors(true);
    m_satelliteTable->setSortingEnabled(false);
    m_satelliteTable->verticalHeader()->setVisible(false);
    m_satelliteTable->horizontalHeader()->setStretchLastSection(true);
    m_satelliteTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_satelliteTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_satelliteTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_satelliteTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_satelliteTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_satelliteTable->setMinimumHeight(180);
    tab1Lay->addWidget(m_satelliteTable, 1);
    
    // Tab 2: Skyplot
    m_skyplot = new SkyplotWidget(this);
    
    // Tab 3: Elevation Bins
    m_elevationTable = new QTableWidget(this);
    m_elevationTable->setColumnCount(8);
    m_elevationTable->setRowCount(5);
    m_elevationTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_elevationTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_elevationTable->setFocusPolicy(Qt::NoFocus);
    m_elevationTable->setAlternatingRowColors(true);
    m_elevationTable->verticalHeader()->setVisible(false);
    m_elevationTable->horizontalHeader()->setStretchLastSection(true);
    for (int col = 0; col < 7; ++col) {
        m_elevationTable->horizontalHeader()->setSectionResizeMode(col, QHeaderView::ResizeToContents);
    }
    
    // Set static bin names
    m_elevationTable->setItem(0, 0, new QTableWidgetItem("0–10°"));
    m_elevationTable->setItem(1, 0, new QTableWidgetItem("10–20°"));
    m_elevationTable->setItem(2, 0, new QTableWidgetItem("20–40°"));
    m_elevationTable->setItem(3, 0, new QTableWidgetItem("40–60°"));
    m_elevationTable->setItem(4, 0, new QTableWidgetItem("60–90°"));
    
    m_visualTabs->addTab(tab1, "");
    m_visualTabs->addTab(m_skyplot, "");
    m_visualTabs->addTab(m_elevationTable, "");
    
    rightCol->addWidget(m_visualTabs);

    // 3. Raw Log Terminal
    m_termBox = new QGroupBox(this);
    QVBoxLayout* termLay = new QVBoxLayout(m_termBox);
    termLay->setContentsMargins(4, 4, 4, 4);

    m_terminal = new QPlainTextEdit(this);
    m_terminal->setReadOnly(true);
    m_terminal->setStyleSheet("background-color: #05070B; color: #A7F3D0; font-family: 'JetBrains Mono', monospace; font-size: 10px;");
    termLay->addWidget(m_terminal);

    rightCol->addWidget(m_termBox, 1);

    mainLayout->addLayout(rightCol, 2);

    retranslateUi();
}

void DashboardTab::retranslateUi() {
    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();

    m_connBox->setTitle(tm.translate("conn_control"));
    m_lblComPortTag->setText(tm.translate("lbl_connect_port"));
    m_lblBaudrateTag->setText(tm.translate("lbl_baudrate"));
    m_lblProfileTag->setText(tm.translate("lbl_profile"));
    m_lblDurationTag->setText(tm.translate("lbl_duration"));
    m_lblWeatherTag->setText(tm.translate("lbl_weather"));
    m_staticCheck->setText(tm.translate("chk_static_test"));

    int currentDurationIdx = m_durationCombo->currentIndex();
    m_durationCombo->clear();
    m_durationCombo->addItem(tm.translate("duration_1m"), 60);
    m_durationCombo->addItem(tm.translate("duration_2m"), 120);
    m_durationCombo->addItem(tm.translate("duration_5m"), 300);
    if (currentDurationIdx != -1) {
        m_durationCombo->setCurrentIndex(currentDurationIdx);
    }

    int currentWeatherIdx = m_weatherCombo->currentIndex();
    m_weatherCombo->clear();
    const auto& s = Config::ConfigManager::instance().settings();
    m_weatherCombo->addItem(tm.translate("weather_unselected"), -1.0);
    m_weatherCombo->addItem(tm.translate("weather_good"), s.weatherAttenuation.goodDb);
    m_weatherCombo->addItem(tm.translate("weather_cloudy"), s.weatherAttenuation.cloudyDb);
    m_weatherCombo->addItem(tm.translate("weather_rain"), s.weatherAttenuation.rainDb);
    if (currentWeatherIdx != -1) {
        m_weatherCombo->setCurrentIndex(currentWeatherIdx);
    }

    int currentProfileIdx = m_profileCombo->currentIndex();
    m_profileCombo->clear();
    m_profileCombo->addItem(tm.translate("profile_auto"), "auto");
    m_profileCombo->addItem(tm.translate("profile_nmea"), "nmea_only");
    m_profileCombo->addItem("u-blox", "ublox");
    m_profileCombo->addItem("Quectel", "quectel");
    if (currentProfileIdx != -1) {
        m_profileCombo->setCurrentIndex(currentProfileIdx);
    }

    // Connect button text depends on connection status
    bool connected = Serial::SerialPortManager::instance().isConnected();
    if (connected) {
        m_btnConnect->setText(tm.translate("btn_disconnect"));
    } else {
        m_btnConnect->setText(tm.translate("btn_connect_port"));
    }

    m_btnStart->setText(tm.translate("btn_start"));
    m_btnAbort->setText(tm.translate("btn_abort"));
    m_btnGetDeviceInfo->setText(tm.translate("btn_device_info"));

    m_infoBox->setTitle(tm.translate("device_info"));
    m_lblImeiTag->setText(tm.translate("lbl_imei"));
    m_lblDeviceTypeTag->setText(tm.translate("lbl_dev_type"));
    m_lblDeviceFwTag->setText(tm.translate("lbl_firmware"));
    m_lblGnssVendorTag->setText(tm.translate("lbl_gnss_vendor"));
    m_lblGnssModuleTag->setText(tm.translate("lbl_gnss_module"));
    m_lblGnssProtocolTag->setText(tm.translate("lbl_gnss_protocol"));

    m_linkBox->setTitle(tm.translate("rs232_link"));
    m_lblRxBytesTag->setText(tm.translate("lbl_rx_bytes"));
    m_lblTxBytesTag->setText(tm.translate("lbl_tx_bytes"));
    m_lblValidMsgTag->setText(tm.translate("lbl_valid_msg"));
    m_lblChecksumErrTag->setText(tm.translate("lbl_chk_err"));
    m_lblParserErrTag->setText(tm.translate("lbl_prs_err"));
    m_lblGapErrTag->setText(tm.translate("lbl_gap_err"));

    m_liveBox->setTitle(tm.translate("live_gnss"));
    m_lblFixTypeTag->setText(tm.translate("lbl_fix_mode"));
    m_lblSvsTag->setText(tm.translate("lbl_svs"));
    m_lblLatTag->setText(tm.translate("lbl_lat"));
    m_lblLonTag->setText(tm.translate("lbl_lon"));
    m_lblAltTag->setText(tm.translate("lbl_alt"));
    m_lblDopTag->setText(tm.translate("lbl_dop"));
    m_lblAccTag->setText(tm.translate("lbl_accuracy"));
    m_lblMotionTag->setText(tm.translate("lbl_motion"));

    m_visualTabs->setTabText(0, tm.translate("tab_visual_bars"));
    m_visualTabs->setTabText(1, tm.translate("tab_visual_skyplot"));
    m_visualTabs->setTabText(2, tm.translate("tab_visual_elev_bins"));

    m_satelliteTable->setHorizontalHeaderLabels({
        tm.translate("sat_col_sys"),
        tm.translate("sat_col_sv"),
        tm.translate("sat_col_signal"),
        tm.translate("sat_col_cno"),
        tm.translate("sat_col_elev"),
        tm.translate("sat_col_used")
    });

    m_elevationTable->setHorizontalHeaderLabels({
        tm.translate("elev_bin_col_bin"),
        tm.translate("elev_bin_col_tracked"),
        tm.translate("elev_bin_col_used"),
        tm.translate("elev_bin_col_good"),
        tm.translate("elev_bin_col_median"),
        tm.translate("elev_bin_col_expected"),
        tm.translate("elev_bin_col_residual"),
        tm.translate("elev_bin_col_qc")
    });

    m_termBox->setTitle(tm.translate("raw_terminal"));
}

void DashboardTab::refreshPorts() {
    m_portCombo->clear();
    m_portCombo->addItems(Serial::SerialPortManager::instance().availablePorts());
}

void DashboardTab::handleConnectClicked() {
    bool connected = Serial::SerialPortManager::instance().isConnected();
    if (connected) {
        // Disconnect
        App::TestController::instance().abortTest(); // Stop test if running
        Serial::SerialPortManager::instance().disconnectPort();
    } else {
        // Connect
        Config::SerialConfig serialCfg;
        serialCfg.portName = m_portCombo->currentText();
        serialCfg.baudRate = m_baudCombo->currentText().toInt();

        const auto& s = Config::ConfigManager::instance().settings();
        serialCfg.dataBits = s.serial.dataBits;
        serialCfg.parity = s.serial.parity;
        serialCfg.stopBits = s.serial.stopBits;
        serialCfg.flowControl = s.serial.flowControl;

        if (!Serial::SerialPortManager::instance().connectPort(serialCfg)) {
            m_terminal->appendPlainText(Config::TranslationManager::instance().translate("diag_sys_error_connect"));
        }
    }
    updateControlsState();
}

void DashboardTab::handleStartTestClicked() {
    // Check if weather is selected
    if (m_weatherCombo->currentIndex() == 0 || m_weatherCombo->currentData().toDouble() < 0.0) {
        QMessageBox::warning(this, "GNSS Analyzer", Config::TranslationManager::instance().translate("msg_weather_required"));
        return;
    }

    // Apply configuration values
    const auto& s = Config::ConfigManager::instance().settings();
    Config::AppSettings activeSettings = s;
    activeSettings.testDurationSeconds = m_durationCombo->currentData().toInt();
    
    QString pType = "auto";
    if (m_profileCombo->currentIndex() == 1) pType = "nmea_only";
    else if (m_profileCombo->currentIndex() == 2) pType = "ublox";
    else if (m_profileCombo->currentIndex() == 3) pType = "quectel";
    activeSettings.gnssProfile = pType;
    activeSettings.staticPositionTest = m_staticCheck->isChecked();
    activeSettings.activeWeatherAttenuationDb = m_weatherCombo->currentData().toDouble();

    Config::ConfigManager::instance().setSettings(activeSettings);

    // Clear chart so stale data from previous session is wiped on new test
    m_signalChart->clearSatellites();
    m_skyplot->clearSatellites();
    m_satelliteRowByKey.clear();
    if (m_satelliteTable) {
        m_satelliteTable->setRowCount(0);
    }
    if (m_elevationTable) {
        for (int r = 0; r < 5; ++r) {
            for (int c = 1; c < 8; ++c) {
                auto* item = m_elevationTable->item(r, c);
                if (item) item->setText("");
            }
        }
    }

    App::TestController::instance().startTest();
    updateControlsState();
}

void DashboardTab::handleAbortClicked() {
    App::TestController::instance().abortTest();
    updateControlsState();
}

void DashboardTab::handleProfileChanged(int index) {
    // Map text labels
    if (index == 0) {
        m_lblGnssVendor->setText("Auto Detecting...");
        m_lblGnssModule->setText("--");
    } else if (index == 1) {
        m_lblGnssVendor->setText("Standard NMEA");
        m_lblGnssModule->setText("Standard Protocol");
    } else if (index == 2) {
        m_lblGnssVendor->setText("u-blox");
        m_lblGnssModule->setText("M8/M9/M10 Series");
    } else if (index == 3) {
        m_lblGnssVendor->setText("Quectel");
        m_lblGnssModule->setText("LCxx / LGxx Series");
    }
}

void DashboardTab::handleGetDeviceInfoClicked() {
    // If not connected, connect first
    if (!Serial::SerialPortManager::instance().isConnected()) {
        Config::SerialConfig serialCfg;
        serialCfg.portName = m_portCombo->currentText();
        serialCfg.baudRate = m_baudCombo->currentText().toInt();
        const auto& s = Config::ConfigManager::instance().settings();
        serialCfg.dataBits = s.serial.dataBits;
        serialCfg.parity = s.serial.parity;
        serialCfg.stopBits = s.serial.stopBits;
        serialCfg.flowControl = s.serial.flowControl;

        if (!Serial::SerialPortManager::instance().connectPort(serialCfg)) {
            m_terminal->appendPlainText(Config::TranslationManager::instance().translate("diag_sys_error_device_info"));
            return;
        }
    }

    // Send query command
    QString dateStr = QDateTime::currentDateTime().toString("ddMMyy");
    QString cmd = "READ01" + dateStr + "#";
    Serial::SerialPortManager::instance().writeCommand(cmd);
}

void DashboardTab::setRunningState(bool /*running*/) {
    updateControlsState();
}

void DashboardTab::updateControlsState() {
    bool connected = Serial::SerialPortManager::instance().isConnected();
    bool running = (App::TestController::instance().phase() == App::TestPhase::Running || 
                    App::TestController::instance().phase() == App::TestPhase::Starting);

    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();
    if (connected) {
        m_btnConnect->setText(tm.translate("btn_disconnect"));
        m_btnConnect->setStyleSheet(
            "QPushButton {"
            "  background-color: #4B5563; color: white; font-weight: bold; padding: 6px; border-radius: 4px; border: none;"
            "}"
            "QPushButton:hover {"
            "  background-color: #6B7280;"
            "}"
            "QPushButton:pressed {"
            "  background-color: #374151; padding-top: 8px; padding-left: 8px;"
            "}"
            "QPushButton:disabled {"
            "  background-color: #9CA3AF; color: #E5E7EB;"
            "}"
        );
    } else {
        m_btnConnect->setText(tm.translate("btn_connect_port"));
        m_btnConnect->setStyleSheet(
            "QPushButton {"
            "  background-color: #2563EB; color: white; font-weight: bold; padding: 6px; border-radius: 4px; border: none;"
            "}"
            "QPushButton:hover {"
            "  background-color: #3B82F6;"
            "}"
            "QPushButton:pressed {"
            "  background-color: #1D4ED8; padding-top: 8px; padding-left: 8px;"
            "}"
            "QPushButton:disabled {"
            "  background-color: #9CA3AF; color: #E5E7EB;"
            "}"
        );
    }

    m_btnConnect->setEnabled(!running);
    m_btnStart->setEnabled(connected && !running);
    m_btnAbort->setEnabled(running);
    
    m_portCombo->setEnabled(!connected && !running);
    m_baudCombo->setEnabled(!connected && !running);
    m_profileCombo->setEnabled(!running);
    m_durationCombo->setEnabled(!running);
    m_staticCheck->setEnabled(!running);
    m_btnGetDeviceInfo->setEnabled(true);
}

void DashboardTab::updateSnapshot(const Model::GnssSnapshot& snapshot) {
    // 1. Devices info
    if (snapshot.device.valid) {
        m_lblImei->setText(snapshot.device.imei);
        m_lblDeviceType->setText(snapshot.device.deviceType);
        m_lblDeviceFw->setText(snapshot.device.deviceFirmware);
    }
    
    // 2. GNSS info
    if (!snapshot.gnssModule.vendor.isEmpty() && snapshot.gnssModule.vendor != "--") {
        m_lblGnssVendor->setText(snapshot.gnssModule.vendor);
        m_lblGnssModule->setText(snapshot.gnssModule.moduleName);
        m_lblGnssProtocol->setText(snapshot.gnssModule.protocolVersion);
    }

    // 3. Live values
    m_lblLat->setText(snapshot.fixState.latitude != 0.0 ? QString::number(snapshot.fixState.latitude, 'f', 6) : "--");
    m_lblLon->setText(snapshot.fixState.longitude != 0.0 ? QString::number(snapshot.fixState.longitude, 'f', 6) : "--");
    m_lblAlt->setText(snapshot.fixState.altitude != 0.0 ? QString("%1 m").arg(snapshot.fixState.altitude, 0, 'f', 1) : "--");
    m_lblSvs->setText(QString("%1 / %2").arg(snapshot.fixState.svsUsed).arg(snapshot.fixState.svsVisible));
    m_lblDop->setText(QString("%1 / %2").arg(QString::number(snapshot.fixState.hdop, 'f', 1)).arg(QString::number(snapshot.fixState.pdop, 'f', 1)));
    
    QString hAccStr = snapshot.fixState.hasAccuracy ? QString("%1 m").arg(snapshot.fixState.hAcc, 0, 'f', 2) : "--";
    QString vAccStr = snapshot.fixState.hasAccuracy ? QString("%1 m").arg(snapshot.fixState.vAcc, 0, 'f', 2) : "--";
    m_lblAcc->setText(QString("%1 / %2").arg(hAccStr, vAccStr));
    m_lblMotion->setText(QString("%1 km/h / %2°").arg(QString::number(snapshot.fixState.speed, 'f', 1)).arg(QString::number(snapshot.fixState.heading, 'f', 0)));

    // Fix badge
    if (snapshot.fixState.fixValid) {
        m_lblFixType->setText(snapshot.fixState.fixType == Model::FixType::Fix3D ? "3D FIX" : "2D FIX");
        m_lblFixType->setStyleSheet("background-color: #10B981; color: white; padding: 2px 8px; border-radius: 4px; font-weight: bold;");
    } else {
        m_lblFixType->setText("NO FIX");
        m_lblFixType->setStyleSheet("background-color: #EF4444; color: white; padding: 2px 8px; border-radius: 4px; font-weight: bold;");
    }

    // 4. RS232 metrics
    m_lblRxBytes->setText(QString::number(snapshot.serial.rxBytes));
    m_lblTxBytes->setText(QString::number(snapshot.serial.txBytes));
    m_lblValidMsg->setText(QString::number(snapshot.serial.validNmeaCount));
    m_lblChecksumErr->setText(QString::number(snapshot.serial.invalidChecksumCount));
    m_lblParserErr->setText(QString::number(snapshot.serial.parserErrorCount));
    m_lblGapErr->setText(QString::number(snapshot.serial.messageGapCount));

    // 5. Signals bar graph update
    m_signalChart->setSatellites(snapshot.satellites);
    m_skyplot->setSatellites(snapshot.satellites);
    updateSatelliteTable(snapshot.satellites);
    updateElevationTable(snapshot.satellites);
}

void DashboardTab::updateTestTimer(int elapsedSec, int /*targetSec*/) {
    if (elapsedSec % 30 == 0 && elapsedSec > 0) {
        m_terminal->appendPlainText(Config::TranslationManager::instance().translate("terminal_clock_elapsed").arg(elapsedSec));
    }
}

void DashboardTab::appendRawLogLine(const QByteArray& data, bool isRx) {
    QString direction = isRx ? "RX" : "TX";
    QString line = QString("[%1] %2").arg(direction, QString::fromUtf8(data).trimmed());
    
    m_terminal->appendPlainText(line);

    // Prevent memory creep in terminal log widget
    if (m_terminal->blockCount() > 200) {
        QTextCursor cursor = m_terminal->textCursor();
        cursor.movePosition(QTextCursor::Start);
        cursor.select(QTextCursor::BlockUnderCursor);
        cursor.removeSelectedText();
        cursor.deleteChar(); // Remove the extra newline
    }
    
    // Auto scroll down
    m_terminal->verticalScrollBar()->setValue(m_terminal->verticalScrollBar()->maximum());
}

QString DashboardTab::satelliteKey(const Model::SatelliteInfo& sat) const {
    return QString("%1:%2")
        .arg(static_cast<int>(sat.system))
        .arg(sat.svId);
}

QString DashboardTab::satelliteSystemLabel(Model::GnssSystem system) const {
    switch (system) {
    case Model::GnssSystem::GPS:
        return "GPS";
    case Model::GnssSystem::GLONASS:
        return "GLO";
    case Model::GnssSystem::Galileo:
        return "GAL";
    case Model::GnssSystem::BeiDou:
        return "BDS";
    default:
        return "UNK";
    }
}

QTableWidgetItem* DashboardTab::ensureSatelliteItem(int row, int column) {
    auto* item = m_satelliteTable->item(row, column);
    if (!item) {
        item = new QTableWidgetItem();
        m_satelliteTable->setItem(row, column, item);
    }
    return item;
}

void DashboardTab::updateSatelliteTable(const QMap<int, Model::SatelliteInfo>& satellites) {
    if (!m_satelliteTable) {
        return;
    }

    QList<Model::SatelliteInfo> sortedSatellites = satellites.values();
    std::sort(sortedSatellites.begin(), sortedSatellites.end(),
              [](const Model::SatelliteInfo& lhs, const Model::SatelliteInfo& rhs) {
                  if (lhs.system != rhs.system) {
                      return static_cast<int>(lhs.system) < static_cast<int>(rhs.system);
                  }
                  return lhs.svId < rhs.svId;
              });

    QSet<QString> seenKeys;
    QSignalBlocker blocker(m_satelliteTable);

    for (const auto& sat : sortedSatellites) {
        const QString key = satelliteKey(sat);
        seenKeys.insert(key);

        int row = -1;
        auto it = m_satelliteRowByKey.constFind(key);
        if (it == m_satelliteRowByKey.cend()) {
            row = m_satelliteTable->rowCount();
            m_satelliteTable->insertRow(row);
            m_satelliteRowByKey.insert(key, row);
        } else {
            row = it.value();
        }

        const QString cnoText = sat.cno > 0.0 ? QString::number(sat.cno, 'f', 1) : "--";
        const QString elevText = sat.elevation > 0.0 ? QString::number(sat.elevation, 'f', 0) + QChar(176) : "--";
        const QString usedText = sat.usedInFix ? Config::TranslationManager::instance().translate("yes")
                                               : Config::TranslationManager::instance().translate("no");

        auto updateCell = [&](int column, const QString& text) {
            auto* item = ensureSatelliteItem(row, column);
            if (item->text() != text) {
                item->setText(text);
            }
            return item;
        };

        auto* systemItem = updateCell(0, satelliteSystemLabel(sat.system));
        systemItem->setData(Qt::UserRole, key);
        updateCell(1, QString::number(sat.svId));
        updateCell(2, sat.signalName.isEmpty() ? "--" : sat.signalName);
        updateCell(3, cnoText);
        updateCell(4, elevText);
        updateCell(5, usedText);

        const QColor foreground = sat.cno <= 0.0 ? QColor("#6B7280")
                                 : sat.usedInFix ? QColor("#F3F4F6")
                                                 : QColor("#D1D5DB");
        const QColor accent = sat.usedInFix ? QColor("#123C2F")
                             : sat.cno <= 0.0 ? QColor("#1F2937")
                                              : QColor("#111827");

        for (int column = 0; column < m_satelliteTable->columnCount(); ++column) {
            auto* item = ensureSatelliteItem(row, column);
            item->setForeground(foreground);
            item->setBackground(accent);
            item->setTextAlignment((column == 2) ? Qt::AlignLeft | Qt::AlignVCenter
                                                 : Qt::AlignCenter);
        }
    }

    QList<QPair<int, QString>> staleRows;
    for (auto it = m_satelliteRowByKey.cbegin(); it != m_satelliteRowByKey.cend(); ++it) {
        if (!seenKeys.contains(it.key())) {
            staleRows.append(qMakePair(it.value(), it.key()));
        }
    }

    std::sort(staleRows.begin(), staleRows.end(),
              [](const auto& lhs, const auto& rhs) { return lhs.first > rhs.first; });
    for (const auto& stale : staleRows) {
        m_satelliteTable->removeRow(stale.first);
    }

    if (!staleRows.isEmpty()) {
        m_satelliteRowByKey.clear();
        for (int row = 0; row < m_satelliteTable->rowCount(); ++row) {
            auto* item = m_satelliteTable->item(row, 0);
            if (item) {
                const QString key = item->data(Qt::UserRole).toString();
                if (!key.isEmpty()) {
                    m_satelliteRowByKey.insert(key, row);
                }
            }
        }
    }
}

void DashboardTab::updateElevationTable(const QMap<int, Model::SatelliteInfo>& satellites) {
    if (!m_elevationTable) return;

    const auto& s = Config::ConfigManager::instance().settings();
    QString profileName = s.staticStability.profile;
    QVector<Config::ElevationBinConfig> profileBins;
    if (s.cnoScoring.elevationBinsByProfile.contains(profileName)) {
        profileBins = s.cnoScoring.elevationBinsByProfile.value(profileName);
    } else if (s.cnoScoring.elevationBinsByProfile.contains("open_sky_qc")) {
        profileBins = s.cnoScoring.elevationBinsByProfile.value("open_sky_qc");
    } else {
        profileBins = {
            {0.0, 10.0, 25.0, false},
            {10.0, 20.0, 30.0, false},
            {20.0, 40.0, 36.0, true},
            {40.0, 60.0, 41.0, true},
            {60.0, 90.0, 45.0, true}
        };
    }

    QVector<QVector<double>> binCnos(5);
    QVector<int> trackedCount(5, 0);
    QVector<int> usedCount(5, 0);
    QVector<int> goodCount(5, 0);

    for (const auto& sat : satellites) {
        if (sat.cno > 0.0) {
            double elev = sat.elevation;
            for (int i = 0; i < 5; ++i) {
                double minDeg = i == 0 ? 0.0 : (i == 1 ? 10.0 : (i == 2 ? 20.0 : (i == 3 ? 40.0 : 60.0)));
                double maxDeg = i == 0 ? 10.0 : (i == 1 ? 20.0 : (i == 2 ? 40.0 : (i == 3 ? 60.0 : 90.0)));
                if (elev >= minDeg && elev < maxDeg) {
                    binCnos[i].append(sat.cno);
                    trackedCount[i]++;
                    if (sat.usedInFix) {
                        usedCount[i]++;
                    }
                    if (sat.cno >= 30.0) {
                        goodCount[i]++;
                    }
                    break;
                }
            }
        }
    }

    auto calculateMedian = [](QVector<double>& values) -> double {
        if (values.isEmpty()) return 0.0;
        QVector<double> sorted = values;
        std::sort(sorted.begin(), sorted.end());
        int size = sorted.size();
        if (size % 2 == 1) {
            return sorted[size / 2];
        } else {
            return (sorted[size / 2 - 1] + sorted[size / 2]) / 2.0;
        }
    };

    QSignalBlocker blocker(m_elevationTable);
    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();

    for (int i = 0; i < 5; ++i) {
        double medianCno = calculateMedian(binCnos[i]);
        
        // Find expected C/N0 for this bin from configuration profile
        double expectedCno = 0.0;
        bool useForQc = false;
        double minDeg = i == 0 ? 0.0 : (i == 1 ? 10.0 : (i == 2 ? 20.0 : (i == 3 ? 40.0 : 60.0)));
        for (const auto& binCfg : profileBins) {
            if (qAbs(binCfg.minDeg - minDeg) < 0.5) {
                expectedCno = binCfg.expectedCno;
                useForQc = binCfg.useForQc;
                break;
            }
        }

        // Adjust expected C/N0 with weather offset
        double weatherOffset = s.activeWeatherAttenuationDb;
        if (weatherOffset < 0.0) weatherOffset = 0.0;
        double adjustedExpected = expectedCno > 0.0 ? (expectedCno - weatherOffset) : 0.0;

        double residual = medianCno > 0.0 && adjustedExpected > 0.0 ? (medianCno - adjustedExpected) : 0.0;

        auto setCell = [&](int col, const QString& val) {
            auto* item = m_elevationTable->item(i, col);
            if (!item) {
                item = new QTableWidgetItem();
                m_elevationTable->setItem(i, col, item);
            }
            item->setText(val);
            item->setTextAlignment(Qt::AlignCenter);
            
            // Nice color codes matching Dashboard styling
            item->setForeground(QColor("#F3F4F6"));
            item->setBackground(QColor("#111827"));
        };

        setCell(1, QString::number(trackedCount[i]));
        setCell(2, QString::number(usedCount[i]));
        setCell(3, QString::number(goodCount[i]));
        setCell(4, medianCno > 0.0 ? QString::number(medianCno, 'f', 1) : "--");
        setCell(5, adjustedExpected > 0.0 ? QString::number(adjustedExpected, 'f', 1) : "--");
        
        QString residualStr = "--";
        if (medianCno > 0.0 && adjustedExpected > 0.0) {
            residualStr = (residual >= 0.0 ? "+" : "") + QString::number(residual, 'f', 1);
        }
        setCell(6, residualStr);

        QString qcStatus;
        if (i == 0) qcStatus = tm.translate("qc_ignored");
        else if (!useForQc) qcStatus = tm.translate("qc_reference");
        else qcStatus = tm.translate("qc_used");
        setCell(7, qcStatus);
    }
}

} // namespace GnssAnalyzer::Ui
