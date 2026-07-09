#ifndef CNO_SCORE_CALCULATOR_H
#define CNO_SCORE_CALCULATOR_H

#include "model/GnssSnapshot.h"
#include "config/ConfigManager.h"
#include <QVector>
#include <QList>

namespace GnssAnalyzer::Scoring {

struct CnoScoreResult {
    double score_total = 0.0;
    double score_core = 0.0;
    double score_availability = 0.0;
    double penalty_temporal = 0.0;

    double avg_top4_cno = 0.0;
    int used_satellite_count = 0;
    int good_satellite_count = 0;
    int weak_persistent_satellite_count = 0;

    QVector<int> top_core_satellites;
    QVector<int> weak_penalized_satellites;
};

class CnoScoreCalculator {
public:
    static CnoScoreCalculator& instance();

    CnoScoreResult calculate(
        const Model::GnssSnapshot& currentSnapshot,
        const Config::CnoScoringConfig& config,
        const QList<Model::GnssSnapshot>& history
    );

private:
    CnoScoreCalculator() = default;
    ~CnoScoreCalculator() = default;

    double calculateCoreScore(const QVector<Model::SatelliteInfo>& sortedSats, const Config::CnoCoreConfig& config, double& avgTop4Cno, QVector<int>& topCoreSats, double offset);
    double calculateAvailabilityScore(const QVector<Model::SatelliteInfo>& usedSats, const Config::CnoAvailabilityConfig& config, int& goodSatCount, double offset);
    double calculateTemporalPenalty(
        const QVector<Model::SatelliteInfo>& usedSats,
        const Config::CnoTemporalPenaltyConfig& config,
        const QList<Model::GnssSnapshot>& history,
        int& weakPersistentCount,
        QVector<int>& penalizedSats,
        double offset
    );
    double piecewiseInterpolate(double cno, const QVector<Config::PiecewisePoint>& points);
};

} // namespace GnssAnalyzer::Scoring

#endif // CNO_SCORE_CALCULATOR_H
