#include "ui/MainWindow.h"
#include "app/TestController.h"
#include "protocol/ProtocolDispatcher.h"
#include "serial/SerialPortManager.h"
#include "scoring/ScoringEngine.h"
#include "config/TranslationManager.h"
#include "config/ConfigManager.h"
#include <QStatusBar>
#include <QHBoxLayout>

namespace GnssAnalyzer::Ui {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    // Initialize TranslationManager with saved language configuration
    Config::TranslationManager::instance().setLanguage(Config::ConfigManager::instance().settings().language);

    // Register Language change propagation
    connect(&Config::TranslationManager::instance(), &Config::TranslationManager::languageChanged,
            this, &MainWindow::handleLanguageChanged);

    setupUI();

    // Set styling theme colors
    setStyleSheet(
        "QMainWindow { background-color: #0B0F19; }"
        "QGroupBox { color: #9CA3AF; font-weight: bold; border: 1px solid #26354D; border-radius: 8px; margin-top: 12px; padding-top: 8px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 3px 0 3px; }"
        "QLabel { color: #F3F4F6; }"
        "QComboBox, QLineEdit, QDoubleSpinBox { background-color: #101524; border: 1px solid #26354D; color: #F3F4F6; padding: 4px; border-radius: 4px; }"
        "QComboBox::drop-down { border: none; }"
        "QPushButton { background-color: #1F2937; border: 1px solid #26354D; color: #F3F4F6; padding: 5px 10px; border-radius: 4px; font-weight: bold; }"
        "QPushButton:hover { background-color: #374151; }"
        "QTableWidget { background-color: #101524; alternate-background-color: #151B2C; gridline-color: #26354D; color: #F3F4F6; border: 1px solid #26354D; }"
        "QTableWidget::item { color: #F3F4F6; }"
        "QCheckBox { color: #F3F4F6; }"
        "QHeaderView::section { background-color: #1F2937; color: #9CA3AF; padding: 4px; border: 1px solid #26354D; }"
        "QTableCornerButton::section { background-color: #1F2937; border: 1px solid #26354D; }"
        "QTabWidget::pane { border: 1px solid #26354D; background-color: #0B0F19; }"
        "QTabBar::tab { background: #1F2937; color: #9CA3AF; border: 1px solid #26354D; padding: 6px 12px; border-top-left-radius: 4px; border-top-right-radius: 4px; }"
        "QTabBar::tab:selected { background: #0B0F19; color: #60A5FA; border-bottom-color: #0B0F19; }"
    );

    // Register Protocol snapshot updates
    connect(&Protocol::ProtocolDispatcher::instance(), &Protocol::ProtocolDispatcher::snapshotUpdated,
            this, &MainWindow::handleSnapshotUpdated);

    // Register Test Controller updates
    connect(&App::TestController::instance(), &App::TestController::testStarted,
            this, &MainWindow::handleTestStarted);
    connect(&App::TestController::instance(), &App::TestController::testProgress,
            this, &MainWindow::handleTestProgress);
    connect(&App::TestController::instance(), &App::TestController::testFinished,
            this, &MainWindow::handleTestFinished);
    connect(&App::TestController::instance(), &App::TestController::phaseChanged,
            this, &MainWindow::handlePhaseChanged);

    // Register Serial port status
    connect(&Serial::SerialPortManager::instance(), &Serial::SerialPortManager::connectionStatusChanged,
            this, &MainWindow::handleConnectionStatusChanged);
}

void MainWindow::setupUI() {
    resize(1280, 820);

    m_tabWidget = new QTabWidget(this);
    setCentralWidget(m_tabWidget);

    m_dashboardTab = new DashboardTab(this);
    m_analysisTab = new AnalysisTab(this);
    m_settingsTab = new SettingsTab(this);
    m_aboutTab = new AboutTab(this);

    m_tabWidget->addTab(m_dashboardTab, "");
    m_tabWidget->addTab(m_analysisTab, "");
    m_tabWidget->addTab(m_settingsTab, "");
    m_tabWidget->addTab(m_aboutTab, "");

    // StatusBar setup
    QStatusBar* sBar = statusBar();
    sBar->setStyleSheet("background-color: #101524; color: #9CA3AF; border-top: 1px solid #26354D;");
    
    m_statusPort = new QLabel(this);
    m_statusProgress = new QLabel(this);
    
    m_statusProgressBar = new QProgressBar(this);
    m_statusProgressBar->setMaximumWidth(150);
    m_statusProgressBar->setRange(0, 100);
    m_statusProgressBar->setValue(0);
    m_statusProgressBar->setVisible(false);

    sBar->addPermanentWidget(m_statusPort);
    sBar->addPermanentWidget(m_statusProgress);
    sBar->addPermanentWidget(m_statusProgressBar);

    retranslateUi();
}

void MainWindow::handleSnapshotUpdated(const Model::GnssSnapshot& snapshot) {
    m_dashboardTab->updateSnapshot(snapshot);
}

void MainWindow::handleTestStarted() {
    m_analysisTab->reset();
    
    // Jump to analysis tab to view scores realtime
    m_tabWidget->setCurrentIndex(1);
    
    // Disable Settings and Port config during active tests
    m_tabWidget->setTabEnabled(2, false);
    m_dashboardTab->setRunningState(true);

    using Config::TranslationManager;
    m_statusProgress->setText(TranslationManager::instance().translate("status_waiting_nmea"));
    m_statusProgressBar->setVisible(true);
    m_statusProgressBar->setValue(0);
}

void MainWindow::handleTestProgress(int elapsedSec, int targetSec) {
    m_dashboardTab->updateTestTimer(elapsedSec, targetSec);
    m_analysisTab->updateLiveScores(Scoring::ScoringEngine::instance().calculateFinalScores());
    
    // Status Bar
    int pct = qRound((static_cast<double>(elapsedSec) / targetSec) * 100);
    m_statusProgressBar->setValue(pct);
    using Config::TranslationManager;
    m_statusProgress->setText(TranslationManager::instance().translate("status_testing").arg(pct).arg(elapsedSec).arg(targetSec));
}

void MainWindow::handleTestFinished(const Model::ScoreResult& scores, const Model::DiagnosisResult& diag) {
    m_analysisTab->handleTestFinished(scores, diag);
    
    // Unlock tab config
    m_tabWidget->setTabEnabled(2, true);
    m_dashboardTab->setRunningState(false);

    m_statusProgressBar->setVisible(false);
    using Config::TranslationManager;
    m_statusProgress->setText(TranslationManager::instance().translate("status_completed").arg(scores.overall, 0, 'f', 0).arg(diag.result));
}

void MainWindow::handleConnectionStatusChanged(bool connected, bool simulating) {
    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();
    Q_UNUSED(simulating);
    if (connected) {
        m_statusPort->setText(tm.translate("status_connected_hardware"));
        m_statusPort->setStyleSheet("color: #10B981; font-weight: bold;");
    } else {
        m_statusPort->setText(tm.translate("status_disconnected"));
        m_statusPort->setStyleSheet("color: #9CA3AF;");
        
        m_statusProgressBar->setVisible(false);
        m_statusProgress->setText(tm.translate("status_idle"));
    }
}

void MainWindow::handlePhaseChanged(GnssAnalyzer::App::TestPhase phase) {
    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();
    if (phase == GnssAnalyzer::App::TestPhase::Running) {
        m_statusProgress->setText(tm.translate("status_running"));
    } else if (phase == GnssAnalyzer::App::TestPhase::Aborted) {
        m_tabWidget->setTabEnabled(2, true); // Unlock configuration tab
        m_dashboardTab->setRunningState(false);
        m_statusProgressBar->setVisible(false);
        m_statusProgress->setText(tm.translate("status_aborted"));
    }
}

void MainWindow::handleLanguageChanged(const QString& /*lang*/) {
    retranslateUi();
}

void MainWindow::retranslateUi() {
    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();

    setWindowTitle(tm.translate("title"));

    m_tabWidget->setTabText(0, tm.translate("tab_dashboard"));
    m_tabWidget->setTabText(1, tm.translate("tab_analysis"));
    m_tabWidget->setTabText(2, tm.translate("tab_settings"));
    m_tabWidget->setTabText(3, tm.translate("tab_about"));

    // Update connection status label
    bool connected = Serial::SerialPortManager::instance().isConnected();
    handleConnectionStatusChanged(connected, false);

    // Call sub-tabs retranslate
    m_dashboardTab->retranslateUi();
    m_analysisTab->retranslateUi();
    m_settingsTab->retranslateUi();
    m_aboutTab->retranslateUi();
}

} // namespace GnssAnalyzer::Ui
