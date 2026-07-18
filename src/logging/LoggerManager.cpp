#include "logging/LoggerManager.h"
#include "analysis/WindowAnalyzer.h"
#include "protocol/ProtocolDispatcher.h"
#include "serial/SerialPortManager.h"
#include "config/ConfigManager.h"
#include "config/TranslationManager.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDir>
#include <QCoreApplication>
#include <QDebug>
#include <QFileInfo>

namespace GnssAnalyzer::Logging {

LoggerManager& LoggerManager::instance() {
    static LoggerManager inst;
    return inst;
}

LoggerManager::LoggerManager() {
    // Connect to serial port manager for direct raw bytes logging
    connect(&Serial::SerialPortManager::instance(), &Serial::SerialPortManager::rawBytesLogged,
            this, &LoggerManager::logRawData);
    connect(&Protocol::ProtocolDispatcher::instance(), &Protocol::ProtocolDispatcher::snapshotUpdated,
            this, &LoggerManager::handleSnapshotUpdated);
}

LoggerManager::~LoggerManager() {
    stopLogging();
}

void LoggerManager::ensureDirExists(const QString& dirPath) const {
    QDir dir(dirPath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
}

QString LoggerManager::getLogPath(const QString& configDir, const QString& ext) const {
    // Resolve absolute path or application folder path
    QString root = configDir;
    if (QDir::isRelativePath(root)) {
        QString appDirPath = qEnvironmentVariable("APPIMAGE");
        if (!appDirPath.isEmpty()) {
            QFileInfo info(appDirPath);
            appDirPath = info.absolutePath();
        } else {
            appDirPath = QCoreApplication::applicationDirPath();
        }
        root = QDir(appDirPath).filePath(root);
    }
    
    QString dayFolder = QDir(root).filePath(m_dateStr);
    ensureDirExists(dayFolder);

    QString dateTemp = m_dateStr;
    dateTemp.replace("-", "");

    QString timeTemp = m_timestampStr;
    timeTemp.replace("-", "").replace(":", "");
    
    QString fileName = QString("%1_%2_IMEI-%3.%4")
        .arg(dateTemp)
        .arg(timeTemp)
        .arg(m_imei)
        .arg(ext);
        
    return QDir(dayFolder).filePath(fileName);
}

bool LoggerManager::startLogging(const QString& imei) {
    stopLogging();
    
    m_imei = imei.isEmpty() ? "UNKNOWN" : imei;
    QDateTime now = QDateTime::currentDateTime();
    m_dateStr = now.toString("yyyy-MM-dd");
    m_timestampStr = now.toString("hh:mm:ss");

    const auto& paths = Config::ConfigManager::instance().settings().logPaths;

    // 1. Open Raw File
    QString rawPath = getLogPath(paths.rawDir, "raw.log");
    m_rawFile.setFileName(rawPath);
    if (m_rawFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        m_rawStream.setDevice(&m_rawFile);
        m_rawStream << "pc_time,direction,data\n";
    } else {
        qWarning() << "Failed to open raw log file:" << rawPath;
    }

    // 2. Open Events File
    QString eventPath = getLogPath(paths.eventsDir, "events.csv");
    m_eventFile.setFileName(eventPath);
    if (m_eventFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        m_eventStream.setDevice(&m_eventFile);
        m_eventStream << "time,event_type,severity,message\n";
    }

    // 3. Open Windows File
    QString winPath = getLogPath(paths.windowsDir, "windows.csv");
    m_windowFile.setFileName(winPath);
    if (m_windowFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        m_windowStream.setDevice(&m_windowFile);
        m_windowStream << "window_index,start_s,end_s,avg_cno_used,used_sv,visible_sv,avg_hacc_m,avg_hdop,window_score\n";
    }

    // Connect signals
    connect(&Analysis::RealtimeAnalyzer::instance(), &Analysis::RealtimeAnalyzer::eventOccurred,
            this, &LoggerManager::handleEventOccurred);
            
    connect(&Analysis::WindowAnalyzer::instance(), &Analysis::WindowAnalyzer::windowAdded,
            this, &LoggerManager::handleWindowAdded);

    m_isLogging = true;
    return true;
}

void LoggerManager::stopLogging() {
    if (!m_isLogging) return;

    disconnect(&Analysis::RealtimeAnalyzer::instance(), &Analysis::RealtimeAnalyzer::eventOccurred, this, nullptr);
    disconnect(&Analysis::WindowAnalyzer::instance(), &Analysis::WindowAnalyzer::windowAdded, this, nullptr);

    if (m_rawFile.isOpen()) {
        m_rawStream.flush();
        m_rawFile.close();
    }
    if (m_eventFile.isOpen()) {
        m_eventStream.flush();
        m_eventFile.close();
    }
    if (m_windowFile.isOpen()) {
        m_windowStream.flush();
        m_windowFile.close();
    }

    m_isLogging = false;
}

void LoggerManager::logRawData(const QByteArray& data, bool isRx) {
    if (!m_isLogging || !m_rawFile.isOpen()) return;

    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-ddThh:mm:ss.zzzZ");
    QString direction = isRx ? "RX" : "TX";
    
    // Write line formatted
    m_rawStream << timestamp << "," << direction << "," << QString::fromUtf8(data).trimmed() << "\n";
}

void LoggerManager::handleSnapshotUpdated(const Model::GnssSnapshot& snapshot) {
    if (!m_isLogging || !snapshot.device.valid) return;
    if (snapshot.device.imei.isEmpty() || snapshot.device.imei == "--") return;
    if (m_imei == snapshot.device.imei) return;
    updateLogIdentity(snapshot.device.imei);
}

void LoggerManager::handleEventOccurred(const Analysis::EventLogRecord& event) {
    if (!m_isLogging || !m_eventFile.isOpen()) return;

    m_eventStream << "\"" << event.timestamp.toString("yyyy-MM-ddThh:mm:ss.zzzZ") << "\",\""
                  << event.type << "\",\""
                  << event.severity << "\",\""
                  << event.message << "\"\n";
    m_eventStream.flush();
}

void LoggerManager::handleWindowAdded(const Model::WindowSummary& w) {
    if (!m_isLogging || !m_windowFile.isOpen()) return;

    m_windowStream << w.windowIndex << ","
                   << w.startSecond << ","
                   << w.endSecond << ","
                   << w.avgCno << ","
                   << w.avgSvsUsed << ","
                   << w.avgSvsVisible << ","
                   << w.avgHacc << ","
                   << w.avgHdop << ","
                   << w.windowScore << "\n";
    m_windowStream.flush();
}

void LoggerManager::writeSummaryLog(const Model::ScoreResult& scores, const Model::DiagnosisResult& diag) {
    if (!m_isLogging) return;

    const auto& s = Config::ConfigManager::instance().settings();
    const auto& paths = s.logPaths;
    auto& a = Analysis::RealtimeAnalyzer::instance();
    auto snapshot = Protocol::ProtocolDispatcher::instance().currentSnapshot();

    // 1. Write Summary JSON file
    QJsonObject root;
    
    QJsonObject device;
    device.insert("imei", snapshot.device.imei);
    device.insert("device_type", snapshot.device.deviceType);
    device.insert("device_firmware", snapshot.device.deviceFirmware);
    root.insert("device", device);

    QJsonObject gnss;
    gnss.insert("vendor", snapshot.gnssModule.vendor);
    gnss.insert("module", snapshot.gnssModule.moduleName);
    gnss.insert("protocol_version", snapshot.gnssModule.protocolVersion);
    gnss.insert("profile", s.gnssProfile);
    root.insert("gnss", gnss);

    QJsonObject test;
    test.insert("start_time", QDateTime::currentDateTime().toString(Qt::ISODate));
    test.insert("duration_seconds", s.testDurationSeconds);
    test.insert("window_seconds", s.windowSeconds);
    test.insert("static_position_test", s.staticPositionTest);
    root.insert("test", test);

    QJsonObject signal;
    signal.insert("avg_cno_used", a.averageCno());
    signal.insert("avg_used_satellites", a.averageSvsUsed());
    signal.insert("avg_visible_satellites", a.averageSvsVisible());
    root.insert("signal", signal);

    QJsonObject accuracy;
    accuracy.insert("avg_hacc_m", a.averageHacc());
    accuracy.insert("avg_hdop", a.averageHdop());
    root.insert("accuracy", accuracy);

    QJsonObject fix;
    fix.insert("fix_3d_ratio", a.fix3dRatio());
    fix.insert("fix_loss_count", a.fixLossCount());
    fix.insert("longest_outage_s", a.longestOutageSeconds());
    fix.insert("total_no_fix_duration_s", a.noFixDurationSeconds());
    root.insert("fix", fix);

    if (s.staticPositionTest) {
        QJsonObject staticStab;
        staticStab.insert("cep95_m", a.calculateCEP95());
        staticStab.insert("avg_static_speed_kmh", a.averageStaticSpeed());
        staticStab.insert("max_static_speed_kmh", a.maxStaticSpeed());
        staticStab.insert("profile", scores.stabilityBreakdown.profileName);
        staticStab.insert("score", scores.stabilityBreakdown.scoreTotal);
        staticStab.insert("cep95_penalty", scores.stabilityBreakdown.cep95Penalty);
        staticStab.insert("avg_static_speed_penalty", scores.stabilityBreakdown.avgStaticSpeedPenalty);
        staticStab.insert("max_static_speed_penalty", scores.stabilityBreakdown.maxStaticSpeedPenalty);
        QJsonArray penaltyReasons;
        for (const auto& reason : scores.stabilityBreakdown.penaltyReasons) {
            penaltyReasons.append(reason);
        }
        staticStab.insert("penalty_reasons", penaltyReasons);
        root.insert("static_stability", staticStab);
    }

    QJsonObject rf;
    rf.insert("jamming_warning_count", a.rfWarningCount());
    rf.insert("jamming_critical_count", a.rfCriticalCount());
    rf.insert("noise_per_ms", snapshot.rf.noisePerMs);
    rf.insert("cw_suppression", snapshot.rf.cwSuppression);
    rf.insert("agc_monitor", snapshot.rf.agcMonitor);
    rf.insert("antenna_status", snapshot.rf.antennaStatus == Model::AntennaStatus::Normal ? "Normal" :
                                snapshot.rf.antennaStatus == Model::AntennaStatus::Open ? "Open" :
                                snapshot.rf.antennaStatus == Model::AntennaStatus::Short ? "Short" : "Unknown");
    root.insert("rf", rf);

    QJsonObject serial;
    serial.insert("rx_bytes", static_cast<qint64>(snapshot.serial.rxBytes));
    serial.insert("tx_bytes", static_cast<qint64>(snapshot.serial.txBytes));
    serial.insert("invalid_checksum_count", static_cast<qint64>(snapshot.serial.invalidChecksumCount));
    serial.insert("parser_error_count", static_cast<qint64>(snapshot.serial.parserErrorCount));
    serial.insert("unknown_message_count", static_cast<qint64>(snapshot.serial.unknownMessageCount));
    serial.insert("fragmented_packets", static_cast<qint64>(snapshot.serial.fragmentedPackets));
    serial.insert("reassembled_packets", static_cast<qint64>(snapshot.serial.reassembledPackets));
    serial.insert("malformed_packets", static_cast<qint64>(snapshot.serial.malformedPackets));
    root.insert("serial", serial);

    QJsonObject scoreObj;
    scoreObj.insert("signal", scores.signal);
    scoreObj.insert("accuracy", scores.accuracy);
    scoreObj.insert("fix", scores.fix);
    scoreObj.insert("stability", scores.stability);
    scoreObj.insert("rf", scores.rf);
    scoreObj.insert("serial", scores.serial);
    scoreObj.insert("overall", scores.overall);
    root.insert("score", scoreObj);

    QJsonObject diagnosis;
    diagnosis.insert("suspected_cause", diag.cause);
    diagnosis.insert("confidence", diag.confidence);
    diagnosis.insert("evidence", diag.evidence);
    diagnosis.insert("recommended_action", diag.action);
    diagnosis.insert("result", diag.result);
    
    // Fuzzy Logic Details
    const auto& tm = Config::TranslationManager::instance();
    auto translateFuzzyValue = [&](const QString& val) -> QString {
        if (val == "Good") return tm.translate("fuzzy_val_good");
        if (val == "Suspect") return tm.translate("fuzzy_val_suspect");
        if (val == "Fault") return tm.translate("fuzzy_val_fault");
        if (val == "Poor") return tm.translate("fuzzy_val_poor");
        if (val == "Marginal") return tm.translate("fuzzy_val_marginal");
        if (val == "Severe") return tm.translate("fuzzy_val_severe");
        if (val == "Moderate") return tm.translate("fuzzy_val_moderate");
        if (val == "None") return tm.translate("fuzzy_val_none");
        if (val == "Indeterminate") return tm.translate("fuzzy_val_indeterminate");
        if (val == "Indeterminate (masked by interference)") return tm.translate("fuzzy_val_masked");
        if (val == "N/A (No dummy load)") return tm.translate("fuzzy_val_na_dummy");
        return val;
    };

    diagnosis.insert("fuzzy_antenna_health", translateFuzzyValue(diag.fuzzyAntennaHealth));
    diagnosis.insert("fuzzy_position_quality", translateFuzzyValue(diag.fuzzyPositionQuality));
    diagnosis.insert("fuzzy_external_interference", translateFuzzyValue(diag.fuzzyExternalInterference));
    diagnosis.insert("fuzzy_module_health", translateFuzzyValue(diag.fuzzyModuleHealth));
    
    root.insert("diagnosis", diagnosis);

    QString summaryPathJson = getLogPath(paths.summaryDir, "summary.json");
    QFile jsonFile(summaryPathJson);
    if (jsonFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QJsonDocument doc(root);
        jsonFile.write(doc.toJson(QJsonDocument::Indented));
        jsonFile.close();
    }



    // 2. Write Summary CSV file
    QString summaryPathCsv = getLogPath(paths.summaryDir, "summary.csv");
    QFile csvFile(summaryPathCsv);
    if (csvFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream csvStream(&csvFile);
        
        // Write headers and data rows
        csvStream << "imei,device_type,overall_score,result,avg_cno,used_sv,avg_hdop,cep95_m,jamming,antenna\n";
        
        QString antStatus = snapshot.rf.antennaStatus == Model::AntennaStatus::Normal ? "Normal" :
                           snapshot.rf.antennaStatus == Model::AntennaStatus::Open ? "Open" :
                           snapshot.rf.antennaStatus == Model::AntennaStatus::Short ? "Short" : "Unknown";
                           
        csvStream << snapshot.device.imei << ","
                  << snapshot.device.deviceType << ","
                  << scores.overall << ","
                  << diag.result << ","
                  << a.averageCno() << ","
                  << a.averageSvsUsed() << ","
                  << a.averageHdop() << ","
                  << (s.staticPositionTest ? a.calculateCEP95() : 0.0) << ","
                  << (a.rfCriticalCount() > 0 ? "Jamming" : "NoJamming") << ","
                  << antStatus << "\n";
                  
        csvFile.close();
    }
}

void LoggerManager::updateLogIdentity(const QString& imei) {
    if (imei.isEmpty() || imei == "--" || imei == m_imei) {
        return;
    }

    const auto& paths = Config::ConfigManager::instance().settings().logPaths;
    QString previousImei = m_imei;
    m_imei = imei;

    auto renameOpenFile = [&](QFile& file, QTextStream& stream, const QString& dir, const QString& ext) {
        if (!file.isOpen()) return;
        stream.flush();
        QString oldPath = file.fileName();
        QString newPath = getLogPath(dir, ext);
        if (oldPath == newPath) return;

        file.close();
        QFile::remove(newPath);
        if (!QFile::rename(oldPath, newPath)) {
            qWarning() << "Failed to rename log file from" << oldPath << "to" << newPath << "after IMEI update from" << previousImei << "to" << imei;
            file.setFileName(oldPath);
            file.open(QIODevice::Append | QIODevice::Text);
            stream.setDevice(&file);
            return;
        }

        file.setFileName(newPath);
        file.open(QIODevice::Append | QIODevice::Text);
        stream.setDevice(&file);
    };

    renameOpenFile(m_rawFile, m_rawStream, paths.rawDir, "raw.log");
    renameOpenFile(m_eventFile, m_eventStream, paths.eventsDir, "events.csv");
    renameOpenFile(m_windowFile, m_windowStream, paths.windowsDir, "windows.csv");
}

} // namespace GnssAnalyzer::Logging
