#include "ui/panels/AnalysisTab.h"
#include "analysis/WindowAnalyzer.h"
#include "app/TestController.h"
#include "config/ConfigManager.h"
#include "config/TranslationManager.h"
#include "protocol/ProtocolDispatcher.h"
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QPainter>
#include <QDesktopServices>
#include <QUrl>
#include <QFileDialog>
#include <QMessageBox>

namespace GnssAnalyzer::Ui {

// --- OverallScoreGauge implementation ---
OverallScoreGauge::OverallScoreGauge(QWidget* parent) : QWidget(parent) {
    setMinimumSize(120, 120);
}

void OverallScoreGauge::setScore(double score, const QString& label) {
    m_score = score;
    m_label = label;
    update();
}

void OverallScoreGauge::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    int size = qMin(width(), height()) - 10;
    QRectF arcRect(5, 5, size, size);

    // Fill background circle
    painter.setPen(QPen(QColor("#1F2937"), 8));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(arcRect);

    // Set score colors
    QColor arcColor("#EF4444"); // Red
    if (m_score >= 90.0) arcColor = QColor("#10B981"); // Green
    else if (m_score >= 80.0) arcColor = QColor("#3B82F6"); // Blue
    else if (m_score >= 70.0) arcColor = QColor("#F59E0B"); // Orange
    
    // Draw score arc
    painter.setPen(QPen(arcColor, 8, Qt::SolidLine, Qt::RoundCap));
    int spanAngle = -static_cast<int>(m_score * 3.6 * 16); // negative for clockwise
    painter.drawArc(arcRect, 90 * 16, spanAngle);

    // Draw text scores
    painter.setPen(QColor("#F3F4F6"));
    QFont font = painter.font();
    font.setPointSize(22);
    font.setBold(true);
    font.setFamily("JetBrains Mono");
    painter.setFont(font);
    
    QString scoreStr = m_score > 0.0 ? QString::number(m_score, 'f', 0) : "--";
    painter.drawText(arcRect.adjusted(0, -10, 0, -10), Qt::AlignCenter, scoreStr);

    font.setPointSize(8);
    font.setBold(true);
    font.setFamily("Inter");
    painter.setFont(font);
    painter.setPen(arcColor);
    painter.drawText(arcRect.adjusted(0, 30, 0, 10), Qt::AlignCenter, m_label.toUpper());
}


// --- AnalysisTab implementation ---
AnalysisTab::AnalysisTab(QWidget* parent) : QWidget(parent) {
    setupUI();
    reset();

    // Connect analyzer signals to update results
    connect(&Analysis::WindowAnalyzer::instance(), &Analysis::WindowAnalyzer::windowAdded,
            this, &AnalysisTab::handleWindowAdded);
    connect(&Analysis::WindowAnalyzer::instance(), &Analysis::WindowAnalyzer::windowReset,
            this, &AnalysisTab::reset);

    connect(&Analysis::RealtimeAnalyzer::instance(), &Analysis::RealtimeAnalyzer::eventOccurred,
            this, &AnalysisTab::handleEventOccurred);

    connect(&App::TestController::instance(), &App::TestController::testFinished,
            this, &AnalysisTab::handleTestFinished);
}

void AnalysisTab::setupUI() {
    QHBoxLayout* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // --- LEFT COLUMN: Scores & Diagnosis ---
    QVBoxLayout* leftCol = new QVBoxLayout();
    leftCol->setSpacing(10);

    // 1. Scoring Panel
    m_scoreBox = new QGroupBox(this);
    QHBoxLayout* scoreLay = new QHBoxLayout(m_scoreBox);
    scoreLay->setSpacing(12);

    m_gauge = new OverallScoreGauge(this);
    scoreLay->addWidget(m_gauge);

    QGridLayout* barsGrid = new QGridLayout();
    barsGrid->setSpacing(6);

    m_progressSignal = new QProgressBar(this);
    m_progressAccuracy = new QProgressBar(this);
    m_progressFix = new QProgressBar(this);
    m_progressStability = new QProgressBar(this);
    m_progressRf = new QProgressBar(this);
    m_progressSerial = new QProgressBar(this);

    m_progressSignal->setRange(0, 100);
    m_progressAccuracy->setRange(0, 100);
    m_progressFix->setRange(0, 100);
    m_progressStability->setRange(0, 100);
    m_progressRf->setRange(0, 100);
    m_progressSerial->setRange(0, 100);

    m_lblValSignal = new QLabel("--", this);
    m_lblValAccuracy = new QLabel("--", this);
    m_lblValFix = new QLabel("--", this);
    m_lblValStability = new QLabel("--", this);
    m_lblValRf = new QLabel("--", this);
    m_lblValCwSuppression = new QLabel("--", this);
    m_lblValNoisePerMs = new QLabel("--", this);
    m_lblValNoiseRating = new QLabel("", this);
    m_lblValAgcMonitor = new QLabel("--", this);
    m_lblValSerial = new QLabel("--", this);

    m_lblSignalTag = new QLabel(this);
    m_lblAccuracyTag = new QLabel(this);
    m_lblFixTag = new QLabel(this);
    m_lblStabilityTag = new QLabel(this);
    m_lblRfTag = new QLabel(this);
    m_lblCwSuppressionTag = new QLabel(this);
    m_lblNoisePerMsTag = new QLabel(this);
    m_lblAgcMonitorTag = new QLabel(this);
    m_lblSerialTag = new QLabel(this);

    barsGrid->addWidget(m_lblSignalTag, 0, 0);
    barsGrid->addWidget(m_progressSignal, 0, 1);
    barsGrid->addWidget(m_lblValSignal, 0, 2);

    barsGrid->addWidget(m_lblAccuracyTag, 1, 0);
    barsGrid->addWidget(m_progressAccuracy, 1, 1);
    barsGrid->addWidget(m_lblValAccuracy, 1, 2);

    barsGrid->addWidget(m_lblFixTag, 2, 0);
    barsGrid->addWidget(m_progressFix, 2, 1);
    barsGrid->addWidget(m_lblValFix, 2, 2);

    barsGrid->addWidget(m_lblStabilityTag, 3, 0);
    barsGrid->addWidget(m_progressStability, 3, 1);
    barsGrid->addWidget(m_lblValStability, 3, 2);

    barsGrid->addWidget(m_lblRfTag, 4, 0);
    barsGrid->addWidget(m_progressRf, 4, 1);
    barsGrid->addWidget(m_lblValRf, 4, 2);

    // Row 5: Horizontal Sub-layout with QFrames for CwSuppression, AGC, and Noise
    QHBoxLayout* rfParamsLay = new QHBoxLayout();
    rfParamsLay->setContentsMargins(0, 0, 0, 0);
    rfParamsLay->setSpacing(6);

    // Style value labels to stand out
    m_lblValCwSuppression->setStyleSheet("font-weight: bold; color: #F3F4F6;");
    m_lblValAgcMonitor->setStyleSheet("font-weight: bold; color: #F3F4F6;");
    m_lblValNoisePerMs->setStyleSheet("font-weight: bold; color: #F3F4F6;");

    // Frame 1: CW Jamming Indicator
    QFrame* frameCw = new QFrame(this);
    frameCw->setStyleSheet("QFrame { background-color: #101524; border: 1px solid #26354D; border-radius: 4px; } QLabel { border: none; }");
    QHBoxLayout* layCw = new QHBoxLayout(frameCw);
    layCw->setContentsMargins(8, 4, 8, 4);
    layCw->addWidget(m_lblCwSuppressionTag);
    layCw->addWidget(m_lblValCwSuppression, 0, Qt::AlignRight | Qt::AlignVCenter);
    rfParamsLay->addWidget(frameCw, 2);

    // Frame 2: AGC
    QFrame* frameAgc = new QFrame(this);
    frameAgc->setStyleSheet("QFrame { background-color: #101524; border: 1px solid #26354D; border-radius: 4px; } QLabel { border: none; }");
    QHBoxLayout* layAgc = new QHBoxLayout(frameAgc);
    layAgc->setContentsMargins(8, 4, 8, 4);
    layAgc->addWidget(m_lblAgcMonitorTag);
    layAgc->addWidget(m_lblValAgcMonitor, 0, Qt::AlignRight | Qt::AlignVCenter);
    rfParamsLay->addWidget(frameAgc, 1);

    // Frame 3: Noise Level
    QFrame* frameNoise = new QFrame(this);
    frameNoise->setStyleSheet("QFrame { background-color: #101524; border: 1px solid #26354D; border-radius: 4px; } QLabel { border: none; }");
    QHBoxLayout* layNoise = new QHBoxLayout(frameNoise);
    layNoise->setContentsMargins(8, 4, 8, 4);
    layNoise->addWidget(m_lblNoisePerMsTag);
    layNoise->addWidget(m_lblValNoisePerMs, 0, Qt::AlignRight | Qt::AlignVCenter);
    layNoise->addWidget(m_lblValNoiseRating, 0, Qt::AlignRight | Qt::AlignVCenter);
    rfParamsLay->addWidget(frameNoise, 2);

    barsGrid->addLayout(rfParamsLay, 5, 0, 1, 3);

    // Row 6: RS232 Serial
    barsGrid->addWidget(m_lblSerialTag, 6, 0);
    barsGrid->addWidget(m_progressSerial, 6, 1);
    barsGrid->addWidget(m_lblValSerial, 6, 2);

    scoreLay->addLayout(barsGrid);
    leftCol->addWidget(m_scoreBox);

    // 2. Diagnosis Panel
    m_diagBox = new QGroupBox(this);
    QVBoxLayout* diagLay = new QVBoxLayout(m_diagBox);
    diagLay->setSpacing(8);

    m_lblDiagCause = new QLabel(this);
    m_lblDiagCause->setStyleSheet("font-weight: bold; font-size: 13px; color: #3B82F6;");
    m_lblDiagConfidence = new QLabel(this);
    m_lblDiagEvidence = new QLabel(this);
    m_lblDiagEvidence->setWordWrap(true);
    
    m_lblDiagAction = new QLabel(this);
    m_lblDiagAction->setWordWrap(true);
    m_lblDiagAction->setStyleSheet("background-color: #1F2937; padding: 8px; border-radius: 4px; border-left: 3px solid #3B82F6;");

    diagLay->addWidget(m_lblDiagCause);
    diagLay->addWidget(m_lblDiagConfidence);
    diagLay->addWidget(m_lblDiagEvidence);
    diagLay->addWidget(m_lblDiagAction);

    leftCol->addWidget(m_diagBox);

    // 3. Logger status & Open action
    m_logBox = new QGroupBox(this);
    QHBoxLayout* logLay = new QHBoxLayout(m_logBox);
    
    m_lblLogPath = new QLabel(this);
    m_btnOpenLogs = new QPushButton(this);
    m_btnOpenLogs->setStyleSheet(
        "QPushButton {"
        "  background-color: #10B981; color: white; font-weight: bold; padding: 6px 12px; border-radius: 4px; border: none;"
        "}"
        "QPushButton:hover {"
        "  background-color: #34D399;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #059669; padding-top: 8px; padding-left: 14px;"
        "}"
    );

    m_btnExportCsv = new QPushButton(this);
    m_btnExportCsv->setStyleSheet(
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
    
    logLay->addWidget(m_lblLogPath, 1);
    logLay->addWidget(m_btnOpenLogs);
    logLay->addWidget(m_btnExportCsv);
    
    connect(m_btnOpenLogs, &QPushButton::clicked, this, &AnalysisTab::handleOpenLogsClicked);
    connect(m_btnExportCsv, &QPushButton::clicked, this, &AnalysisTab::handleExportCsvClicked);

    leftCol->addWidget(m_logBox);
    leftCol->addStretch();

    mainLayout->addLayout(leftCol, 4);

    // --- RIGHT COLUMN: Window log & Event list ---
    QVBoxLayout* rightCol = new QVBoxLayout();
    rightCol->setSpacing(10);

    // 1. Window Table
    m_winBox = new QGroupBox(this);
    QVBoxLayout* winLay = new QVBoxLayout(m_winBox);
    winLay->setContentsMargins(4, 4, 4, 4);

    m_windowTable = new QTableWidget(this);
    m_windowTable->setColumnCount(9);
    m_windowTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_windowTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_windowTable->verticalHeader()->setVisible(false);
    winLay->addWidget(m_windowTable);

    rightCol->addWidget(m_winBox, 3);

    // 2. Events Table
    m_evBox = new QGroupBox(this);
    QVBoxLayout* evLay = new QVBoxLayout(m_evBox);
    evLay->setContentsMargins(4, 4, 4, 4);

    m_eventTable = new QTableWidget(this);
    m_eventTable->setColumnCount(4);
    m_eventTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_eventTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_eventTable->verticalHeader()->setVisible(false);
    evLay->addWidget(m_eventTable);

    rightCol->addWidget(m_evBox, 2);

    mainLayout->addLayout(rightCol, 5);

    retranslateUi();
}

void AnalysisTab::retranslateUi() {
    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();

    m_scoreBox->setTitle(tm.translate("quality_metrics"));
    m_lblSignalTag->setText(tm.translate("metric_signal"));
    m_lblAccuracyTag->setText(tm.translate("metric_accuracy"));
    m_lblFixTag->setText(tm.translate("metric_fix"));
    m_lblStabilityTag->setText(tm.translate("metric_stability"));
    m_lblRfTag->setText(tm.translate("metric_rf"));
    m_lblCwSuppressionTag->setText(tm.translate("metric_cw_suppression"));
    m_lblNoisePerMsTag->setText(tm.translate("metric_noise_per_ms"));
    m_lblAgcMonitorTag->setText(tm.translate("metric_agc_monitor"));
    m_lblSerialTag->setText(tm.translate("metric_serial"));

    // Set/update tooltips
    QString noiseTooltip = tm.translate("noise_tooltip");
    m_lblNoisePerMsTag->setToolTip(noiseTooltip);
    m_lblValNoisePerMs->setToolTip(noiseTooltip);
    m_lblValNoiseRating->setToolTip(noiseTooltip);

    m_diagBox->setTitle(tm.translate("diag_report"));

    m_logBox->setTitle(tm.translate("log_outputs"));
    m_btnOpenLogs->setText(tm.translate("btn_open_logs"));
    m_btnExportCsv->setText(tm.translate("btn_export_csv"));

    m_winBox->setTitle(tm.translate("win_analysis"));
    m_evBox->setTitle(tm.translate("ev_log"));

    m_windowTable->setHorizontalHeaderLabels({
        tm.translate("win_analysis_header_1"),
        tm.translate("win_analysis_header_2"),
        tm.translate("win_analysis_header_3"),
        tm.translate("win_analysis_header_4"),
        tm.translate("win_analysis_header_5"),
        tm.translate("win_analysis_header_6"),
        tm.translate("win_analysis_header_7"),
        tm.translate("win_analysis_header_8"),
        tm.translate("win_analysis_header_9")
    });

    m_eventTable->setHorizontalHeaderLabels({
        tm.translate("event_header_1"),
        tm.translate("event_header_2"),
        tm.translate("event_header_3"),
        tm.translate("event_header_4")
    });
}

void AnalysisTab::reset() {
    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();

    m_gauge->setScore(0.0, tm.translate("gauge_pending"));
    
    QVector<QProgressBar*> progressBars = {m_progressSignal, m_progressAccuracy, m_progressFix, m_progressStability, m_progressRf, m_progressSerial};
    for (auto* bar : progressBars) {
        bar->setValue(0);
    }
    
    QVector<QLabel*> labels = {
        m_lblValSignal, m_lblValAccuracy, m_lblValFix, m_lblValStability,
        m_lblValRf, m_lblValCwSuppression, m_lblValNoisePerMs, m_lblValNoiseRating,
        m_lblValAgcMonitor, m_lblValSerial
    };
    for (auto* lbl : labels) {
        lbl->setText(lbl == m_lblValNoiseRating ? "" : "--");
        lbl->setToolTip("");
    }
    m_lblNoisePerMsTag->setToolTip("");

    m_lblDiagCause->setText(tm.translate("diag_cause").arg(tm.translate("diag_cause_none")));
    m_lblDiagCause->setStyleSheet("font-weight: bold; font-size: 13px; color: #3B82F6;");
    m_lblDiagConfidence->setText(tm.translate("diag_confidence").arg(tm.translate("diag_confidence_none")));
    m_lblDiagEvidence->setText(tm.translate("diag_evidence").arg(tm.translate("diag_evidence_none")));
    m_lblDiagAction->setText(tm.translate("diag_action").arg(tm.translate("diag_action_none")));

    m_windowTable->setRowCount(0);
    m_eventTable->setRowCount(0);
}

void AnalysisTab::updateLiveScores(const Model::ScoreResult& scores) {
    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();
    m_gauge->setScore(scores.overall, tm.translate("gauge_running"));

    m_progressSignal->setValue(static_cast<int>(scores.signal));
    m_lblValSignal->setText(QString::number(scores.signal, 'f', 0));

    m_progressAccuracy->setValue(static_cast<int>(scores.accuracy));
    m_lblValAccuracy->setText(QString::number(scores.accuracy, 'f', 0));

    m_progressFix->setValue(static_cast<int>(scores.fix));
    m_lblValFix->setText(QString::number(scores.fix, 'f', 0));

    m_progressStability->setValue(static_cast<int>(scores.stability));
    m_lblValStability->setText(QString::number(scores.stability, 'f', 0));

    const auto& s = Config::ConfigManager::instance().settings();
    bool enableRf = true;
    auto snapshot = Protocol::ProtocolDispatcher::instance().currentSnapshot();
    
    // Check if we actually received any RF/HW packet
    bool hasRfData = (snapshot.rf.jammingState != Model::JammingState::Unknown) || 
                     (snapshot.rf.antennaStatus != Model::AntennaStatus::Unknown) ||
                     (snapshot.rf.noisePerMs > 0);

    if (s.gnssProfile == "nmea_only") {
        enableRf = false;
    } else if (s.gnssProfile == "auto") {
        QString vendor = snapshot.gnssModule.vendor.toLower();
        if (vendor.contains("u-blox") || vendor.contains("ublox") || vendor.contains("quectel")) {
            enableRf = hasRfData;
        } else {
            enableRf = false;
        }
    } else if (s.gnssProfile == "ublox" || s.gnssProfile == "quectel") {
        enableRf = hasRfData;
    }

    if (!enableRf) {
        m_progressRf->setValue(0);
        m_lblValRf->setText("--");
        m_lblValCwSuppression->setText("--");
        m_lblValNoisePerMs->setText("--");
        m_lblValNoiseRating->setText("");
        m_lblValAgcMonitor->setText("--");
    } else {
        m_progressRf->setValue(static_cast<int>(scores.rf));
        m_lblValRf->setText(QString::number(scores.rf, 'f', 0));
        
        // CW Jamming Indicator as percentage
        int cwPercent = (snapshot.rf.cwSuppression * 100) / 255;
        m_lblValCwSuppression->setText(QString("%1%").arg(cwPercent));

        // Noise Level with explanation and tooltip
        QString noiseDesc;
        QString noiseColor = "#F3F4F6"; // default
        if (snapshot.rf.noisePerMs <= 40) {
            noiseDesc = tm.translate("noise_ideal");
            noiseColor = "#10B981"; // Green
        } else if (snapshot.rf.noisePerMs <= 70) {
            noiseDesc = tm.translate("noise_very_clean");
            noiseColor = "#10B981"; // Green
        } else if (snapshot.rf.noisePerMs <= 100) {
            noiseDesc = tm.translate("noise_normal");
            noiseColor = "#3B82F6"; // Blue
        } else if (snapshot.rf.noisePerMs <= 150) {
            noiseDesc = tm.translate("noise_increased");
            noiseColor = "#F59E0B"; // Orange
        } else {
            noiseDesc = tm.translate("noise_poor");
            noiseColor = "#EF4444"; // Red
        }
        m_lblValNoisePerMs->setText(QString::number(snapshot.rf.noisePerMs));
        m_lblValNoiseRating->setText(QString("(%1)").arg(noiseDesc));
        m_lblValNoiseRating->setStyleSheet(QString("font-weight: bold; color: %1;").arg(noiseColor));

        // Tooltip for Noise Level
        QString noiseTooltip = tm.translate("noise_tooltip");
        m_lblValNoisePerMs->setToolTip(noiseTooltip);
        m_lblNoisePerMsTag->setToolTip(noiseTooltip);
        m_lblValNoiseRating->setToolTip(noiseTooltip);

        // AGC Monitor as percentage
        m_lblValAgcMonitor->setText(QString("%1%").arg(snapshot.rf.agcMonitor));
    }

    m_progressSerial->setValue(static_cast<int>(scores.serial));
    m_lblValSerial->setText(QString::number(scores.serial, 'f', 0));
}

void AnalysisTab::updateDiagnosis(const Model::DiagnosisResult& diag) {
    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();
    m_lblDiagCause->setText(tm.translate("diag_cause").arg(diag.cause));
    m_lblDiagConfidence->setText(tm.translate("diag_confidence").arg(diag.confidence));
    m_lblDiagEvidence->setText(tm.translate("diag_evidence").arg(diag.evidence));
    m_lblDiagAction->setText(tm.translate("diag_action").arg(diag.action));

    // Color code based on diagnosis result severity
    if (diag.result == "EXCELLENT" || diag.result == "GOOD") {
        m_lblDiagCause->setStyleSheet("font-weight: bold; font-size: 13px; color: #10B981;");
    } else if (diag.result == "FAIR") {
        m_lblDiagCause->setStyleSheet("font-weight: bold; font-size: 13px; color: #F59E0B;");
    } else {
        m_lblDiagCause->setStyleSheet("font-weight: bold; font-size: 13px; color: #EF4444;");
    }
}

void AnalysisTab::handleWindowAdded(const Model::WindowSummary& w) {
    int row = m_windowTable->rowCount();
    m_windowTable->insertRow(row);

    m_windowTable->setItem(row, 0, new QTableWidgetItem(QString::number(w.windowIndex)));
    m_windowTable->setItem(row, 1, new QTableWidgetItem(QString("%1s - %2s").arg(w.startSecond).arg(w.endSecond)));
    m_windowTable->setItem(row, 2, new QTableWidgetItem(QString::number(w.avgCno, 'f', 1)));
    m_windowTable->setItem(row, 3, new QTableWidgetItem(QString("%1 / %2").arg(w.avgSvsUsed).arg(w.avgSvsVisible)));
    m_windowTable->setItem(row, 4, new QTableWidgetItem(w.avgHacc > 0.0 ? QString::number(w.avgHacc, 'f', 2) : "--"));
    m_windowTable->setItem(row, 5, new QTableWidgetItem(QString::number(w.avgHdop, 'f', 2)));
    m_windowTable->setItem(row, 6, new QTableWidgetItem(QString("%1%").arg(qRound(w.fix3dRatio * 100))));
    m_windowTable->setItem(row, 7, new QTableWidgetItem(QString::number(w.rfWarnings)));
    
    auto* scoreItem = new QTableWidgetItem(QString::number(w.windowScore, 'f', 0));
    scoreItem->setFont(QFont("Inter", -1, QFont::Bold));
    m_windowTable->setItem(row, 8, scoreItem);

    // Auto scroll down table
    m_windowTable->scrollToBottom();
}

void AnalysisTab::handleEventOccurred(const Analysis::EventLogRecord& ev) {
    int row = m_eventTable->rowCount();
    m_eventTable->insertRow(row);

    m_eventTable->setItem(row, 0, new QTableWidgetItem(ev.timestamp.toString("hh:mm:ss.zzz")));
    m_eventTable->setItem(row, 1, new QTableWidgetItem(ev.type));
    m_eventTable->setItem(row, 2, new QTableWidgetItem(ev.severity));
    
    auto* msgItem = new QTableWidgetItem(ev.message);
    if (ev.severity == "CRITICAL") {
        msgItem->setForeground(QBrush(QColor("#EF4444")));
    } else if (ev.severity == "WARNING") {
        msgItem->setForeground(QBrush(QColor("#F59E0B")));
    }
    m_eventTable->setItem(row, 3, msgItem);

    m_eventTable->scrollToBottom();
}

void AnalysisTab::handleTestFinished(const Model::ScoreResult& scores, const Model::DiagnosisResult& diag) {
    updateLiveScores(scores);
    updateDiagnosis(diag);
    m_gauge->setScore(scores.overall, diag.result);

    const auto& s = Config::ConfigManager::instance().settings();
    QString path = s.logPaths.summaryDir;
    if (QDir::isRelativePath(path)) {
        path = QDir(QCoreApplication::applicationDirPath()).filePath(path);
    }
    using Config::TranslationManager;
    m_lblLogPath->setText(TranslationManager::instance().translate("lbl_log_path_val").arg(path));
}

void AnalysisTab::handleOpenLogsClicked() {
    const auto& s = Config::ConfigManager::instance().settings();
    QString path = s.logPaths.summaryDir;
    if (QDir::isRelativePath(path)) {
        path = QDir(QCoreApplication::applicationDirPath()).filePath(path);
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

void AnalysisTab::handleExportCsvClicked() {
    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();
    if (m_lblValSignal->text() == "--") {
        QMessageBox::warning(this, tm.translate("msg_export_fail_title"), tm.translate("msg_export_fail_text"));
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(this, tm.translate("msg_export_save_title"), "", "CSV Files (*.csv)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream stream(&file);
        
        // Export score weights and values
        stream << "Metric,Score\n";
        stream << "Signal Quality," << m_lblValSignal->text() << "\n";
        stream << "Position Accuracy," << m_lblValAccuracy->text() << "\n";
        stream << "Fix Stability," << m_lblValFix->text() << "\n";
        stream << "Static Stability," << m_lblValStability->text() << "\n";
        stream << "RF & Antenna," << m_lblValRf->text() << "\n";
        stream << "CW Jamming Indicator," << m_lblValCwSuppression->text() << "\n";
        stream << "Noise Level," << m_lblValNoisePerMs->text() << " " << m_lblValNoiseRating->text() << "\n";
        stream << "AGC Monitor," << m_lblValAgcMonitor->text() << "\n";
        stream << "RS232 Serial," << m_lblValSerial->text() << "\n";
        
        stream << "Overall Score," << m_progressSignal->value() << "\n";
        
        file.close();
        QMessageBox::information(this, tm.translate("msg_export_success_title"), tm.translate("msg_export_success_text"));
    }
}

} // namespace GnssAnalyzer::Ui
