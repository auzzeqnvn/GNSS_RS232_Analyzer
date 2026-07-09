#ifndef WINDOW_ANALYZER_H
#define WINDOW_ANALYZER_H

#include <QObject>
#include <QVector>
#include "model/GnssSnapshot.h"

namespace GnssAnalyzer::Analysis {

class WindowAnalyzer : public QObject {
    Q_OBJECT
public:
    static WindowAnalyzer& instance();

    void reset();
    
    void addSnapshotSample(const Model::GnssSnapshot& snapshot);
    Model::WindowSummary computeWindowBlock(int windowIndex, int startSec, int endSec);
    
    const QVector<Model::WindowSummary>& windowLogs() const { return m_windowLogs; }

signals:
    void windowAdded(const Model::WindowSummary& window);
    void windowReset();

private:
    WindowAnalyzer() = default;
    ~WindowAnalyzer() = default;
    WindowAnalyzer(const WindowAnalyzer&) = delete;
    WindowAnalyzer& operator=(const WindowAnalyzer&) = delete;

    QVector<Model::GnssSnapshot> m_windowSamples;
    QVector<Model::WindowSummary> m_windowLogs;

    double calculateWindowScore(double cno, double hacc, double hdop, double fix3d);
};

} // namespace GnssAnalyzer::Analysis

#endif // WINDOW_ANALYZER_H
