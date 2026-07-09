#ifndef SCORING_ENGINE_H
#define SCORING_ENGINE_H

#include "model/GnssSnapshot.h"

namespace GnssAnalyzer::Scoring {

class ScoringEngine {
public:
    static ScoringEngine& instance();

    Model::ScoreResult calculateFinalScores();

private:
    ScoringEngine() = default;
    ~ScoringEngine() = default;
    ScoringEngine(const ScoringEngine&) = delete;
    ScoringEngine& operator=(const ScoringEngine&) = delete;

    double calculateSignalScore();
    double calculateAccuracyScore();
    double calculateFixScore();
    double calculateStabilityScore();
    Model::ScoreResult::StabilityBreakdown calculateStabilityBreakdown() const;
    double calculateRfScore();
    double calculateSerialScore();
    double calculateElevationCnoScore() const;
};

} // namespace GnssAnalyzer::Scoring

#endif // SCORING_ENGINE_H
