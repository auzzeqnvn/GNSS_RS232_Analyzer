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
    
    m_autoDetectTimer = new QTimer(this);
    connect(m_autoDetectTimer, &QTimer::timeout, this, [this]() {
        sendAutoDetectProbeCommands();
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

    // Reset previous device state (e.g., protocol version, RF status)
    Protocol::ProtocolDispatcher::instance().clearSnapshot();

    const auto& s = Config::ConfigManager::instance().settings();
    m_targetSeconds = s.testDurationSeconds;
    m_elapsedSeconds = 0;
    m_lastWindowSeconds = 0;
    m_waitingForDeviceInfo = true;
    m_nmeaActivationSent = false;
    m_autoDetectProbesSent = false;
    m_ubloxConfigSent = false;
    m_ubloxPollTimer->stop();
    if (m_autoDetectTimer) {
        m_autoDetectTimer->stop();
    }

    // Reset analyzers
    Analysis::RealtimeAnalyzer::instance().reset();
    Analysis::WindowAnalyzer::instance().reset();

    // Start logging immediately with a temporary identifier
    Logging::LoggerManager::instance().startLogging("PENDING");

    // 1. Send read device info command first
    QString dateStr = QDateTime::currentDateTime().toString("ddMMyy");
    QString readCmd = "READ01" + dateStr + "#";
    Serial::SerialPortManager::instance().writeCommand(readCmd);

    // 2. Wait for device info or timeout 5 seconds, then send NMEA activation command.
    m_deviceInfoWaitTimer->start(5000);

    m_phase = TestPhase::Starting;

    emit testStarted();
    emit phaseChanged(m_phase);
    emit testProgress(m_elapsedSeconds, m_targetSeconds);
    
    return true;
}

void TestController::abortTest() {
    if (m_phase != TestPhase::Running && m_phase != TestPhase::Starting) return;

    m_testTimer->stop();
    m_deviceInfoWaitTimer->stop();
    m_ubloxPollTimer->stop();
    if (m_autoDetectTimer) {
        m_autoDetectTimer->stop();
    }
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
        const bool isDetectedUblox = vendor.contains("u-blox") || vendor.contains("ublox");
        const bool forceUblox = settings.gnssProfile == "ublox";

        if (forceUblox || (profileAllowsUblox && isDetectedUblox)) {
            sendUbloxProbeCommands(true);
            m_ubloxPollTimer->start(2000);
        }
    }

    if (m_phase == TestPhase::Starting) {
        if (snapshot.serial.validNmeaCount >= 2) {
            m_phase = TestPhase::Running;
            
            // Rename log file using the detected IMEI if available, otherwise default to UNKNOWN_IMEI
            QString imei = snapshot.device.imei;
            if (imei != "--" && !imei.isEmpty()) {
                Logging::LoggerManager::instance().updateLogIdentity(imei);
            } else {
                Logging::LoggerManager::instance().updateLogIdentity("UNKNOWN_IMEI");
            }

            // Start periodic auto-detection timer if profile is auto and vendor is not yet detected
            const auto& settings = Config::ConfigManager::instance().settings();
            if (settings.gnssProfile == "auto" && (snapshot.gnssModule.vendor == "--" || snapshot.gnssModule.vendor.isEmpty())) {
                sendAutoDetectProbeCommands(); // send immediately
                if (m_autoDetectTimer) {
                    m_autoDetectTimer->start(3000); // repeat every 3 seconds
                }
            }

            if (!m_testTimer->isActive()) {
                m_testTimer->start(1000);
            }

            emit phaseChanged(m_phase);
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
    if (m_autoDetectTimer) {
        m_autoDetectTimer->stop();
    }

    // Finalize log identity if still pending
    QString imei = Protocol::ProtocolDispatcher::instance().currentSnapshot().device.imei;
    if (imei == "--" || imei.isEmpty()) {
        imei = "UNKNOWN_IMEI";
    }
    Logging::LoggerManager::instance().updateLogIdentity(imei);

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
}

void TestController::sendAutoDetectProbeCommands() {
    const auto& s = Config::ConfigManager::instance().settings();
    const auto& snapshot = Protocol::ProtocolDispatcher::instance().currentSnapshot();
    const QString vendor = snapshot.gnssModule.vendor.trimmed();

    if (s.gnssProfile != "auto" || (vendor != "--" && !vendor.isEmpty())) {
        if (m_autoDetectTimer && m_autoDetectTimer->isActive()) {
            m_autoDetectTimer->stop();
        }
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

    // Also send a binary UBX-MON-VER poll as a probe for u-blox modules in case NMEA is disabled/ignored
    QTimer::singleShot(probeCommands.size() * probeSpacingMs, this, [this]() {
        Serial::SerialPortManager::instance().writeBinaryCommand(buildUbxFrame(0x0A, 0x04));
    });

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

    // 1. Enable Interference Monitor (ITFM) for Gen 9 (M9/F9) via UBX-CFG-VALSET (CFG-ITFM-ENABLE)
    QByteArray valsetPayload;
    valsetPayload.append((char)0x00); // version
    valsetPayload.append(0x01);       // layer = RAM
    valsetPayload.append((char)0x00); // reserved
    valsetPayload.append((char)0x00); // reserved
    valsetPayload.append(0x0D);       // keyID LSB
    valsetPayload.append((char)0x00); // keyID
    valsetPayload.append(0x41);       // keyID
    valsetPayload.append(0x10);       // keyID MSB
    valsetPayload.append(0x01);       // value = true
    Serial::SerialPortManager::instance().writeBinaryCommand(buildUbxFrame(0x06, 0x8A, valsetPayload));

    // 2. Enable Interference Monitor (ITFM) for Gen 8 (M8) via UBX-CFG-ITFM
    // Common default payload for enable: bbThreshold=3, cwThreshold=15.
    QByteArray itfmPayload;
    itfmPayload.append((char)0xF3); // bb=3, cw=15 (0xF3)
    itfmPayload.append((char)0x00);
    itfmPayload.append(0x01);       // enable bit (at offset 2 usually maps to bit 16 or enable flag)
    itfmPayload.append((char)0x00);
    itfmPayload.append((char)0x00); // config2 (4 bytes)
    itfmPayload.append((char)0x00);
    itfmPayload.append((char)0x00);
    itfmPayload.append((char)0x00);
    Serial::SerialPortManager::instance().writeBinaryCommand(buildUbxFrame(0x06, 0x39, itfmPayload));

    Serial::SerialPortManager::instance().writeBinaryCommand(buildUbxFrame(0x0A, 0x38)); // MON-RF (M9/F9)
    Serial::SerialPortManager::instance().writeBinaryCommand(buildUbxFrame(0x0A, 0x09)); // MON-HW (M8 fallback)
    m_ubloxConfigSent = true;
}

} // namespace GnssAnalyzer::App
