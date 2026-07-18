#include "diagnosis/DiagnosisEngine.h"
#include "diagnosis/FuzzyEngine.h"
#include "analysis/RealtimeAnalyzer.h"
#include "protocol/ProtocolDispatcher.h"
#include "config/TranslationManager.h"
#include <QDebug>
#include <QStringList>
#include <cmath>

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
    const auto& cnoBreakdown = a.averageCnoScoreResult();
    const auto& stability = scores.stabilityBreakdown;

    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();
    QStringList evidenceLines;

    // --- Satellite Strength & Elevation Analysis ---
    int highElevCount = 0;  // > 30 deg
    int midElevCount = 0;   // 15 - 30 deg
    int lowElevCount = 0;   // < 15 deg
    double totalCnoSum = 0.0;
    int cnoCount = 0;

    auto lastSnap = Protocol::ProtocolDispatcher::instance().currentSnapshot();
    for (const auto& sat : lastSnap.satellites) {
        if (sat.cno > 0.0) {
            totalCnoSum += sat.cno;
            cnoCount++;
            if (sat.elevation > 30.0) {
                highElevCount++;
            } else if (sat.elevation >= 15.0) {
                midElevCount++;
            } else {
                lowElevCount++;
            }
        }
    }
    
    if (cnoCount > 0) {
        double currentAvgCno = totalCnoSum / cnoCount;
        QString cnoStatus = tm.translate("cno_status_normal");
        if (currentAvgCno >= 38.0) {
            cnoStatus = tm.translate("cno_status_strong");
        } else if (currentAvgCno < 28.0) {
            cnoStatus = tm.translate("cno_status_weak");
        }
        
        evidenceLines << tm.translate("diag_sat_cno_summary").arg(currentAvgCno, 0, 'f', 1).arg(cnoStatus);
        evidenceLines << tm.translate("diag_sat_elev_summary").arg(highElevCount).arg(midElevCount).arg(lowElevCount);
        
        // Elev warning if low-elevation satellites dominate
        int totalElev = highElevCount + midElevCount + lowElevCount;
        if (totalElev > 0 && (double)lowElevCount / totalElev >= 0.5) {
            evidenceLines << tm.translate("diag_sat_elev_warn").arg(lowElevCount);
        }
        evidenceLines << "----------------------------------------";
    }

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

    // --- Compute Median C/N0 for satellites at elevation >= 60 deg ---
    QVector<double> highElevCnos;
    for (const auto& snap : a.snapshotHistory()) {
        for (const auto& sat : snap.satellites) {
            if (sat.cno > 0.0 && sat.elevation >= 60.0) {
                highElevCnos.append(sat.cno);
            }
        }
    }
    auto calculateMedian = [](QVector<double>& values) -> double {
        if (values.isEmpty()) return 0.0;
        QVector<double> sorted = values;
        std::sort(sorted.begin(), sorted.end());
        int size = sorted.size();
        if (size % 2 == 1) {
            return sorted[size / 2];
        } else {
            return (sorted[size / 2 - 1] + sorted[size / 2]) / 2.0;
        }
    };
    double medianHighElevCno = calculateMedian(highElevCnos);

    // Get expected C/N0 for bin >= 60 deg from the active profile config
    const auto& s = Config::ConfigManager::instance().settings();
    QString profileName = s.staticStability.profile;
    QVector<Config::ElevationBinConfig> profileBins;
    if (s.cnoScoring.elevationBinsByProfile.contains(profileName)) {
        profileBins = s.cnoScoring.elevationBinsByProfile.value(profileName);
    } else if (s.cnoScoring.elevationBinsByProfile.contains("open_sky_qc")) {
        profileBins = s.cnoScoring.elevationBinsByProfile.value("open_sky_qc");
    }
    double expectedHighElevCno = 45.0; // default fallback
    for (const auto& bin : profileBins) {
        if (bin.minDeg >= 60.0) {
            expectedHighElevCno = bin.expectedCno;
            break;
        }
    }
    double weatherOffset = s.activeWeatherAttenuationDb;
    if (weatherOffset < 0.0) weatherOffset = 0.0;
    double adjustedExpected = expectedHighElevCno - weatherOffset;

    // --- Fuzzy Engine Evaluation ---
    FuzzyInputs finputs;
    double totalHighCnoSum = 0.0;
    QVector<double> lowElevCnos;
    for (const auto& sat : lastSnap.satellites) {
        if (sat.cno > 0.0) {
            if (sat.elevation > 30.0) totalHighCnoSum += sat.cno;
            if (sat.elevation < 20.0) lowElevCnos.append(sat.cno);
        }
    }
    finputs.cn0_high = (highElevCount > 0) ? (totalHighCnoSum / highElevCount) : 0.0;
    if (lowElevCnos.size() > 1) {
        double lowSum = 0.0;
        for (double c : lowElevCnos) lowSum += c;
        double lowMean = lowSum / lowElevCnos.size();
        double varSum = 0.0;
        for (double c : lowElevCnos) varSum += (c - lowMean) * (c - lowMean);
        finputs.cn0_var_low = std::sqrt(varSum / lowElevCnos.size());
    }
    
    finputs.cn0_drop = 45.0 - finputs.cn0_high; 
    if (finputs.cn0_drop < 0) finputs.cn0_drop = 0.0;
    finputs.sat_used = lastSnap.fixState.svsUsed;
    finputs.hdop = lastSnap.fixState.hdop;
    finputs.agc_dev = (lastSnap.rf.agcMonitor - 4096.0) / 4096.0;
    finputs.cw = lastSnap.rf.cwSuppression;
    finputs.noise_dev = lastSnap.rf.noisePerMs - 100.0;
    
    if (lastSnap.rf.antennaStatus == Model::AntennaStatus::Open) finputs.aStatus = "Open";
    else if (lastSnap.rf.antennaStatus == Model::AntennaStatus::Short) finputs.aStatus = "Short";
    
    FuzzyResult fres = FuzzyEngine::instance().evaluate(finputs);
    
    diag.fuzzyAntennaHealth = fres.antenna_health;
    diag.fuzzyPositionQuality = fres.position_quality;
    diag.fuzzyExternalInterference = fres.external_interf;
    diag.fuzzyModuleHealth = fres.module_health;
    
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
        if (val == "Tắt nguồn nhiễu (sạc tẩu/dashcam) rồi đo lại.") return tm.translate("fuzzy_hint_turn_off");
        return val;
    };
    
    evidenceLines << tm.translate("fuzzy_diag_header");
    evidenceLines << tm.translate("fuzzy_antenna_health").arg(translateFuzzyValue(fres.antenna_health));
    evidenceLines << tm.translate("fuzzy_position_quality").arg(translateFuzzyValue(fres.position_quality));
    evidenceLines << tm.translate("fuzzy_external_interf").arg(translateFuzzyValue(fres.external_interf));
    if (!fres.hint.isEmpty()) {
        evidenceLines << tm.translate("fuzzy_hint").arg(translateFuzzyValue(fres.hint));
    }
    evidenceLines << "----------------------------------------";

    // --- Sequentially evaluate Diagnostic Rules ---

    // 1. DATA_QUALITY_INVALID
    if (scores.serial < 80.0) {
        diag.cause = tm.translate("diag_cause_data_quality_invalid");
        diag.confidence = QString::number(qMin(100.0, 90.0 + (80.0 - scores.serial))) + "%";
        diag.evidence = tm.translate("diag_evidence_data_quality_invalid")
                            .arg(scores.serial, 0, 'f', 0)
                            .arg(stats.invalidChecksumCount)
                            .arg(stats.parserErrorCount);
        if (!evidenceLines.isEmpty()) {
            diag.evidence += "\n" + evidenceLines.join("\n");
        }
        diag.action = tm.translate("diag_action_data_quality_invalid");
    }
    // 2. RF_INTERFERENCE_OR_JAMMING / ANTENNA_FAULT
    else if (scores.rf < 95.0 || a.rfWarningCount() > 0 || a.rfCriticalCount() > 0 || a.antennaShortCount() > 0 || a.antennaOpenCount() > 0) {
        if (a.antennaShortCount() > 0 || a.antennaOpenCount() > 0) {
            QString faultType = a.antennaShortCount() > 0 ? "Short Circuit" : "Open Circuit";
            QString faultTypeVi = a.antennaShortCount() > 0 ? "Chập mạch (Short)" : "Hở mạch (Open)";
            diag.cause = tm.translate("diag_cause_antenna").arg(tm.currentLanguage() == "VI" ? faultTypeVi : faultType);
            diag.confidence = "98%";
            diag.evidence = tm.translate("diag_evidence_antenna").arg(avgCno, 0, 'f', 1);
            if (a.antennaShortCount() > 0) {
                diag.evidence += (tm.currentLanguage() == "VI" ? "\nNguyên nhân chính: Phát hiện chập mạch Anten." : "\nMain cause: Antenna Short Circuit detected.");
            } else {
                diag.evidence += (tm.currentLanguage() == "VI" ? "\nNguyên nhân chính: Phát hiện hở mạch Anten." : "\nMain cause: Antenna Open Circuit detected.");
            }
            if (!evidenceLines.isEmpty()) {
                diag.evidence += "\n" + evidenceLines.join("\n");
            }
            diag.action = tm.translate("diag_action_antenna");
        } else {
            diag.cause = tm.translate("diag_cause_rf_interference");
            diag.confidence = "95%";
            
            // Build detailed evidence pointing to the main cause
            QString mainCauseEn, mainCauseVi;
            if (a.rfCriticalCount() > 0) {
                mainCauseEn = QString("Main cause: Critical RF jamming interference detected (%1 times).").arg(a.rfCriticalCount());
                mainCauseVi = QString("Nguyên nhân chính: Phát hiện nhiễu vô tuyến nghiêm trọng (Critical Jamming) %1 lần.").arg(a.rfCriticalCount());
            } else if (a.rfWarningCount() > 0) {
                mainCauseEn = QString("Main cause: Jamming warning threshold crossed (%1 times).").arg(a.rfWarningCount());
                mainCauseVi = QString("Nguyên nhân chính: Vượt ngưỡng cảnh báo nhiễu vô tuyến (Jamming Warning) %1 lần.").arg(a.rfWarningCount());
            } else {
                mainCauseEn = "Main cause: High noise levels or signal suppression detected in RF subsystem.";
                mainCauseVi = "Nguyên nhân chính: Mức độ nhiễu cao hoặc suy giảm tín hiệu trong phân hệ vô tuyến (RF).";
            }

            diag.evidence = tm.translate("diag_evidence_rf_interference")
                                .arg(a.rfWarningCount())
                                .arg(a.rfCriticalCount());
            diag.evidence += "\n" + (tm.currentLanguage() == "VI" ? mainCauseVi : mainCauseEn);

            if (!evidenceLines.isEmpty()) {
                diag.evidence += "\n" + evidenceLines.join("\n");
            }
            diag.action = tm.translate("diag_action_rf_interference");
        }
    }
    // 3. HIGH_ELEVATION_SIGNAL_WEAK
    else if (highElevCnos.size() >= 2 && medianHighElevCno < (adjustedExpected - 5.0)) {
        diag.cause = tm.translate("diag_cause_high_elevation_weak");
        diag.confidence = "90%";
        diag.evidence = tm.translate("diag_evidence_high_elevation_weak").arg(medianHighElevCno, 0, 'f', 1);
        if (!evidenceLines.isEmpty()) {
            diag.evidence += "\n" + evidenceLines.join("\n");
        }
        diag.action = tm.translate("diag_action_high_elevation_weak");
    }
    // 4. HIGH_ELEVATION_BELOW_QC_EXPECTATION
    else if (highElevCnos.size() >= 2 && medianHighElevCno < adjustedExpected) {
        diag.cause = tm.translate("diag_cause_high_elevation_below_qc");
        diag.confidence = "85%";
        diag.evidence = tm.translate("diag_evidence_high_elevation_below_qc").arg(medianHighElevCno, 0, 'f', 1).arg(adjustedExpected, 0, 'f', 0);
        if (!evidenceLines.isEmpty()) {
            diag.evidence += "\n" + evidenceLines.join("\n");
        }
        diag.action = tm.translate("diag_action_high_elevation_below_qc");
    }
    // 5. WEAK_GNSS_SIGNAL / SYSTEM_RF_PATH_WEAK
    else if (avgCno < 33.0 && scores.signal < 70.0) {
        diag.cause = tm.translate("diag_cause_system_rf_path_weak");
        diag.confidence = "88%";
        diag.evidence = tm.translate("diag_evidence_system_rf_path_weak")
                            .arg(avgCno, 0, 'f', 1);
        if (!evidenceLines.isEmpty()) {
            diag.evidence += "\n" + evidenceLines.join("\n");
        }
        diag.action = tm.translate("diag_action_system_rf_path_weak");
    }
    // 6. LOW_ELEVATION_MULTIPATH_OR_NLOS
    else if (scores.stability < 75.0 && highElevCnos.size() >= 2 && medianHighElevCno >= 40.0) {
        diag.cause = tm.translate("diag_cause_low_elevation_multipath");
        diag.confidence = "80%";
        diag.evidence = tm.translate("diag_evidence_low_elevation_multipath")
                            .arg(medianHighElevCno, 0, 'f', 1)
                            .arg(stability.cep95M, 0, 'f', 2);
        if (!evidenceLines.isEmpty()) {
            diag.evidence += "\n" + evidenceLines.join("\n");
        }
        diag.action = tm.translate("diag_action_low_elevation_multipath");
    }
    // 7. POOR_SATELLITE_GEOMETRY
    else if (scores.accuracy < 70.0 && a.averageHdop() > 2.5) {
        diag.cause = tm.translate("diag_cause_poor_geometry");
        diag.confidence = "75%";
        diag.evidence = tm.translate("diag_evidence_poor_geometry").arg(a.averageHdop(), 0, 'f', 2);
        if (!evidenceLines.isEmpty()) {
            diag.evidence += "\n" + evidenceLines.join("\n");
        }
        diag.action = tm.translate("diag_action_poor_geometry");
    }
    // 8. STATIC_STABILITY_LOW_UNKNOWN_CAUSE
    else if (scores.stability < 75.0) {
        diag.cause = tm.translate("diag_cause_unknown_stability");
        diag.confidence = "70%";
        diag.evidence = tm.translate("diag_evidence_unknown_stability")
                            .arg(scores.stability, 0, 'f', 0)
                            .arg(stability.cep95M, 0, 'f', 2);
        if (!evidenceLines.isEmpty()) {
            diag.evidence += "\n" + evidenceLines.join("\n");
        }
        diag.action = tm.translate("diag_action_unknown_stability");
    }
    // 9. Good passed unit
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
