#include "app/TestController.h"
#include "analysis/RealtimeAnalyzer.h"
#include "analysis/WindowAnalyzer.h"
#include "scoring/ScoringEngine.h"
#include "diagnosis/DiagnosisEngine.h"
#include "logging/LoggerManager.h"
#include "serial/SerialPortManager.h"
#include "protocol/ProtocolDispatcher.h"
#include <QDebug>
#include <QStringList>

namespace GnssAnalyzer::App {

namespace {

QByteArray buildUbxFrame(quint8 messageClass, quint8 messageId, const QByteArray& payload = {}) {
    QByteArray frame;
    frame.reserve(8 + payload.size());
    frame.append(char(0xB5));
    frame.append(char(0x62));
    frame.append(char(messageClass));
    frame.append(char(messageId));
    frame.append(char(payload.size() & 0xFF));
    frame.append(char((payload.size() >> 8) & 0xFF));
    frame.append(payload);

    quint8 ckA = 0;
    quint8 ckB = 0;
    for (int i = 2; i < frame.size(); ++i) {
        ckA = static_cast<quint8>(ckA + static_cast<quint8>(frame[i]));
        ckB = static_cast<quint8>(ckB + ckA);
    }
    frame.append(char(ckA));
    frame.append(char(ckB));
    return frame;
}

} // namespace

TestController& TestController::instance() {
    static TestController inst;
    return inst;
}

TestController::TestController() {
    m_testTimer = new QTimer(this);
    connect(m_testTimer, &QTimer::timeout, this, &TestController::handleTimerTimeout);

    m_deviceInfoWaitTimer = new QTimer(this);
    m_deviceInfoWaitTimer->setSingleShot(true);
    connect(m_deviceInfoWaitTimer, &QTimer::timeout, this, &TestController::handleDeviceInfoTimeout);

    m_ubloxPollTimer = new QTimer(this);
    connect(m_ubloxPollTimer, &QTimer::timeout, this, [this]() {
        sendUbloxProbeCommands(false);
    });
    
    // Connect Protocol snapshot updates
    connect(&Protocol::ProtocolDispatcher::instance(), &Protocol::ProtocolDispatcher::snapshotUpdated,
            this, &TestController::handleSnapshotUpdated);
}

int TestController::elapsedSeconds() const {
    return m_elapsedSeconds;
}

int TestController::targetDurationSeconds() const {
    return m_targetSeconds;
}

bool TestController::startTest() {
    if (!Serial::SerialPortManager::instance().isConnected()) {
        qWarning() << "Cannot start test: Serial link is not connected.";
        return false;
    }

    const auto& s = Config::ConfigManager::instance().settings();
    m_targetSeconds = s.testDurationSeconds;
    m_elapsedSeconds = 0;
    m_lastWindowSeconds = 0;
    m_waitingForDeviceInfo = true;
    m_nmeaActivationSent = false;
    m_autoDetectProbesSent = false;
    m_ubloxConfigSent = false;
    m_ubloxPollTimer->stop();

    // Reset analyzers
    Analysis::RealtimeAnalyzer::instance().reset();
    Analysis::WindowAnalyzer::instance().reset();

    // Trigger loggers day folders
    auto snapshot = Protocol::ProtocolDispatcher::instance().currentSnapshot();
    QString imei = snapshot.device.imei;
    if (imei == "--" || imei.isEmpty()) {
        imei = "UNKNOWN_IMEI";
    }
    
    Logging::LoggerManager::instance().startLogging(imei);

    // 1. Send read device info command first
    QString dateStr = QDateTime::currentDateTime().toString("ddMMyy");
    QString readCmd = "READ01" + dateStr + "#";
    Serial::SerialPortManager::instance().writeCommand(readCmd);

    // 2. Wait for device info or timeout 5 seconds, then send NMEA activation command.
    m_deviceInfoWaitTimer->start(5000);

    m_phase = TestPhase::Running;

    emit testStarted();
    emit phaseChanged(m_phase);
    emit testProgress(m_elapsedSeconds, m_targetSeconds);
    
    return true;
}

void TestController::abortTest() {
    if (m_phase != TestPhase::Running) return;

    m_testTimer->stop();
    m_deviceInfoWaitTimer->stop();
    m_ubloxPollTimer->stop();
    Logging::LoggerManager::instance().stopLogging();

    m_phase = TestPhase::Aborted;
    emit phaseChanged(m_phase);
}

void TestController::handleTimerTimeout() {
    m_elapsedSeconds++;
    emit testProgress(m_elapsedSeconds, m_targetSeconds);

    const auto& s = Config::ConfigManager::instance().settings();
    int windowSec = s.windowSeconds;

    // Trigger 30-sec window summary block
    if (m_elapsedSeconds > 0 && m_elapsedSeconds % windowSec == 0 && m_elapsedSeconds != m_lastWindowSeconds) {
        m_lastWindowSeconds = m_elapsedSeconds;
        int winIdx = m_elapsedSeconds / windowSec;
        Analysis::WindowAnalyzer::instance().computeWindowBlock(winIdx, m_elapsedSeconds - windowSec, m_elapsedSeconds);
    }

    if (m_elapsedSeconds >= m_targetSeconds) {
        finishTest();
    }
}

void TestController::handleSnapshotUpdated(const Model::GnssSnapshot& snapshot) {
    if (m_waitingForDeviceInfo && snapshot.device.valid) {
        m_deviceInfoWaitTimer->stop();
        sendNmeaActivationCommand();
    }

    if (!m_ubloxConfigSent) {
        const QString vendor = snapshot.gnssModule.vendor.trimmed().toLower();
        const auto& settings = Config::ConfigManager::instance().settings();
        const bool profileAllowsUblox = settings.gnssProfile == "auto" || settings.gnssProfile == "ublox";
        if (profileAllowsUblox && (vendor.contains("u-blox") || vendor.contains("ublox"))) {
            sendUbloxProbeCommands(true);
            m_ubloxPollTimer->start(2000);
        }
    }

    if (m_phase == TestPhase::Running) {
        Analysis::RealtimeAnalyzer::instance().processSnapshot(snapshot);
        Analysis::WindowAnalyzer::instance().addSnapshotSample(snapshot);
    }
}

void TestController::handleDeviceInfoTimeout() {
    sendNmeaActivationCommand();
}

void TestController::finishTest() {
    m_testTimer->stop();
    m_deviceInfoWaitTimer->stop();
    m_ubloxPollTimer->stop();

    // Calculate final scores
    Model::ScoreResult scores = Scoring::ScoringEngine::instance().calculateFinalScores();
    
    // Evaluate diagnosis rules
    Model::DiagnosisResult diag = Diagnosis::DiagnosisEngine::instance().runDiagnosis(scores);

    // Save final structured summary files
    Logging::LoggerManager::instance().writeSummaryLog(scores, diag);
    Logging::LoggerManager::instance().stopLogging();

    m_phase = TestPhase::Completed;
    emit phaseChanged(m_phase);
    emit testFinished(scores, diag);
}

void TestController::sendNmeaActivationCommand() {
    if (m_nmeaActivationSent) {
        return;
    }

    const auto& s = Config::ConfigManager::instance().settings();
    QString nmeaActivationCommand = s.nmeaActivationCommand.trimmed();
    if (nmeaActivationCommand.isEmpty()) {
        nmeaActivationCommand = Config::AppSettings().nmeaActivationCommand;
        qWarning() << "NMEA activation command is blank in current settings. Falling back to default command:" << nmeaActivationCommand;
    }

    Serial::SerialPortManager::instance().writeCommand(nmeaActivationCommand);
    sendAutoDetectProbeCommands();
    m_nmeaActivationSent = true;
    m_waitingForDeviceInfo = false;

    if (!m_testTimer->isActive()) {
        m_testTimer->start(1000);
    }
}

void TestController::sendAutoDetectProbeCommands() {
    if (m_autoDetectProbesSent) {
        return;
    }

    const auto& s = Config::ConfigManager::instance().settings();
    if (s.gnssProfile != "auto") {
        return;
    }

    // Only send read-only probe commands in auto-detect mode.
    const QStringList probeCommands = {
        "$PQTMVERNO*58",
        "$PMTK605*31",
        "$PAIR020*38",
        "$PUBX,00*33"
    };

    constexpr int probeSpacingMs = 150;
    for (int i = 0; i < probeCommands.size(); ++i) {
        const QString cmd = probeCommands.at(i);
        QTimer::singleShot(i * probeSpacingMs, this, [cmd]() {
            Serial::SerialPortManager::instance().writeCommand(cmd);
        });
    }

    m_autoDetectProbesSent = true;
}

void TestController::sendUbloxProbeCommands(bool includeVersionPoll) {
    const auto& settings = Config::ConfigManager::instance().settings();
    if (!(settings.gnssProfile == "auto" || settings.gnssProfile == "ublox")) {
        return;
    }

    if (includeVersionPoll) {
        Serial::SerialPortManager::instance().writeBinaryCommand(buildUbxFrame(0x0A, 0x04));
    }
    Serial::SerialPortManager::instance().writeBinaryCommand(buildUbxFrame(0x0A, 0x38));
    m_ubloxConfigSent = true;
}

} // namespace GnssAnalyzer::App
