#ifndef DASHBOARD_TAB_H
#define DASHBOARD_TAB_H

#include <QWidget>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QPlainTextEdit>
#include <QCheckBox>
#include <QGroupBox>
#include <QTableWidget>
#include <QHash>
#include "model/GnssSnapshot.h"
#include "ui/widgets/SkyplotWidget.h"
#include <QTabWidget>

namespace GnssAnalyzer::Ui {

// Custom widget to paint satellite signal bars dynamically using QPainter
class SatelliteSignalChart : public QWidget {
    Q_OBJECT
public:
    explicit SatelliteSignalChart(QWidget* parent = nullptr);
    void setSatellites(const QMap<int, Model::SatelliteInfo>& satellites);
    void clearSatellites(); // Reset on new test start

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QMap<int, Model::SatelliteInfo> m_satellites;
};


class DashboardTab : public QWidget {
    Q_OBJECT
public:
    explicit DashboardTab(QWidget* parent = nullptr);

    void updateSnapshot(const Model::GnssSnapshot& snapshot);
    void updateTestTimer(int elapsedSec, int targetSec);
    void setRunningState(bool running);
    void retranslateUi();

private slots:
    void handleConnectClicked();
    void handleAbortClicked();
    void handleStartTestClicked();
    void handleProfileChanged(int index);
    void appendRawLogLine(const QByteArray& data, bool isRx);
    void handleGetDeviceInfoClicked();

private:
    // COM controls
    QComboBox* m_portCombo = nullptr;
    QComboBox* m_baudCombo = nullptr;
    QComboBox* m_profileCombo = nullptr;
    QComboBox* m_durationCombo = nullptr;
    QComboBox* m_weatherCombo = nullptr;
    QCheckBox* m_staticCheck = nullptr;
    QPushButton* m_btnConnect = nullptr;
    QPushButton* m_btnStart = nullptr;
    QPushButton* m_btnAbort = nullptr;
    QPushButton* m_btnGetDeviceInfo = nullptr;

    // Info labels
    QLabel* m_lblImei = nullptr;
    QLabel* m_lblDeviceType = nullptr;
    QLabel* m_lblDeviceFw = nullptr;
    QLabel* m_lblGnssVendor = nullptr;
    QLabel* m_lblGnssModule = nullptr;
    QLabel* m_lblGnssProtocol = nullptr;

    // Live GNSS labels
    QLabel* m_lblFixType = nullptr;
    QLabel* m_lblLat = nullptr;
    QLabel* m_lblLon = nullptr;
    QLabel* m_lblAlt = nullptr;
    QLabel* m_lblSvs = nullptr;
    QLabel* m_lblDop = nullptr;
    QLabel* m_lblAcc = nullptr;
    QLabel* m_lblMotion = nullptr;

    // RS232 Link widgets
    QLabel* m_lblRxBytes = nullptr;
    QLabel* m_lblTxBytes = nullptr;
    QLabel* m_lblValidMsg = nullptr;
    QLabel* m_lblChecksumErr = nullptr;
    QLabel* m_lblParserErr = nullptr;
    QLabel* m_lblGapErr = nullptr;

    // Raw Console & Chart
    QPlainTextEdit* m_terminal = nullptr;
    QTabWidget* m_visualTabs = nullptr;
    SatelliteSignalChart* m_signalChart = nullptr;
    QTableWidget* m_satelliteTable = nullptr;
    SkyplotWidget* m_skyplot = nullptr;
    QTableWidget* m_elevationTable = nullptr;

    // Group Boxes
    QGroupBox* m_connBox = nullptr;
    QGroupBox* m_infoBox = nullptr;
    QGroupBox* m_linkBox = nullptr;
    QGroupBox* m_liveBox = nullptr;
    QGroupBox* m_chartBox = nullptr;
    QGroupBox* m_termBox = nullptr;

    // Tag Labels for translation
    QLabel* m_lblComPortTag = nullptr;
    QLabel* m_lblBaudrateTag = nullptr;
    QLabel* m_lblProfileTag = nullptr;
    QLabel* m_lblDurationTag = nullptr;
    QLabel* m_lblWeatherTag = nullptr;

    QLabel* m_lblImeiTag = nullptr;
    QLabel* m_lblDeviceTypeTag = nullptr;
    QLabel* m_lblDeviceFwTag = nullptr;
    QLabel* m_lblGnssVendorTag = nullptr;
    QLabel* m_lblGnssModuleTag = nullptr;
    QLabel* m_lblGnssProtocolTag = nullptr;

    QLabel* m_lblRxBytesTag = nullptr;
    QLabel* m_lblTxBytesTag = nullptr;
    QLabel* m_lblValidMsgTag = nullptr;
    QLabel* m_lblChecksumErrTag = nullptr;
    QLabel* m_lblParserErrTag = nullptr;
    QLabel* m_lblGapErrTag = nullptr;

    QLabel* m_lblFixTypeTag = nullptr;
    QLabel* m_lblSvsTag = nullptr;
    QLabel* m_lblLatTag = nullptr;
    QLabel* m_lblLonTag = nullptr;
    QLabel* m_lblAltTag = nullptr;
    QLabel* m_lblDopTag = nullptr;
    QLabel* m_lblAccTag = nullptr;
    QLabel* m_lblMotionTag = nullptr;

    void setupUI();
    void refreshPorts();
    void updateControlsState();
    void updateSatelliteTable(const QMap<int, Model::SatelliteInfo>& satellites);
    void updateElevationTable(const QMap<int, Model::SatelliteInfo>& satellites);
    QString satelliteKey(const Model::SatelliteInfo& sat) const;
    QString satelliteSystemLabel(Model::GnssSystem system) const;
    QTableWidgetItem* ensureSatelliteItem(int row, int column);

    QHash<QString, int> m_satelliteRowByKey;
};

} // namespace GnssAnalyzer::Ui

#endif // DASHBOARD_TAB_H
