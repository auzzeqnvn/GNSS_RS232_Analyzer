#ifndef SETTINGS_TAB_H
#define SETTINGS_TAB_H

#include <QWidget>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QGroupBox>
#include <QCheckBox>

namespace GnssAnalyzer::Ui {

class SettingsTab : public QWidget {
    Q_OBJECT
public:
    explicit SettingsTab(QWidget* parent = nullptr);

    void loadSettings();
    void retranslateUi();

private slots:
    void handleSaveClicked();
    void handleResetClicked();
    void handleNormalizeClicked();
    
    // Directory browse slots
    void browseRawDir();
    void browseSummaryDir();
    void browseWindowsDir();
    void browseEventsDir();
    
    void checkWeightsSum();

private:
    // Serial Controls
    QComboBox* m_portCombo = nullptr;
    QComboBox* m_baudCombo = nullptr;
    QComboBox* m_dataCombo = nullptr;
    QComboBox* m_parityCombo = nullptr;
    QComboBox* m_stopCombo = nullptr;
    QComboBox* m_flowCombo = nullptr;

    // Weights Spinboxes
    QDoubleSpinBox* m_spinSignal = nullptr;
    QDoubleSpinBox* m_spinAccuracy = nullptr;
    QDoubleSpinBox* m_spinFix = nullptr;
    QDoubleSpinBox* m_spinStability = nullptr;
    QDoubleSpinBox* m_spinRf = nullptr;
    QLabel* m_lblWeightsSum = nullptr;

    // General
    QComboBox* m_profileCombo = nullptr;
    QComboBox* m_cnoTargetProfileCombo = nullptr;
    QComboBox* m_staticStabilityProfileCombo = nullptr;
    QLineEdit* m_txtDuration = nullptr;
    QLineEdit* m_txtWindowSize = nullptr;
    QLineEdit* m_txtNmeaActivateCmd = nullptr;

    // Log Paths LineEdits
    QLineEdit* m_txtRawDir = nullptr;
    QLineEdit* m_txtSummaryDir = nullptr;
    QLineEdit* m_txtWindowsDir = nullptr;
    QLineEdit* m_txtEventsDir = nullptr;

    QGroupBox* m_grpSerial = nullptr;
    QGroupBox* m_grpWeights = nullptr;
    QGroupBox* m_grpPaths = nullptr;
    QGroupBox* m_grpGeneral = nullptr;
    QComboBox* m_langCombo = nullptr;

    // Tag Labels
    QLabel* m_lblPortTag = nullptr;
    QLabel* m_lblBaudTag = nullptr;
    QLabel* m_lblDataTag = nullptr;
    QLabel* m_lblParityTag = nullptr;
    QLabel* m_lblStopTag = nullptr;
    QLabel* m_lblFlowTag = nullptr;

    QLabel* m_lblWeightSignalTag = nullptr;
    QLabel* m_lblWeightAccuracyTag = nullptr;
    QLabel* m_lblWeightFixTag = nullptr;
    QLabel* m_lblWeightStabilityTag = nullptr;
    QLabel* m_lblWeightRfTag = nullptr;

    QLabel* m_lblProfileTag = nullptr;
    QLabel* m_lblDurationTag = nullptr;
    QLabel* m_lblWindowSizeTag = nullptr;
    QLabel* m_lblNmeaActivateCmdTag = nullptr;
    QLabel* m_lblCnoTargetProfileTag = nullptr;
    QLabel* m_lblStaticStabilityProfileTag = nullptr;
    QLabel* m_lblLanguageTag = nullptr;

    QLabel* m_lblRawDirTag = nullptr;
    QLabel* m_lblSummaryDirTag = nullptr;
    QLabel* m_lblWindowsDirTag = nullptr;
    QLabel* m_lblEventsDirTag = nullptr;
    
    QCheckBox* m_chkCnoScoringEnabled = nullptr;
    QLabel* m_lblCnoScoringEnabledTag = nullptr;

    QPushButton* m_btnSave = nullptr;
    QPushButton* m_btnReset = nullptr;
    QPushButton* m_btnNormalize = nullptr;

    void setupUI();
    QString browseDirectory(const QString& title, QLineEdit* targetEdit);
};

} // namespace GnssAnalyzer::Ui

#endif // SETTINGS_TAB_H
