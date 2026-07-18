#ifndef GNSS_SNAPSHOT_H
#define GNSS_SNAPSHOT_H

#include <QString>
#include <QMap>
#include <QVector>
#include <QDateTime>

namespace GnssAnalyzer::Model {

// --- General Status Enums ---
enum class FixType {
    Unknown,
    NoFix,
    Fix2D,
    Fix3D,
    DeadReckoning,
    TimeOnly
};

enum class GnssSystem {
    Unknown,
    GPS,
    GLONASS,
    Galileo,
    BeiDou
};

enum class JammingState {
    Unknown,
    Healthy,
    Warning,
    Critical
};

enum class AntennaStatus {
    Unknown,
    Normal,
    Open,
    Short
};

// --- Sub-struct Models ---
struct DeviceInfo {
    QString imei = "--";
    QString deviceType = "--";
    QString deviceFirmware = "--";
    bool valid = false;
};

struct GnssModuleInfo {
    QString vendor = "--";
    QString moduleName = "--";
    QString firmwareVersion = "--";
    QString protocolVersion = "--";
};

struct GnssFixState {
    QDateTime timestamp;
    FixType fixType = FixType::Unknown;
    bool fixValid = false;
    
    double latitude = 0.0;
    double longitude = 0.0;
    double altitude = 0.0;
    double speed = 0.0;
    double heading = 0.0;
    
    int svsUsed = 0;
    int svsVisible = 0;
    double hdop = 99.0;
    double pdop = 99.0;
    double vdop = 99.0;
    
    double hAcc = 0.0; // Horizontal Accuracy (meters)
    double vAcc = 0.0; // Vertical Accuracy (meters)
    bool hasAccuracy = false;
};

struct SatelliteInfo {
    GnssSystem system = GnssSystem::Unknown;
    int svId = 0;
    QString signalName = "--";
    double cno = 0.0;
    double elevation = 0.0;
    double azimuth = 0.0;
    bool usedInFix = false;
};

struct RfStatus {
    JammingState jammingState = JammingState::Unknown;
    AntennaStatus antennaStatus = AntennaStatus::Unknown;
    QString antennaPower = "unknown";
    double noisePerMs = 0.0;
    int cwSuppression = 0; // mapped to jamInd / cwJammingIndicator
    int agcMonitor = 0;    // AGC monitor percentage
    int warningCount = 0;
    int criticalCount = 0;
    int antennaOpenCount = 0;
    int antennaShortCount = 0;
};

struct SerialStatus {
    quint64 rxBytes = 0;
    quint64 txBytes = 0;
    quint64 validNmeaCount = 0;
    quint64 validProprietaryCount = 0;
    quint64 unknownMessageCount = 0;
    quint64 invalidChecksumCount = 0;
    quint64 parserErrorCount = 0;
    quint64 messageGapCount = 0;
    
    quint64 framingErrorCount = 0;
    quint64 parityErrorCount = 0;
    quint64 overrunErrorCount = 0;
    quint64 fragmentedPackets = 0;
    quint64 reassembledPackets = 0;
    quint64 malformedPackets = 0;
};

struct WindowSummary {
    int windowIndex = 0;
    int startSecond = 0;
    int endSecond = 0;
    double avgCno = 0.0;
    int avgSvsUsed = 0;
    int avgSvsVisible = 0;
    double avgHacc = 0.0;
    double avgHdop = 0.0;
    double fix3dRatio = 0.0;
    int rfWarnings = 0;
    double windowScore = 0.0;
};

struct ScoreResult {
    struct StabilityBreakdown {
        double scoreTotal = 0.0;
        double cep95M = 0.0;
        double cep95Penalty = 0.0;
        double avgStaticSpeedKmh = 0.0;
        double avgStaticSpeedPenalty = 0.0;
        double maxStaticSpeedKmh = 0.0;
        double maxStaticSpeedPenalty = 0.0;
        QString profileName = "open_sky_qc";
        QStringList penaltyReasons;
    };

    double signal = 0.0;
    double accuracy = 0.0;
    double fix = 0.0;
    double stability = 0.0;
    double rf = 0.0;
    double serial = 0.0;
    double overall = 0.0;
    StabilityBreakdown stabilityBreakdown;
};

struct DiagnosisResult {
    QString cause = "None";
    QString confidence = "--";
    QString evidence = "No data gathered.";
    QString action = "No action required.";
    QString result = "PENDING"; // EXCELLENT, GOOD, FAIR, POOR, FAIL
    
    // Fuzzy Logic Results
    QString fuzzyAntennaHealth = "Indeterminate";
    QString fuzzyPositionQuality = "Indeterminate";
    QString fuzzyExternalInterference = "Indeterminate";
    QString fuzzyModuleHealth = "Indeterminate";
};

// --- Overall System Snapshot ---
struct GnssSnapshot {
    QDateTime pcTimestamp;
    DeviceInfo device;
    GnssModuleInfo gnssModule;
    GnssFixState fixState;
    QMap<int, SatelliteInfo> satellites; // svId -> SatelliteInfo
    RfStatus rf;
    SerialStatus serial;
};

} // namespace GnssAnalyzer::Model

#endif // GNSS_SNAPSHOT_H
