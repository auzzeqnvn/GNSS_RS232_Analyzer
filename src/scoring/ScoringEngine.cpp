#include "scoring/ScoringEngine.h"
#include "analysis/RealtimeAnalyzer.h"
#include "config/ConfigManager.h"
#include "protocol/ProtocolDispatcher.h"
#include <algorithm>
#include <QtMath>
#include <QDebug>

namespace GnssAnalyzer::Scoring {

ScoringEngine& ScoringEngine::instance() {
    static ScoringEngine inst;
    return inst;
}

Model::ScoreResult ScoringEngine::calculateFinalScores() {
    Model::ScoreResult res;
    res.signal = calculateSignalScore();
    res.accuracy = calculateAccuracyScore();
    res.fix = calculateFixScore();
    res.stabilityBreakdown = calculateStabilityBreakdown();
    res.stability = res.stabilityBreakdown.scoreTotal;
    res.rf = calculateRfScore();
    res.serial = calculateSerialScore();

    // Overall weights calculation
    const auto& s = Config::ConfigManager::instance().settings();
    double wSig = s.weights.signal;
    double wAcc = s.weights.accuracy;
    double wFix = s.weights.fix;
    double wStab = s.weights.stability;
    double wRf = s.weights.rf;

    bool enableRf = true;
    if (s.gnssProfile == "nmea_only") {
        enableRf = false;
    } else if (s.gnssProfile == "auto") {
        auto snapshot = Protocol::ProtocolDispatcher::instance().currentSnapshot();
        QString vendor = snapshot.gnssModule.vendor.toLower();
        if (vendor.contains("ublox") || vendor.contains("quectel")) {
            enableRf = true;
        } else {
            enableRf = false;
        }
    } else if (s.gnssProfile == "ublox" || s.gnssProfile == "quectel") {
        enableRf = true;
    }

    if (!enableRf) {
        wRf = 0.0;
    }

    double sum = wSig + wAcc + wFix + wStab + wRf;
    if (sum > 0.0) {
        // Normalize remaining active weights to sum up to 1.0
        wSig /= sum;
        wAcc /= sum;
        wFix /= sum;
        wStab /= sum;
        wRf /= sum;
    }

    double overall = (res.signal * wSig) +
                     (res.accuracy * wAcc) +
                     (res.fix * wFix) +
                     (res.stability * wStab) +
                     (res.rf * wRf);

    res.overall = std::max(10.0, std::min(100.0, overall));
    return res;
}

double ScoringEngine::calculateSignalScore() {
    auto& a = Analysis::RealtimeAnalyzer::instance();
    const auto& s = Config::ConfigManager::instance().settings();

    if (s.cnoScoring.enabled) {
        return a.averageCnoScore();
    }

    double avgCno = a.averageCno();
    double avgSvs = a.averageSvsUsed();

    if (avgCno == 0.0) return 10.0;

    double score = 100.0;

    // C/N0 average penalties
    double thEx = s.thresholds.cno.excellent;
    double thGd = s.thresholds.cno.good;
    double thFr = s.thresholds.cno.fair;

    if (avgCno < thEx) score -= (thEx - avgCno) * 3.0;
    if (avgCno < thGd) score -= (thGd - avgCno) * 4.0;
    if (avgCno < thFr) score -= (thFr - avgCno) * 6.0;

    // Satellites count penalty
    if (avgSvs < 12) score -= (12 - avgSvs) * 2.0;
    if (avgSvs < 8) score -= (8 - avgSvs) * 4.0;

    return std::max(10.0, std::min(100.0, score));
}

double ScoringEngine::calculateAccuracyScore() {
    auto& a = Analysis::RealtimeAnalyzer::instance();
    const auto& s = Config::ConfigManager::instance().settings();

    double avgAcc = a.averageHacc();
    double avgHdop = a.averageHdop();

    double score = 100.0;

    // Accuracy limits
    if (avgAcc > 0.0) {
        double thAccEx = s.thresholds.accuracy.excellent;
        double thAccGd = s.thresholds.accuracy.good;
        if (avgAcc > thAccEx) score -= (avgAcc - thAccEx) * s.accuracyScoring.accuracyPenaltyPerMeterAfterExcellent;
        if (avgAcc > thAccGd) score -= (avgAcc - thAccGd) * s.accuracyScoring.accuracyPenaltyPerMeterAfterGood;
    }

    // HDOP limits
    double thHdopEx = s.thresholds.hdop.excellent;
    if (avgHdop > thHdopEx) score -= (avgHdop - thHdopEx) * s.accuracyScoring.hdopPenaltyPerUnitAfterExcellent;

    return std::max(10.0, std::min(100.0, score));
}

double ScoringEngine::calculateFixScore() {
    auto& a = Analysis::RealtimeAnalyzer::instance();
    const auto& s = Config::ConfigManager::instance().settings();
    
    double score = a.fix3dRatio() * 100.0;
    
    if (a.fixLossCount() > 0) {
        score -= (a.fixLossCount() * s.fixScoring.fixLossPenalty);
        score -= (a.longestOutageSeconds() * s.fixScoring.outagePenaltyPerSecond);
    }

    return std::max(10.0, std::min(100.0, score));
}

double ScoringEngine::calculateStabilityScore() {
    return calculateStabilityBreakdown().scoreTotal;
}

Model::ScoreResult::StabilityBreakdown ScoringEngine::calculateStabilityBreakdown() const {
    Model::ScoreResult::StabilityBreakdown breakdown;
    const auto& s = Config::ConfigManager::instance().settings();
    if (!s.staticPositionTest) {
        breakdown.scoreTotal = 100.0;
        breakdown.penaltyReasons.append("Static position test disabled.");
        return breakdown;
    }

    auto& a = Analysis::RealtimeAnalyzer::instance();
    double cep95 = a.calculateCEP95();
    double avgSpeed = a.averageStaticSpeed();
    double maxSpeed = a.maxStaticSpeed();

    const QString profileName = s.staticStability.profile;
    const auto profile = s.staticStability.profiles.value(profileName, Config::StaticStabilityProfile());
    breakdown.profileName = profileName;
    breakdown.cep95M = cep95;
    breakdown.avgStaticSpeedKmh = avgSpeed;
    breakdown.maxStaticSpeedKmh = maxSpeed;

    double score = 100.0;

    if (cep95 > profile.cep95.idealM) {
        breakdown.cep95Penalty += (cep95 - profile.cep95.idealM) * profile.cep95.penaltyPerMeterAfterIdeal;
    }
    if (cep95 > profile.cep95.poorM) {
        breakdown.cep95Penalty += (cep95 - profile.cep95.poorM) * profile.cep95.penaltyPerMeterAfterPoor;
    }
    if (breakdown.cep95Penalty > 0.0) {
        score -= breakdown.cep95Penalty;
        breakdown.penaltyReasons.append(QString("CEP95 = %1 m vuot nguong ly tuong %2 m, tru %3 diem.")
                                        .arg(cep95, 0, 'f', 3)
                                        .arg(profile.cep95.idealM, 0, 'f', 1)
                                        .arg(breakdown.cep95Penalty, 0, 'f', 2));
    }

    if (avgSpeed > profile.staticSpeed.warningKmh) {
        breakdown.avgStaticSpeedPenalty += (avgSpeed - profile.staticSpeed.warningKmh) * profile.staticSpeed.avgPenaltyPerKmhAfterWarning;
    }
    if (breakdown.avgStaticSpeedPenalty > 0.0) {
        score -= breakdown.avgStaticSpeedPenalty;
        breakdown.penaltyReasons.append(QString("Toc do tinh trung binh = %1 km/h vuot nguong %2 km/h, tru %3 diem.")
                                        .arg(avgSpeed, 0, 'f', 3)
                                        .arg(profile.staticSpeed.warningKmh, 0, 'f', 3)
                                        .arg(breakdown.avgStaticSpeedPenalty, 0, 'f', 2));
    }

    if (maxSpeed > profile.staticSpeed.poorKmh) {
        breakdown.maxStaticSpeedPenalty += (maxSpeed - profile.staticSpeed.poorKmh) * profile.staticSpeed.maxPenaltyPerKmhAfterWarning;
    }
    if (breakdown.maxStaticSpeedPenalty > 0.0) {
        score -= breakdown.maxStaticSpeedPenalty;
        breakdown.penaltyReasons.append(QString("Toc do tinh cuc dai = %1 km/h vuot nguong %2 km/h, tru %3 diem.")
                                        .arg(maxSpeed, 0, 'f', 3)
                                        .arg(profile.staticSpeed.poorKmh, 0, 'f', 3)
                                        .arg(breakdown.maxStaticSpeedPenalty, 0, 'f', 2));
    }

    breakdown.scoreTotal = std::max(10.0, std::min(100.0, score));
    return breakdown;
}

double ScoringEngine::calculateRfScore() {
    auto& a = Analysis::RealtimeAnalyzer::instance();
    const auto& s = Config::ConfigManager::instance().settings();

    double score = 100.0;

    if (a.rfCriticalCount() > 0) {
        score -= s.rfScoring.criticalJammingPenalty;
    } else if (a.rfWarningCount() > 0) {
        score -= s.rfScoring.warningJammingPenalty;
    }

    // Antenna errors
    if (a.antennaShortCount() > 0) score -= s.rfScoring.antennaShortPenalty;
    if (a.antennaOpenCount() > 0) score -= s.rfScoring.antennaOpenPenalty;

    return std::max(10.0, std::min(100.0, score));
}

double ScoringEngine::calculateSerialScore() {
    // Sync statistics from Protocol snapshot
    auto stats = Protocol::ProtocolDispatcher::instance().currentSnapshot().serial;
    quint64 total = stats.validNmeaCount + stats.invalidChecksumCount + stats.parserErrorCount;
    if (total == 0) return 100.0;

    double errRate = static_cast<double>(stats.invalidChecksumCount + stats.parserErrorCount) / total;
    double score = 100.0 - (errRate * 250.0);

    if (stats.framingErrorCount > 0) score -= 5.0;
    if (stats.parityErrorCount > 0) score -= 5.0;
    if (stats.overrunErrorCount > 0) score -= 5.0;

    return std::max(10.0, std::min(100.0, score));
}

} // namespace GnssAnalyzer::Scoring
