#include "diagnosis/DiagnosisEngine.h"
#include "analysis/RealtimeAnalyzer.h"
#include "protocol/ProtocolDispatcher.h"
#include "config/TranslationManager.h"
#include <QDebug>
#include <QStringList>

namespace GnssAnalyzer::Diagnosis {

DiagnosisEngine& DiagnosisEngine::instance() {
    static DiagnosisEngine inst;
    return inst;
}

Model::DiagnosisResult DiagnosisEngine::runDiagnosis(const Model::ScoreResult& scores) {
    Model::DiagnosisResult diag;

    auto& a = Analysis::RealtimeAnalyzer::instance();
    auto stats = Protocol::ProtocolDispatcher::instance().currentSnapshot().serial;

    double avgCno = a.averageCno();
    double avgUsedSvs = a.averageSvsUsed();
    double cep95 = a.calculateCEP95();
    const auto& cnoBreakdown = a.averageCnoScoreResult();
    const auto& stability = scores.stabilityBreakdown;

    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();
    QStringList evidenceLines;
    QStringList possibleCauseLines;

    if (scores.fix < 100.0) {
        evidenceLines << tm.translate("diag_ev_fix_score").arg(scores.fix, 0, 'f', 0);
        
        const auto& s = Config::ConfigManager::instance().settings();
        double fix3dRatio = a.fix3dRatio();
        if (fix3dRatio < 1.0) {
            double ratioPenalty = (1.0 - fix3dRatio) * 100.0;
            evidenceLines << tm.translate("diag_ev_fix_ratio_penalty")
                                 .arg(fix3dRatio * 100.0, 0, 'f', 0)
                                 .arg(ratioPenalty, 0, 'f', 1);
        }
        if (a.fixLossCount() > 0) {
            double lossPenalty = a.fixLossCount() * s.fixScoring.fixLossPenalty;
            evidenceLines << tm.translate("diag_ev_fix_loss_penalty")
                                 .arg(a.fixLossCount())
                                 .arg(lossPenalty, 0, 'f', 1);
            
            double outagePenalty = a.longestOutageSeconds() * s.fixScoring.outagePenaltyPerSecond;
            if (outagePenalty > 0.0) {
                evidenceLines << tm.translate("diag_ev_fix_outage_penalty")
                                     .arg(a.longestOutageSeconds())
                                     .arg(outagePenalty, 0, 'f', 1);
            }
        }
    }

    if (scores.stability < 100.0) {
        evidenceLines << tm.translate("diag_ev_static_score")
                            .arg(scores.stability, 0, 'f', 0)
                            .arg(stability.profileName);
        if (stability.cep95Penalty > 0.0) {
            evidenceLines << tm.translate("diag_ev_cep95_penalty")
                                 .arg(stability.cep95M, 0, 'f', 3)
                                 .arg(Config::ConfigManager::instance().settings().staticStability.profiles
                                          .value(stability.profileName, Config::StaticStabilityProfile())
                                          .cep95.idealM,
                                       0, 'f', 1)
                                  .arg(stability.cep95Penalty, 0, 'f', 2);
        }
        if (stability.avgStaticSpeedPenalty > 0.0) {
            evidenceLines << tm.translate("diag_ev_avg_speed_penalty")
                                 .arg(stability.avgStaticSpeedKmh, 0, 'f', 3)
                                 .arg(Config::ConfigManager::instance().settings().staticStability.profiles
                                          .value(stability.profileName, Config::StaticStabilityProfile())
                                          .staticSpeed.warningKmh,
                                       0, 'f', 3)
                                  .arg(stability.avgStaticSpeedPenalty, 0, 'f', 2);
        }
        if (stability.maxStaticSpeedPenalty > 0.0) {
            evidenceLines << tm.translate("diag_ev_max_speed_penalty")
                                 .arg(stability.maxStaticSpeedKmh, 0, 'f', 3)
                                 .arg(Config::ConfigManager::instance().settings().staticStability.profiles
                                          .value(stability.profileName, Config::StaticStabilityProfile())
                                          .staticSpeed.poorKmh,
                                       0, 'f', 3)
                                  .arg(stability.maxStaticSpeedPenalty, 0, 'f', 2);
        }
        if (stability.cep95Penalty <= 0.0 && stability.avgStaticSpeedPenalty <= 0.0 &&
            stability.maxStaticSpeedPenalty <= 0.0) {
            evidenceLines << QString("CEP95 = %1 m.").arg(stability.cep95M, 0, 'f', 3);
        }
    }

    // 1. Check Serial link quality failures
    if (scores.serial < 80.0) {
        diag.cause = tm.translate("diag_cause_serial");
        diag.confidence = QString::number(qMin(100.0, 90.0 + (80.0 - scores.serial))) + "%";
        diag.evidence = tm.translate("diag_evidence_serial")
            .arg(scores.serial, 0, 'f', 0)
            .arg(stats.invalidChecksumCount)
            .arg(stats.parserErrorCount);
        if (!evidenceLines.isEmpty()) {
            diag.evidence += "\n" + evidenceLines.join("\n");
        }
        diag.action = tm.translate("diag_action_serial");
    } 
    // 2. Check RF Interference
    else if (scores.rf < 70.0) {
        diag.cause = tm.translate("diag_cause_rf");
        diag.confidence = "95%";
        diag.evidence = tm.translate("diag_evidence_rf")
            .arg(a.rfWarningCount() + a.rfCriticalCount())
            .arg(avgCno, 0, 'f', 1);
        if (!evidenceLines.isEmpty()) {
            diag.evidence += "\n" + evidenceLines.join("\n");
        }
        diag.action = tm.translate("diag_action_rf");
    }
    // 3. Antenna faults
    else if (a.antennaOpenCount() > 0 || a.antennaShortCount() > 0) {
        QString fault = a.antennaShortCount() > 0 ? "SHORT" : "OPEN";
        diag.cause = tm.translate("diag_cause_antenna").arg(fault);
        diag.confidence = "98%";
        diag.evidence = tm.translate("diag_evidence_antenna")
            .arg(avgUsedSvs, 0, 'f', 1);
        if (!evidenceLines.isEmpty()) {
            diag.evidence += "\n" + evidenceLines.join("\n");
        }
        diag.action = tm.translate("diag_action_antenna");
    }
    // 4. Obstructed Sky / Weak signal
    else if (avgCno < 33.0 && scores.fix < 90.0) {
        diag.cause = tm.translate("diag_cause_obstructed");
        diag.confidence = "88%";
        diag.evidence = tm.translate("diag_evidence_obstructed")
            .arg(avgCno, 0, 'f', 1)
            .arg(avgUsedSvs, 0, 'f', 1)
            .arg(scores.fix, 0, 'f', 0);
        if (!evidenceLines.isEmpty()) {
            diag.evidence += "\n" + evidenceLines.join("\n");
        }
        diag.action = tm.translate("diag_action_obstructed");
    }
    // 5. Multipath
    else if (scores.stability < 80.0 && avgCno >= 33.0) {
        diag.cause = tm.translate("diag_cause_multipath");
        diag.confidence = "75%";
        evidenceLines.prepend(tm.translate("diag_evidence_multipath")
            .arg(avgCno, 0, 'f', 1)
            .arg(cep95, 0, 'f', 2)
            .arg(scores.stability, 0, 'f', 0));
        diag.evidence = evidenceLines.join("\n");
        diag.action = tm.translate("diag_action_multipath");
    }
    // 6. Static stability low but root cause still unclear
    else if (scores.stability < 75.0) {
        diag.cause = tm.translate("diag_cause_static_low");

        if (avgCno < 33.0 || scores.signal < 70.0 || cnoBreakdown.good_satellite_count < 4) {
            possibleCauseLines << tm.translate("diag_possible_weak_signal")
                                     .arg(avgCno, 0, 'f', 1)
                                     .arg(cnoBreakdown.good_satellite_count);
        }
        if (avgCno >= 33.0 && a.averageHdop() <= 2.5) {
            possibleCauseLines << tm.translate("diag_possible_multipath");
        }
        if (a.averageHdop() > 2.5) {
            possibleCauseLines << tm.translate("diag_possible_geometry")
                                     .arg(a.averageHdop(), 0, 'f', 2);
        }
        if (stability.avgStaticSpeedKmh > 0.0 || stability.maxStaticSpeedKmh > 0.0) {
            possibleCauseLines << tm.translate("diag_possible_motion_or_jitter")
                                     .arg(stability.avgStaticSpeedKmh, 0, 'f', 3)
                                     .arg(stability.maxStaticSpeedKmh, 0, 'f', 3);
        }
        if (a.rfWarningCount() > 0 || a.rfCriticalCount() > 0) {
            possibleCauseLines << tm.translate("diag_possible_rf")
                                     .arg(a.rfWarningCount())
                                     .arg(a.rfCriticalCount());
        }
        if (possibleCauseLines.isEmpty()) {
            possibleCauseLines << tm.translate("diag_possible_unknown");
        }

        evidenceLines << possibleCauseLines;
        diag.confidence = "85%";
        diag.evidence = evidenceLines.join("\n");
        diag.action = tm.translate("diag_action_static_low");
    }
    // 7. Good passed unit
    else {
        diag.cause = tm.translate("diag_cause_none");
        diag.confidence = "100%";
        if (evidenceLines.isEmpty()) {
            diag.evidence = tm.translate("diag_evidence_none");
        } else {
            diag.evidence = evidenceLines.join("\n");
        }
        diag.action = tm.translate("diag_action_none");
    }

    // Set Final Result grading string
    if (scores.overall >= 90.0) diag.result = "EXCELLENT";
    else if (scores.overall >= 80.0) diag.result = "GOOD";
    else if (scores.overall >= 70.0) diag.result = "FAIR";
    else if (scores.overall >= 50.0) diag.result = "POOR";
    else diag.result = "FAIL";

    return diag;
}

} // namespace GnssAnalyzer::Diagnosis
