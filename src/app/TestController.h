#ifndef TEST_CONTROLLER_H
#define TEST_CONTROLLER_H

#include <QObject>
#include <QTimer>
#include <QTime>
#include "model/GnssSnapshot.h"

namespace GnssAnalyzer::App {

enum class TestPhase {
    Idle,
    Starting,
    Running,
    Completed,
    Aborted
};

class TestController : public QObject {
    Q_OBJECT
public:
    static TestController& instance();

    bool startTest();
    void abortTest();
    
    TestPhase phase() const { return m_phase; }
    int elapsedSeconds() const;
    int targetDurationSeconds() const;

signals:
    void testStarted();
    void testProgress(int elapsedSec, int targetSec);
    void testFinished(const Model::ScoreResult& scores, const Model::DiagnosisResult& diag);
    void phaseChanged(TestPhase newPhase);

private slots:
    void handleTimerTimeout();
    void handleSnapshotUpdated(const Model::GnssSnapshot& snapshot);
    void handleDeviceInfoTimeout();

private:
    TestController();
    ~TestController() = default;
    TestController(const TestController&) = delete;
    TestController& operator=(const TestController&) = delete;

    TestPhase m_phase = TestPhase::Idle;
    QTimer* m_testTimer = nullptr;
    QTimer* m_deviceInfoWaitTimer = nullptr;
    QTimer* m_ubloxPollTimer = nullptr;
    QTimer* m_autoDetectTimer = nullptr;
    int m_elapsedSeconds = 0;
    int m_targetSeconds = 120;
    
    int m_lastWindowSeconds = 0;
    bool m_waitingForDeviceInfo = false;
    bool m_nmeaActivationSent = false;
    bool m_autoDetectProbesSent = false;
    bool m_ubloxConfigSent = false;

    void finishTest();
    void sendNmeaActivationCommand();
    void sendAutoDetectProbeCommands();
    void sendUbloxProbeCommands(bool includeVersionPoll);
};

} // namespace GnssAnalyzer::App

#endif // TEST_CONTROLLER_H
