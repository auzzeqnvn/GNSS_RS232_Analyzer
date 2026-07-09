#include "analysis/WindowAnalyzer.h"
#include "analysis/RealtimeAnalyzer.h"
#include "config/ConfigManager.h"
#include <QDebug>

namespace GnssAnalyzer::Analysis {

WindowAnalyzer& WindowAnalyzer::instance() {
    static WindowAnalyzer inst;
    return inst;
}

void WindowAnalyzer::reset() {
    m_windowSamples.clear();
    m_windowLogs.clear();
    emit windowReset();
}

void WindowAnalyzer::addSnapshotSample(const Model::GnssSnapshot& snapshot) {
    m_windowSamples.append(snapshot);
}

Model::WindowSummary WindowAnalyzer::computeWindowBlock(int windowIndex, int startSec, int endSec) {
    Model::WindowSummary w;
    w.windowIndex = windowIndex;
    w.startSecond = startSec;
    w.endSecond = endSec;

    if (m_windowSamples.isEmpty()) {
        w.windowScore = 10.0;
        m_windowLogs.append(w);
        emit windowAdded(w);
        return w;
    }

    double sumCno = 0.0;
    int countCno = 0;
    int sumUsed = 0;
    int sumVis = 0;
    double sumHacc = 0.0;
    int countHacc = 0;
    double sumHdop = 0.0;
    int fix3dCount = 0;
    int rfWarnings = 0;

    for (const auto& sample : m_windowSamples) {
        // Visible SVs
        sumVis += sample.fixState.svsVisible;

        // RF Warnings
        rfWarnings += sample.rf.warningCount + sample.rf.criticalCount;

        if (sample.fixState.fixValid) {
            sumUsed += sample.fixState.svsUsed;
            sumHdop += sample.fixState.hdop;

            if (sample.fixState.fixType == Model::FixType::Fix3D) {
                fix3dCount++;
            }

            if (sample.fixState.hasAccuracy) {
                sumHacc += sample.fixState.hAcc;
                countHacc++;
            }

            // Average C/N0 Used
            double sampleSumCno = 0.0;
            int sampleCountCno = 0;
            for (const auto& sat : sample.satellites) {
                if (sat.usedInFix) {
                    sampleSumCno += sat.cno;
                    sampleCountCno++;
                }
            }
            if (sampleCountCno > 0) {
                sumCno += (sampleSumCno / sampleCountCno);
                countCno++;
            }
        }
    }

    int totalSamples = m_windowSamples.size();
    w.avgCno = countCno > 0 ? (sumCno / countCno) : 0.0;
    w.avgSvsUsed = qRound(static_cast<double>(sumUsed) / totalSamples);
    w.avgSvsVisible = qRound(static_cast<double>(sumVis) / totalSamples);
    w.avgHacc = countHacc > 0 ? (sumHacc / countHacc) : 0.0;
    w.avgHdop = totalSamples > 0 ? (sumHdop / totalSamples) : 99.0;
    w.fix3dRatio = static_cast<double>(fix3dCount) / totalSamples;
    w.rfWarnings = rfWarnings;

    const auto& s = Config::ConfigManager::instance().settings();
    double targetCnoValue = w.avgCno;
    if (s.cnoScoring.enabled) {
        targetCnoValue = RealtimeAnalyzer::instance().averageCnoScoreLastN(totalSamples);
    }

    w.windowScore = calculateWindowScore(targetCnoValue, w.avgHacc, w.avgHdop, w.fix3dRatio);

    m_windowSamples.clear(); // Clear aggregated samples for next window
    m_windowLogs.append(w);
    
    emit windowAdded(w);
    return w;
}

double WindowAnalyzer::calculateWindowScore(double cno, double hacc, double hdop, double fix3d) {
    double score = 100.0;
    const auto& s = Config::ConfigManager::instance().settings();

    // 1. C/N0 penalty
    if (s.cnoScoring.enabled) {
        // cno is the C/N0 score result (range 10 to 100)
        double cnoPenalty = 100.0 - cno;
        score -= cnoPenalty;
    } else {
        double thExcellent = s.thresholds.cno.excellent;
        double thGood = s.thresholds.cno.good;
        if (cno < thExcellent) score -= (thExcellent - cno) * 2.5;
        if (cno < thGood) score -= (thGood - cno) * 3.0;
    }

    // 2. Accuracy penalty
    double thAccEx = s.thresholds.accuracy.excellent;
    if (hacc > thAccEx) score -= (hacc - thAccEx) * 4.0;

    // 3. HDOP penalty
    double thHdopEx = s.thresholds.hdop.excellent;
    if (hdop > thHdopEx) score -= (hdop - thHdopEx) * 15.0;

    // 4. Fix penalty
    score -= (1.0 - fix3d) * 40.0;

    return std::max(10.0, std::min(100.0, score));
}

} // namespace GnssAnalyzer::Analysis
