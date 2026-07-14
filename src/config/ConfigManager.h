#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <QString>
#include <QJsonObject>
#include <QJsonDocument>
#include <QFile>
#include <QDir>
#include <QCoreApplication>

namespace GnssAnalyzer::Config {

struct SerialConfig {
    QString portName = "COM1";
    int baudRate = 115200;
    int dataBits = 8;
    QString parity = "None"; // None, Odd, Even
    int stopBits = 1;
    QString flowControl = "None"; // None, Hardware, Software
};

struct ScoreWeights {
    double signal = 0.25;
    double accuracy = 0.25;
    double fix = 0.20;
    double stability = 0.15;
    double rf = 0.10;
    double serial = 0.05;
};

struct LogPaths {
    QString rawDir = "logs/raw";
    QString summaryDir = "logs/summary";
    QString windowsDir = "logs/windows";
    QString eventsDir = "logs/events";
};

struct CnoThresholds {
    double excellent = 40.0;
    double good = 35.0;
    double fair = 30.0;
};

struct AccuracyThresholds {
    double excellent = 2.0;
    double good = 5.0;
};

struct HdopThresholds {
    double excellent = 1.0;
};

struct QualityThresholds {
    CnoThresholds cno;
    AccuracyThresholds accuracy;
    HdopThresholds hdop;
};

struct AccuracyScoringConfig {
    double accuracyPenaltyPerMeterAfterExcellent = 4.0;
    double accuracyPenaltyPerMeterAfterGood = 8.0;
    double hdopPenaltyPerUnitAfterExcellent = 15.0;
};

struct FixScoringConfig {
    double fixLossPenalty = 5.0;
    double outagePenaltyPerSecond = 1.5;
};

struct RfJammingThresholds {
    int warningCwSuppression = 40;
    int criticalCwSuppression = 100;
};

struct RfScoringConfig {
    double criticalJammingPenalty = 60.0;
    double warningJammingPenalty = 30.0;
    double antennaShortPenalty = 40.0;
    double antennaOpenPenalty = 30.0;
    RfJammingThresholds thresholds;
};

struct PiecewisePoint {
    double cno = 0.0;
    double score = 0.0;
};

struct CnoCoreConfig {
    int topN = 4;
    int minRequiredForFullCore = 4;
    QVector<PiecewisePoint> piecewisePoints;
};

struct CnoAvailabilityConfig {
    double usableCnoThreshold = 30.0;
    QString nTargetProfile = "multi_gnss_field";
    QMap<QString, int> nTargetValues;
};

struct CnoTemporalPenaltyConfig {
    double badCnoThreshold = 20.0;
    int minConsecutiveEpochs = 3;
    double minWindowPresenceRatio = 0.20;
    double penaltyPerSatellite = 5.0;
    double maxPenalty = 15.0;
};

struct ElevationBinConfig {
    double minDeg = 0.0;
    double maxDeg = 0.0;
    double expectedCno = 0.0;
    bool useForQc = false;
};

struct CnoScoringConfig {
    bool enabled = true;
    bool useOnlySatellitesUsedInFix = true;
    bool fallbackToTrackedSatellitesIfUsedUnknown = true;
    double weightCore = 0.65;
    double weightAvailability = 0.35;
    double weightCnoScore = 0.70;
    double weightElevationCno = 0.30;
    CnoCoreConfig core;
    CnoAvailabilityConfig availability;
    CnoTemporalPenaltyConfig temporalPenalty;
    QMap<QString, QVector<ElevationBinConfig>> elevationBinsByProfile;

    CnoScoringConfig() {
        core.piecewisePoints = {
            {20.0, 0.0},
            {28.0, 50.0},
            {33.0, 70.0},
            {36.0, 85.0},
            {40.0, 100.0}
        };
        availability.nTargetValues["single_gnss"] = 5;
        availability.nTargetValues["multi_gnss_field"] = 7;
        availability.nTargetValues["multi_gnss_open_sky_qc"] = 10;
        availability.nTargetValues["multi_gnss_strict_lab"] = 12;

        elevationBinsByProfile["open_sky_qc"] = {
            {0.0, 10.0, 25.0, false},
            {10.0, 20.0, 30.0, false},
            {20.0, 40.0, 36.0, true},
            {40.0, 60.0, 41.0, true},
            {60.0, 90.0, 45.0, true}
        };
        elevationBinsByProfile["field_vehicle"] = {
            {0.0, 10.0, 20.0, false},
            {10.0, 20.0, 25.0, false},
            {20.0, 40.0, 31.0, true},
            {40.0, 60.0, 36.0, true},
            {60.0, 90.0, 40.0, true}
        };
    }
};

struct StaticStabilityCep95Config {
    double idealM = 2.0;
    double warningM = 3.0;
    double poorM = 5.0;
    double criticalM = 10.0;
    double penaltyPerMeterAfterIdeal = 10.0;
    double penaltyPerMeterAfterPoor = 20.0;
};

struct StaticStabilitySpeedConfig {
    double warningKmh = 0.1;
    double poorKmh = 0.5;
    double criticalKmh = 2.0;
    double avgPenaltyPerKmhAfterWarning = 30.0;
    double maxPenaltyPerKmhAfterWarning = 10.0;
};

struct WeatherAttenuationConfig {
    double goodDb = 0.0;
    double cloudyDb = 1.5;
    double rainDb = 3.0;
};

struct StaticStabilityProfile {
    StaticStabilityCep95Config cep95;
    StaticStabilitySpeedConfig staticSpeed;
};

struct StaticStabilityConfig {
    QString profile = "open_sky_qc";
    QMap<QString, StaticStabilityProfile> profiles;

    StaticStabilityConfig() {
        StaticStabilityProfile openSky;
        profiles.insert("open_sky_qc", openSky);

        StaticStabilityProfile fieldVehicle;
        fieldVehicle.cep95.idealM = 5.0;
        fieldVehicle.cep95.warningM = 8.0;
        fieldVehicle.cep95.poorM = 15.0;
        fieldVehicle.cep95.criticalM = 30.0;
        fieldVehicle.cep95.penaltyPerMeterAfterIdeal = 4.0;
        fieldVehicle.cep95.penaltyPerMeterAfterPoor = 8.0;
        fieldVehicle.staticSpeed.warningKmh = 1.0;
        fieldVehicle.staticSpeed.poorKmh = 3.0;
        fieldVehicle.staticSpeed.criticalKmh = 8.0;
        fieldVehicle.staticSpeed.avgPenaltyPerKmhAfterWarning = 8.0;
        fieldVehicle.staticSpeed.maxPenaltyPerKmhAfterWarning = 3.0;
        profiles.insert("field_vehicle", fieldVehicle);
    }
};

struct AppSettings {
    SerialConfig serial;
    ScoreWeights weights;
    LogPaths logPaths;
    QualityThresholds thresholds;
    AccuracyScoringConfig accuracyScoring;
    FixScoringConfig fixScoring;
    RfScoringConfig rfScoring;
    QString gnssProfile = "auto";
    QString nmeaActivationCommand = "$PCGPS#"; // Default NMEA activation command packet
    int testDurationSeconds = 120;
    int windowSeconds = 30;
    bool staticPositionTest = true;
    QString language = "EN";
    CnoScoringConfig cnoScoring;
    StaticStabilityConfig staticStability;
    WeatherAttenuationConfig weatherAttenuation;
    double activeWeatherAttenuationDb = -1.0; // -1.0 means unselected
};

class ConfigManager {
public:
    static ConfigManager& instance();

    bool loadConfig(const QString& filePath = "");
    bool saveConfig(const QString& filePath = "");
    void resetToDefaults();

    const AppSettings& settings() const { return m_settings; }
    void setSettings(const AppSettings& settings) { m_settings = settings; }

private:
    ConfigManager();
    ~ConfigManager() = default;
    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;

    QString getDefaultConfigPath() const;
    void ensureDirectoriesAndGuides();

    AppSettings m_settings;
};

} // namespace GnssAnalyzer::Config

#endif // CONFIG_MANAGER_H
