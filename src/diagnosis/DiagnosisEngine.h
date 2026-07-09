#ifndef DIAGNOSIS_ENGINE_H
#define DIAGNOSIS_ENGINE_H

#include "model/GnssSnapshot.h"

namespace GnssAnalyzer::Diagnosis {

class DiagnosisEngine {
public:
    static DiagnosisEngine& instance();

    Model::DiagnosisResult runDiagnosis(const Model::ScoreResult& scores);

private:
    DiagnosisEngine() = default;
    ~DiagnosisEngine() = default;
    DiagnosisEngine(const DiagnosisEngine&) = delete;
    DiagnosisEngine& operator=(const DiagnosisEngine&) = delete;
};

} // namespace GnssAnalyzer::Diagnosis

#endif // DIAGNOSIS_ENGINE_H
