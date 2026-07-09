#include "analysis/RealtimeAnalyzer.h"
#include "scoring/CnoScoreCalculator.h"
#include "config/ConfigManager.h"
#include <QtMath>
#include <algorithm>
#include <QDebug>

namespace GnssAnalyzer::Analysis {

RealtimeAnalyzer& RealtimeAnalyzer::instance() {
    static RealtimeAnalyzer inst;
    return inst;
}

RealtimeAnalyzer::RealtimeAnalyzer() {
    reset();
}

void RealtimeAnalyzer::reset() {
    m_cnoValues.clear();
    m_svsUsedValues.clear();
    m_svsVisibleValues.clear();
    m_hdopValues.clear();
    m_haccValues.clear();
    m_staticPositions.clear();
    m_staticSpeeds.clear();
    m_events.clear();
    m_snapshotHistory.clear();
    m_cnoScoreValues.clear();
    m_epochCnoResults.clear();

    m_totalSamples = 0;
    m_fix3dCount = 0;
    m_fixLossCount = 0;
    m_longestOutageSeconds = 0;
    m_noFixDurationSeconds = 0;
    m_outageStart = QDateTime();
    m_wasFixValid = true;

    m_rfWarningCount = 0;
    m_rfCriticalCount = 0;
    m_antennaOpenCount = 0;
    m_antennaShortCount = 0;
    m_prevJamming = Model::JammingState::Unknown;
    m_prevAntenna = Model::AntennaStatus::Unknown;

    emit analysisReset();
}

void RealtimeAnalyzer::addEvent(const QString& type, const QString& severity, const QString& message) {
    EventLogRecord ev{ QDateTime::currentDateTime(), type, severity, message };
    m_events.append(ev);
    emit eventOccurred(ev);
}

void RealtimeAnalyzer::processSnapshot(const Model::GnssSnapshot& snapshot) {
    // Update snapshot rolling history
    m_snapshotHistory.append(snapshot);
    if (m_snapshotHistory.size() > 30) {
        m_snapshotHistory.removeFirst();
    }

    // Extract previous history (excluding current snapshot)
    QList<Model::GnssSnapshot> prevHistory = m_snapshotHistory;
    if (!prevHistory.isEmpty()) {
        prevHistory.removeLast();
    }

    const auto& s = Config::ConfigManager::instance().settings();
    auto cnoRes = Scoring::CnoScoreCalculator::instance().calculate(snapshot, s.cnoScoring, prevHistory);
    m_cnoScoreValues.append(cnoRes.score_total);
    m_epochCnoResults.append(cnoRes);

    // 1. Calculate Average C/N0 of Used Satellites
    double sumCno = 0.0;
    int countUsed = 0;
    for (const auto& sat : snapshot.satellites) {
        if (sat.usedInFix) {
            sumCno += sat.cno;
            countUsed++;
        }
    }
    double avgCno = countUsed > 0 ? (sumCno / countUsed) : 0.0;

    m_totalSamples++;
    if (snapshot.fixState.fixValid) {
        m_cnoValues.append(avgCno);
        m_svsUsedValues.append(snapshot.fixState.svsUsed);
        m_svsVisibleValues.append(snapshot.fixState.svsVisible);
        m_hdopValues.append(snapshot.fixState.hdop);
        
        if (snapshot.fixState.hasAccuracy) {
            m_haccValues.append(snapshot.fixState.hAcc);
        }

        m_staticPositions.append(QPointF(snapshot.fixState.longitude, snapshot.fixState.latitude));
        m_staticSpeeds.append(snapshot.fixState.speed);

        if (snapshot.fixState.fixType == Model::FixType::Fix3D) {
            m_fix3dCount++;
        }
    }

    // 2. Lock Transition Monitoring
    if (snapshot.fixState.fixValid != m_wasFixValid) {
        if (!snapshot.fixState.fixValid) {
            m_outageStart = QDateTime::currentDateTime();
            m_fixLossCount++;
            addEvent("FIX_LOST", "WARNING", "GNSS position lock lost.");
        } else {
            if (m_outageStart.isValid()) {
                int outageSec = m_outageStart.secsTo(QDateTime::currentDateTime());
                m_longestOutageSeconds = std::max(m_longestOutageSeconds, outageSec);
                m_outageStart = QDateTime();
            }
            addEvent("FIX_RECOVERED", "INFO", "GNSS position lock restored.");
        }
        m_wasFixValid = snapshot.fixState.fixValid;
    }

    if (!snapshot.fixState.fixValid) {
        m_noFixDurationSeconds++;
    }

    // 3. RF / Jamming Telemetry Changes
    if (snapshot.rf.jammingState != m_prevJamming) {
        if (snapshot.rf.jammingState == Model::JammingState::Warning) {
            m_rfWarningCount++;
            addEvent("RF_WARNING", "WARNING", "Jamming warning threshold crossed.");
        } else if (snapshot.rf.jammingState == Model::JammingState::Critical) {
            m_rfCriticalCount++;
            addEvent("RF_CRITICAL", "CRITICAL", "Critical RF jamming interference detected!");
        }
        m_prevJamming = snapshot.rf.jammingState;
    }

    // 4. Antenna supervisor status changes
    if (snapshot.rf.antennaStatus != m_prevAntenna) {
        if (snapshot.rf.antennaStatus == Model::AntennaStatus::Open) {
            m_antennaOpenCount++;
            addEvent("ANTENNA_OPEN", "WARNING", "Antenna supervisor reports Open Circuit.");
        } else if (snapshot.rf.antennaStatus == Model::AntennaStatus::Short) {
            m_antennaShortCount++;
            addEvent("ANTENNA_SHORT", "CRITICAL", "Antenna supervisor reports Short Circuit!");
        }
        m_prevAntenna = snapshot.rf.antennaStatus;
    }
}

double RealtimeAnalyzer::averageCno() const {
    if (m_cnoValues.isEmpty()) return 0.0;
    double sum = 0.0;
    for (double val : m_cnoValues) sum += val;
    return sum / m_cnoValues.size();
}

double RealtimeAnalyzer::averageSvsUsed() const {
    if (m_svsUsedValues.isEmpty()) return 0.0;
    double sum = 0.0;
    for (int val : m_svsUsedValues) sum += val;
    return sum / m_svsUsedValues.size();
}

double RealtimeAnalyzer::averageSvsVisible() const {
    if (m_svsVisibleValues.isEmpty()) return 0.0;
    double sum = 0.0;
    for (int val : m_svsVisibleValues) sum += val;
    return sum / m_svsVisibleValues.size();
}

double RealtimeAnalyzer::averageHdop() const {
    if (m_hdopValues.isEmpty()) return 99.0;
    double sum = 0.0;
    for (double val : m_hdopValues) sum += val;
    return sum / m_hdopValues.size();
}

double RealtimeAnalyzer::averageHacc() const {
    if (m_haccValues.isEmpty()) return 0.0;
    double sum = 0.0;
    for (double val : m_haccValues) sum += val;
    return sum / m_haccValues.size();
}

double RealtimeAnalyzer::fix3dRatio() const {
    if (m_totalSamples == 0) return 0.0;
    return static_cast<double>(m_fix3dCount) / m_totalSamples;
}

double RealtimeAnalyzer::averageStaticSpeed() const {
    if (m_staticSpeeds.isEmpty()) return 0.0;
    double sum = 0.0;
    for (double val : m_staticSpeeds) sum += val;
    return sum / m_staticSpeeds.size();
}

double RealtimeAnalyzer::maxStaticSpeed() const {
    if (m_staticSpeeds.isEmpty()) return 0.0;
    double maxSpeed = 0.0;
    for (double val : m_staticSpeeds) {
        maxSpeed = std::max(maxSpeed, val);
    }
    return maxSpeed;
}

double RealtimeAnalyzer::calculateCEP95() const {
    if (m_staticPositions.size() < 5) return 0.0;

    // 1. Calculate Mean Lat/Lon Center
    double sumLat = 0.0, sumLon = 0.0;
    for (const auto& pos : m_staticPositions) {
        sumLat += pos.y(); // latitude
        sumLon += pos.x(); // longitude
    }
    double meanLat = sumLat / m_staticPositions.size();
    double meanLon = sumLon / m_staticPositions.size();

    // 2. Convert offsets to local meter values (1 deg = 111,000m approx)
    std::vector<double> distances;
    distances.reserve(m_staticPositions.size());

    double latMetersPerDegree = 111000.0;
    double lonMetersPerDegree = 111000.0 * qCos(qDegreesToRadians(meanLat));

    for (const auto& pos : m_staticPositions) {
        double dx = (pos.x() - meanLon) * lonMetersPerDegree;
        double dy = (pos.y() - meanLat) * latMetersPerDegree;
        double dist = qSqrt(dx * dx + dy * dy);
        distances.push_back(dist);
    }

    // 3. Sort ascendingly to find the 95th percentile
    std::sort(distances.begin(), distances.end());
    size_t idx95 = static_cast<size_t>(distances.size() * 0.95);
    if (idx95 >= distances.size()) idx95 = distances.size() - 1;

    return distances[idx95];
}

double RealtimeAnalyzer::averageCnoScore() const {
    if (m_cnoScoreValues.isEmpty()) return 100.0;
    double sum = 0.0;
    for (double val : m_cnoScoreValues) sum += val;
    return sum / m_cnoScoreValues.size();
}

double RealtimeAnalyzer::averageCnoScoreLastN(int n) const {
    if (m_cnoScoreValues.isEmpty()) return 100.0;
    int count = std::min(n, static_cast<int>(m_cnoScoreValues.size()));
    double sum = 0.0;
    for (int i = 0; i < count; ++i) {
        sum += m_cnoScoreValues[m_cnoScoreValues.size() - 1 - i];
    }
    return count > 0 ? (sum / count) : 100.0;
}

Scoring::CnoScoreResult RealtimeAnalyzer::averageCnoScoreResult() const {
    Scoring::CnoScoreResult res;
    if (m_epochCnoResults.isEmpty()) {
        return res;
    }

    double total = 0.0, core = 0.0, avail = 0.0, penalty = 0.0, avgTop4 = 0.0;
    int usedSats = 0, goodSats = 0, weakPersist = 0;

    for (const auto& r : m_epochCnoResults) {
        total += r.score_total;
        core += r.score_core;
        avail += r.score_availability;
        penalty += r.penalty_temporal;
        avgTop4 += r.avg_top4_cno;
        usedSats += r.used_satellite_count;
        goodSats += r.good_satellite_count;
        weakPersist += r.weak_persistent_satellite_count;
    }

    double size = static_cast<double>(m_epochCnoResults.size());
    res.score_total = total / size;
    res.score_core = core / size;
    res.score_availability = avail / size;
    res.penalty_temporal = penalty / size;
    res.avg_top4_cno = avgTop4 / size;
    res.used_satellite_count = qRound(usedSats / size);
    res.good_satellite_count = qRound(goodSats / size);
    res.weak_persistent_satellite_count = qRound(weakPersist / size);

    // Use last epoch's satellites as representative
    res.top_core_satellites = m_epochCnoResults.last().top_core_satellites;
    res.weak_penalized_satellites = m_epochCnoResults.last().weak_penalized_satellites;

    return res;
}

} // namespace GnssAnalyzer::Analysis
