#ifndef REALTIME_ANALYZER_H
#define REALTIME_ANALYZER_H

#include <QObject>
#include <QVector>
#include <QPointF>
#include "model/GnssSnapshot.h"
#include "scoring/CnoScoreCalculator.h"

namespace GnssAnalyzer::Analysis {

struct EventLogRecord {
    QDateTime timestamp;
    QString type;
    QString severity;
    QString message;
};

class RealtimeAnalyzer : public QObject {
    Q_OBJECT
public:
    static RealtimeAnalyzer& instance();

    void reset();

    // Accumulated Statistics
    double averageCno() const;
    double averageSvsUsed() const;
    double averageSvsVisible() const;
    double averageHdop() const;
    double averageHacc() const;
    double fix3dRatio() const;

    int fixLossCount() const { return m_fixLossCount; }
    int longestOutageSeconds() const { return m_longestOutageSeconds; }
    int noFixDurationSeconds() const { return m_noFixDurationSeconds; }
    int rfWarningCount() const { return m_rfWarningCount; }
    int rfCriticalCount() const { return m_rfCriticalCount; }
    int antennaOpenCount() const { return m_antennaOpenCount; }
    int antennaShortCount() const { return m_antennaShortCount; }

    double calculateCEP95() const;
    double averageStaticSpeed() const;
    double maxStaticSpeed() const;
    double averageCnoScore() const;
    double averageCnoScoreLastN(int n) const;
    Scoring::CnoScoreResult averageCnoScoreResult() const;

    const QVector<EventLogRecord>& eventLogs() const { return m_events; }
    const QList<Model::GnssSnapshot>& snapshotHistory() const { return m_snapshotHistory; }

signals:
    void eventOccurred(const EventLogRecord& event);
    void analysisReset();

public slots:
    void processSnapshot(const Model::GnssSnapshot& snapshot);

private:
    RealtimeAnalyzer();
    ~RealtimeAnalyzer() = default;
    RealtimeAnalyzer(const RealtimeAnalyzer&) = delete;
    RealtimeAnalyzer& operator=(const RealtimeAnalyzer&) = delete;

    QVector<double> m_cnoValues;
    QVector<int> m_svsUsedValues;
    QVector<int> m_svsVisibleValues;
    QVector<double> m_hdopValues;
    QVector<double> m_haccValues;
    QVector<QPointF> m_staticPositions;
    QVector<double> m_staticSpeeds;

    // Fix stability
    int m_totalSamples = 0;
    int m_fix3dCount = 0;
    int m_fixLossCount = 0;
    int m_longestOutageSeconds = 0;
    int m_noFixDurationSeconds = 0;
    QDateTime m_outageStart;
    bool m_wasFixValid = true;
    bool m_isFixStateInitialized = false;

    // RF / Antenna stats
    int m_rfWarningCount = 0;
    int m_rfCriticalCount = 0;
    int m_antennaOpenCount = 0;
    int m_antennaShortCount = 0;
    Model::JammingState m_prevJamming = Model::JammingState::Unknown;
    Model::AntennaStatus m_prevAntenna = Model::AntennaStatus::Unknown;

    // Event logger list
    QVector<EventLogRecord> m_events;

    QList<Model::GnssSnapshot> m_snapshotHistory;
    QVector<double> m_cnoScoreValues;
    QVector<Scoring::CnoScoreResult> m_epochCnoResults;

    void addEvent(const QString& type, const QString& severity, const QString& message);
};

} // namespace GnssAnalyzer::Analysis

#endif // REALTIME_ANALYZER_H
