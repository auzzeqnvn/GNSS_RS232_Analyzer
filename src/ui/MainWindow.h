#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QTabWidget>
#include <QProgressBar>
#include <QLabel>
#include "ui/panels/DashboardTab.h"
#include "ui/panels/AnalysisTab.h"
#include "ui/panels/SettingsTab.h"
#include "ui/panels/AboutTab.h"
#include "app/TestController.h"

namespace GnssAnalyzer::Ui {

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() = default;

private slots:
    void handleSnapshotUpdated(const Model::GnssSnapshot& snapshot);
    void handleTestStarted();
    void handleTestProgress(int elapsedSec, int targetSec);
    void handleTestFinished(const Model::ScoreResult& scores, const Model::DiagnosisResult& diag);
    void handleConnectionStatusChanged(bool connected, bool simulating);
    void handlePhaseChanged(GnssAnalyzer::App::TestPhase phase);
    void handleLanguageChanged(const QString& lang);

private:
    void retranslateUi();
    QTabWidget* m_tabWidget = nullptr;
    
    // 3 Tab panels
    DashboardTab* m_dashboardTab = nullptr;
    AnalysisTab* m_analysisTab = nullptr;
    SettingsTab* m_settingsTab = nullptr;
    AboutTab* m_aboutTab = nullptr;

    // Status bar widgets
    QLabel* m_statusPort = nullptr;
    QLabel* m_statusProgress = nullptr;
    QProgressBar* m_statusProgressBar = nullptr;

    void setupUI();
};

} // namespace GnssAnalyzer::Ui

#endif // MAIN_WINDOW_H
