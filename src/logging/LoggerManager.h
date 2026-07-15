#ifndef LOGGER_MANAGER_H
#define LOGGER_MANAGER_H

#include <QObject>
#include <QFile>
#include <QTextStream>
#include "model/GnssSnapshot.h"
#include "analysis/RealtimeAnalyzer.h"

namespace GnssAnalyzer::Logging {

class LoggerManager : public QObject {
    Q_OBJECT
public:
    static LoggerManager& instance();

    bool startLogging(const QString& imei);
    void stopLogging();
    
    bool isLogging() const { return m_isLogging; }

    void logRawData(const QByteArray& data, bool isRx);
    void writeSummaryLog(const Model::ScoreResult& scores, const Model::DiagnosisResult& diag);

public slots:
    void handleEventOccurred(const Analysis::EventLogRecord& event);
    void handleWindowAdded(const Model::WindowSummary& window);
    void handleSnapshotUpdated(const Model::GnssSnapshot& snapshot);

    void updateLogIdentity(const QString& imei);

private:
    LoggerManager();
    ~LoggerManager();
    LoggerManager(const LoggerManager&) = delete;
    LoggerManager& operator=(const LoggerManager&) = delete;

    bool m_isLogging = false;
    QString m_imei;
    QString m_timestampStr;
    QString m_dateStr;

    // File references
    QFile m_rawFile;
    QTextStream m_rawStream;

    QFile m_eventFile;
    QTextStream m_eventStream;

    QFile m_windowFile;
    QTextStream m_windowStream;

    // Helpers
    QString getLogPath(const QString& configDir, const QString& ext) const;
    void ensureDirExists(const QString& dirPath) const;
};

} // namespace GnssAnalyzer::Logging

#endif // LOGGER_MANAGER_H
