#include "scoring/CnoScoreCalculator.h"
#include <algorithm>
#include <QtMath>
#include <QDebug>

namespace GnssAnalyzer::Scoring {

CnoScoreCalculator& CnoScoreCalculator::instance() {
    static CnoScoreCalculator inst;
    return inst;
}

CnoScoreResult CnoScoreCalculator::calculate(
    const Model::GnssSnapshot& currentSnapshot,
    const Config::CnoScoringConfig& config,
    const QList<Model::GnssSnapshot>& history
) {
    CnoScoreResult res;

    if (!config.enabled) {
        return res;
    }

    // 1. Gather candidate satellites (valid C/N0 and used/tracked status)
    QVector<Model::SatelliteInfo> candidates;
    for (const auto& sat : currentSnapshot.satellites) {
        if (sat.cno > 0.0) {
            if (!config.useOnlySatellitesUsedInFix || sat.usedInFix) {
                candidates.append(sat);
            }
        }
    }

    // Fallback if needed and no candidates found
    if (candidates.isEmpty() && config.fallbackToTrackedSatellitesIfUsedUnknown) {
        for (const auto& sat : currentSnapshot.satellites) {
            if (sat.cno > 0.0) {
                candidates.append(sat);
            }
        }
    }

    res.used_satellite_count = candidates.size();

    // Sort by C/N0 descending for Core Score calculation
    QVector<Model::SatelliteInfo> sortedSats = candidates;
    std::sort(sortedSats.begin(), sortedSats.end(), [](const Model::SatelliteInfo& a, const Model::SatelliteInfo& b) {
        return a.cno > b.cno;
    });

    double offset = Config::ConfigManager::instance().settings().activeWeatherAttenuationDb;
    if (offset < 0.0) offset = 0.0;

    // 2. Calculate Core Score
    res.score_core = calculateCoreScore(sortedSats, config.core, res.avg_top4_cno, res.top_core_satellites, offset);

    // 3. Calculate Availability Score
    res.score_availability = calculateAvailabilityScore(candidates, config.availability, res.good_satellite_count, offset);

    // 4. Calculate Temporal Penalty
    res.penalty_temporal = calculateTemporalPenalty(
        candidates,
        config.temporalPenalty,
        history,
        res.weak_persistent_satellite_count,
        res.weak_penalized_satellites,
        offset
    );

    // 5. Calculate Final Combined C/N0 Score
    double total = (config.weightCore * res.score_core) +
                   (config.weightAvailability * res.score_availability) -
                   res.penalty_temporal;

    res.score_total = std::max(10.0, std::min(100.0, total));
    return res;
}

double CnoScoreCalculator::calculateCoreScore(
    const QVector<Model::SatelliteInfo>& sortedSats,
    const Config::CnoCoreConfig& config,
    double& avgTop4Cno,
    QVector<int>& topCoreSats,
    double offset
) {
    if (sortedSats.isEmpty()) {
        avgTop4Cno = 0.0;
        return 0.0;
    }

    double sumCore = 0.0;
    int take = std::min(static_cast<int>(sortedSats.size()), config.topN);
    for (int i = 0; i < take; ++i) {
        sumCore += sortedSats[i].cno;
        topCoreSats.append(sortedSats[i].svId);
    }

    avgTop4Cno = take > 0 ? (sumCore / take) : 0.0;
    return piecewiseInterpolate(avgTop4Cno + offset, config.piecewisePoints);
}

double CnoScoreCalculator::calculateAvailabilityScore(
    const QVector<Model::SatelliteInfo>& usedSats,
    const Config::CnoAvailabilityConfig& config,
    int& goodSatCount,
    double offset
) {
    goodSatCount = 0;
    for (const auto& sat : usedSats) {
        if (sat.cno + offset >= config.usableCnoThreshold) {
            goodSatCount++;
        }
    }

    int nTarget = 8; // Default fallback
    if (config.nTargetValues.contains(config.nTargetProfile)) {
        nTarget = config.nTargetValues.value(config.nTargetProfile);
    }

    if (nTarget <= 0) {
        return 100.0;
    }

    double ratio = static_cast<double>(goodSatCount) / nTarget;
    return std::max(0.0, std::min(100.0, ratio * 100.0));
}

double CnoScoreCalculator::calculateTemporalPenalty(
    const QVector<Model::SatelliteInfo>& usedSats,
    const Config::CnoTemporalPenaltyConfig& config,
    const QList<Model::GnssSnapshot>& history,
    int& weakPersistentCount,
    QVector<int>& penalizedSats,
    double offset
) {
    weakPersistentCount = 0;
    penalizedSats.clear();

    int totalEpochsInWindow = history.size() + 1; // Current snapshot + history

    for (const auto& sat : usedSats) {
        // Only inspect satellites that are currently weak
        if (sat.cno + offset >= config.badCnoThreshold) {
            continue;
        }

        int svId = sat.svId;

        // Condition A: Check consecutive epochs ending with current (going backwards)
        int consecutiveBadCount = 1; // Including current epoch
        for (int i = history.size() - 1; i >= 0; --i) {
            const auto& histSnap = history[i];
            bool found = false;
            for (const auto& hsat : histSnap.satellites) {
                if (hsat.svId == svId && hsat.cno > 0.0) {
                    if (hsat.cno + offset < config.badCnoThreshold) {
                        consecutiveBadCount++;
                    } else {
                        break; // Break loop if not weak
                    }
                    found = true;
                    break;
                }
            }
            if (!found) break; // Not tracked/used in this epoch, break consecutive sequence
        }
        bool isConsecutiveFailure = (consecutiveBadCount >= config.minConsecutiveEpochs);

        // Condition B: Check presence ratio of bad C/N0 in the last 30 epochs
        int totalBadCount = 1; // Including current
        for (const auto& histSnap : history) {
            if (histSnap.satellites.contains(svId)) {
                if (histSnap.satellites[svId].cno + offset < config.badCnoThreshold) {
                    totalBadCount++;
                }
            }
        }
        double presenceRatio = static_cast<double>(totalBadCount) / totalEpochsInWindow;
        bool isHighPresenceFailure = (presenceRatio >= config.minWindowPresenceRatio);

        if (isConsecutiveFailure || isHighPresenceFailure) {
            weakPersistentCount++;
            penalizedSats.append(svId);
        }
    }

    double penalty = weakPersistentCount * config.penaltyPerSatellite;
    return std::min(config.maxPenalty, penalty);
}

double CnoScoreCalculator::piecewiseInterpolate(double cno, const QVector<Config::PiecewisePoint>& points) {
    if (points.isEmpty()) return 0.0;
    
    // Sort points by C/N0 ascending just in case
    QVector<Config::PiecewisePoint> sortedPoints = points;
    std::sort(sortedPoints.begin(), sortedPoints.end(), [](const Config::PiecewisePoint& a, const Config::PiecewisePoint& b) {
        return a.cno < b.cno;
    });

    // Below the first point
    if (cno <= sortedPoints.first().cno) {
        return sortedPoints.first().score;
    }
    // Above the last point
    if (cno >= sortedPoints.last().cno) {
        return sortedPoints.last().score;
    }

    // Interpolate in-between points
    for (int i = 0; i < sortedPoints.size() - 1; ++i) {
        const auto& p0 = sortedPoints[i];
        const auto& p1 = sortedPoints[i + 1];
        if (cno >= p0.cno && cno <= p1.cno) {
            double rangeCno = p1.cno - p0.cno;
            if (rangeCno <= 0.0) return p0.score;
            return p0.score + ((p1.score - p0.score) * (cno - p0.cno)) / rangeCno;
        }
    }

    return 0.0;
}

} // namespace GnssAnalyzer::Scoring
