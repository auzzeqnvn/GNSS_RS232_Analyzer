#ifndef ANALYSIS_TAB_H
#define ANALYSIS_TAB_H

#include <QWidget>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include <QProgressBar>
#include <QGroupBox>
#include "model/GnssSnapshot.h"
#include "analysis/RealtimeAnalyzer.h"

namespace GnssAnalyzer::Ui {

// Custom widget to paint a circular gauge displaying overall score using QPainter
class OverallScoreGauge : public QWidget {
    Q_OBJECT
public:
    explicit OverallScoreGauge(QWidget* parent = nullptr);
    void setScore(double score, const QString& label);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    double m_score = 0.0;
    QString m_label = "PENDING";
};


class AnalysisTab : public QWidget {
    Q_OBJECT
public:
    explicit AnalysisTab(QWidget* parent = nullptr);

    void reset();
    void updateLiveScores(const Model::ScoreResult& scores);
    void updateDiagnosis(const Model::DiagnosisResult& diag);
    void retranslateUi();
    
public slots:
    void handleWindowAdded(const Model::WindowSummary& window);
    void handleEventOccurred(const Analysis::EventLogRecord& event);
    void handleTestFinished(const Model::ScoreResult& scores, const Model::DiagnosisResult& diag);

private slots:
    void handleOpenLogsClicked();
    void handleExportCsvClicked();

private:
    // Score widgets
    OverallScoreGauge* m_gauge = nullptr;
    QProgressBar* m_progressSignal = nullptr;
    QProgressBar* m_progressAccuracy = nullptr;
    QProgressBar* m_progressFix = nullptr;
    QProgressBar* m_progressStability = nullptr;
    QProgressBar* m_progressRf = nullptr;
    QProgressBar* m_progressSerial = nullptr;

    QLabel* m_lblValSignal = nullptr;
    QLabel* m_lblValAccuracy = nullptr;
    QLabel* m_lblValFix = nullptr;
    QLabel* m_lblValStability = nullptr;
    QLabel* m_lblValRf = nullptr;
    QLabel* m_lblValCwSuppression = nullptr;
    QLabel* m_lblValNoisePerMs = nullptr;
    QLabel* m_lblValNoiseRating = nullptr;
    QLabel* m_lblValAgcMonitor = nullptr;
    QLabel* m_lblValSerial = nullptr;

    // Diagnosis labels
    QLabel* m_lblDiagCause = nullptr;
    QLabel* m_lblDiagConfidence = nullptr;
    QLabel* m_lblDiagEvidence = nullptr;
    QLabel* m_lblDiagAction = nullptr;

    // Tables
    QTableWidget* m_windowTable = nullptr;
    QTableWidget* m_eventTable = nullptr;

    // Log paths & actions
    QLabel* m_lblLogPath = nullptr;
    QPushButton* m_btnOpenLogs = nullptr;
    QPushButton* m_btnExportCsv = nullptr;

    // Group Boxes
    QGroupBox* m_scoreBox = nullptr;
    QGroupBox* m_diagBox = nullptr;
    QGroupBox* m_logBox = nullptr;
    QGroupBox* m_winBox = nullptr;
    QGroupBox* m_evBox = nullptr;

    // Metric Tag Labels
    QLabel* m_lblSignalTag = nullptr;
    QLabel* m_lblAccuracyTag = nullptr;
    QLabel* m_lblFixTag = nullptr;
    QLabel* m_lblStabilityTag = nullptr;
    QLabel* m_lblRfTag = nullptr;
    QLabel* m_lblCwSuppressionTag = nullptr;
    QLabel* m_lblNoisePerMsTag = nullptr;
    QLabel* m_lblAgcMonitorTag = nullptr;
    QLabel* m_lblSerialTag = nullptr;

    void setupUI();
};

} // namespace GnssAnalyzer::Ui

#endif // ANALYSIS_TAB_H
