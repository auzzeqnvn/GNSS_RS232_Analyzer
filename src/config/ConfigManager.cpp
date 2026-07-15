#include "config/ConfigManager.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QJsonArray>
#include <QDebug>
#include <QFileInfo>

namespace GnssAnalyzer::Config {

namespace {

QString getAppDirPath() {
    QString appImagePath = qEnvironmentVariable("APPIMAGE");
    if (!appImagePath.isEmpty()) {
        QFileInfo info(appImagePath);
        return info.absolutePath();
    }
    return QCoreApplication::applicationDirPath();
}

StaticStabilityProfile staticStabilityProfileFromJson(const QJsonObject& obj, const StaticStabilityProfile& fallback) {
    StaticStabilityProfile profile = fallback;

    if (obj.contains("cep95") && obj.value("cep95").isObject()) {
        QJsonObject cepObj = obj.value("cep95").toObject();
        if (cepObj.contains("ideal_m")) profile.cep95.idealM = cepObj.value("ideal_m").toDouble(profile.cep95.idealM);
        if (cepObj.contains("warning_m")) profile.cep95.warningM = cepObj.value("warning_m").toDouble(profile.cep95.warningM);
        if (cepObj.contains("poor_m")) profile.cep95.poorM = cepObj.value("poor_m").toDouble(profile.cep95.poorM);
        if (cepObj.contains("critical_m")) profile.cep95.criticalM = cepObj.value("critical_m").toDouble(profile.cep95.criticalM);
        if (cepObj.contains("penalty_per_meter_after_ideal")) profile.cep95.penaltyPerMeterAfterIdeal = cepObj.value("penalty_per_meter_after_ideal").toDouble(profile.cep95.penaltyPerMeterAfterIdeal);
        if (cepObj.contains("penalty_per_meter_after_poor")) profile.cep95.penaltyPerMeterAfterPoor = cepObj.value("penalty_per_meter_after_poor").toDouble(profile.cep95.penaltyPerMeterAfterPoor);
    }

    if (obj.contains("static_speed") && obj.value("static_speed").isObject()) {
        QJsonObject speedObj = obj.value("static_speed").toObject();
        if (speedObj.contains("warning_kmh")) profile.staticSpeed.warningKmh = speedObj.value("warning_kmh").toDouble(profile.staticSpeed.warningKmh);
        if (speedObj.contains("poor_kmh")) profile.staticSpeed.poorKmh = speedObj.value("poor_kmh").toDouble(profile.staticSpeed.poorKmh);
        if (speedObj.contains("critical_kmh")) profile.staticSpeed.criticalKmh = speedObj.value("critical_kmh").toDouble(profile.staticSpeed.criticalKmh);
        if (speedObj.contains("avg_penalty_per_kmh_after_warning")) profile.staticSpeed.avgPenaltyPerKmhAfterWarning = speedObj.value("avg_penalty_per_kmh_after_warning").toDouble(profile.staticSpeed.avgPenaltyPerKmhAfterWarning);
        if (speedObj.contains("max_penalty_per_kmh_after_warning")) profile.staticSpeed.maxPenaltyPerKmhAfterWarning = speedObj.value("max_penalty_per_kmh_after_warning").toDouble(profile.staticSpeed.maxPenaltyPerKmhAfterWarning);
    }

    return profile;
}

QJsonObject staticStabilityProfileToJson(const StaticStabilityProfile& profile) {
    QJsonObject obj;
    QJsonObject cepObj;
    cepObj.insert("ideal_m", profile.cep95.idealM);
    cepObj.insert("warning_m", profile.cep95.warningM);
    cepObj.insert("poor_m", profile.cep95.poorM);
    cepObj.insert("critical_m", profile.cep95.criticalM);
    cepObj.insert("penalty_per_meter_after_ideal", profile.cep95.penaltyPerMeterAfterIdeal);
    cepObj.insert("penalty_per_meter_after_poor", profile.cep95.penaltyPerMeterAfterPoor);
    obj.insert("cep95", cepObj);

    QJsonObject speedObj;
    speedObj.insert("warning_kmh", profile.staticSpeed.warningKmh);
    speedObj.insert("poor_kmh", profile.staticSpeed.poorKmh);
    speedObj.insert("critical_kmh", profile.staticSpeed.criticalKmh);
    speedObj.insert("avg_penalty_per_kmh_after_warning", profile.staticSpeed.avgPenaltyPerKmhAfterWarning);
    speedObj.insert("max_penalty_per_kmh_after_warning", profile.staticSpeed.maxPenaltyPerKmhAfterWarning);
    obj.insert("static_speed", speedObj);

    return obj;
}

} // namespace

ConfigManager& ConfigManager::instance() {
    static ConfigManager inst;
    return inst;
}

ConfigManager::ConfigManager() {
    resetToDefaults();
}

QString ConfigManager::getDefaultConfigPath() const {
    return QDir(getAppDirPath()).filePath("config.json");
}

void ConfigManager::resetToDefaults() {
    m_settings = AppSettings();
}

bool ConfigManager::loadConfig(const QString& filePath) {
    QString path = filePath.isEmpty() ? getDefaultConfigPath() : filePath;
    QFile file(path);
    bool exists = file.exists();
    if (!exists) {
        qWarning() << "Config file does not exist. Generating default config at:" << path;
        resetToDefaults();
        saveConfig(path);
    } else {
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qWarning() << "Could not open config file for reading:" << path << ". Using defaults.";
            resetToDefaults();
        } else {
            QByteArray data = file.readAll();
            file.close();

            QJsonDocument doc = QJsonDocument::fromJson(data);
            if (doc.isNull() || !doc.isObject()) {
                qWarning() << "Config file format is invalid JSON. Using defaults.";
                resetToDefaults();
            } else {
                QJsonObject root = doc.object();

    // Parse general configs
    if (root.contains("gnss_profile")) m_settings.gnssProfile = root.value("gnss_profile").toString();
    if (root.contains("nmea_activation_command")) m_settings.nmeaActivationCommand = root.value("nmea_activation_command").toString();
    if (root.contains("test_duration_seconds")) m_settings.testDurationSeconds = root.value("test_duration_seconds").toInt(120);
    if (root.contains("window_seconds")) m_settings.windowSeconds = root.value("window_seconds").toInt(30);
    if (root.contains("static_position_test")) m_settings.staticPositionTest = root.value("static_position_test").toBool(true);
    if (root.contains("language")) m_settings.language = root.value("language").toString("EN");

    // Parse serial settings
    if (root.contains("serial") && root.value("serial").isObject()) {
        QJsonObject serialObj = root.value("serial").toObject();
        if (serialObj.contains("port_name")) m_settings.serial.portName = serialObj.value("port_name").toString();
        if (serialObj.contains("baudrate")) m_settings.serial.baudRate = serialObj.value("baudrate").toInt(115200);
        if (serialObj.contains("databits")) m_settings.serial.dataBits = serialObj.value("databits").toInt(8);
        if (serialObj.contains("parity")) m_settings.serial.parity = serialObj.value("parity").toString();
        if (serialObj.contains("stopbits")) m_settings.serial.stopBits = serialObj.value("stopbits").toInt(1);
        if (serialObj.contains("flowcontrol")) m_settings.serial.flowControl = serialObj.value("flowcontrol").toString();
    }

    // Parse score weights
    if (root.contains("weights") && root.value("weights").isObject()) {
        QJsonObject weightsObj = root.value("weights").toObject();
        if (weightsObj.contains("signal")) m_settings.weights.signal = weightsObj.value("signal").toDouble(0.25);
        if (weightsObj.contains("accuracy")) m_settings.weights.accuracy = weightsObj.value("accuracy").toDouble(0.25);
        if (weightsObj.contains("fix")) m_settings.weights.fix = weightsObj.value("fix").toDouble(0.20);
        if (weightsObj.contains("stability")) m_settings.weights.stability = weightsObj.value("stability").toDouble(0.15);
        if (weightsObj.contains("rf")) m_settings.weights.rf = weightsObj.value("rf").toDouble(0.10);
        if (weightsObj.contains("serial")) m_settings.weights.serial = weightsObj.value("serial").toDouble(0.05);
    }

    // Parse advanced C/N0 scoring configuration
    if (root.contains("cno_scoring") && root.value("cno_scoring").isObject()) {
        QJsonObject cnoScoringObj = root.value("cno_scoring").toObject();
        if (cnoScoringObj.contains("enabled")) m_settings.cnoScoring.enabled = cnoScoringObj.value("enabled").toBool(true);
        if (cnoScoringObj.contains("use_only_satellites_used_in_fix")) m_settings.cnoScoring.useOnlySatellitesUsedInFix = cnoScoringObj.value("use_only_satellites_used_in_fix").toBool(true);
        if (cnoScoringObj.contains("fallback_to_tracked_satellites_if_used_unknown")) m_settings.cnoScoring.fallbackToTrackedSatellitesIfUsedUnknown = cnoScoringObj.value("fallback_to_tracked_satellites_if_used_unknown").toBool(true);
        if (cnoScoringObj.contains("weight_cno_score")) m_settings.cnoScoring.weightCnoScore = cnoScoringObj.value("weight_cno_score").toDouble(0.70);
        if (cnoScoringObj.contains("weight_elevation_cno")) m_settings.cnoScoring.weightElevationCno = cnoScoringObj.value("weight_elevation_cno").toDouble(0.30);
        
        if (cnoScoringObj.contains("weights") && cnoScoringObj.value("weights").isObject()) {
            QJsonObject weightsObj = cnoScoringObj.value("weights").toObject();
            if (weightsObj.contains("core")) m_settings.cnoScoring.weightCore = weightsObj.value("core").toDouble(0.65);
            if (weightsObj.contains("availability")) m_settings.cnoScoring.weightAvailability = weightsObj.value("availability").toDouble(0.35);
        }

        if (cnoScoringObj.contains("elevation_bins_by_profile") && cnoScoringObj.value("elevation_bins_by_profile").isObject()) {
            QJsonObject binsObj = cnoScoringObj.value("elevation_bins_by_profile").toObject();
            for (auto it = binsObj.begin(); it != binsObj.end(); ++it) {
                if (it.value().isArray()) {
                    QJsonArray binsArray = it.value().toArray();
                    QVector<ElevationBinConfig> profileBins;
                    for (const auto& binVal : binsArray) {
                        if (binVal.isObject()) {
                            QJsonObject binObj = binVal.toObject();
                            ElevationBinConfig bin;
                            if (binObj.contains("min_deg")) bin.minDeg = binObj.value("min_deg").toDouble();
                            if (binObj.contains("max_deg")) bin.maxDeg = binObj.value("max_deg").toDouble();
                            if (binObj.contains("expected_cno")) bin.expectedCno = binObj.value("expected_cno").toDouble();
                            if (binObj.contains("use_for_qc")) bin.useForQc = binObj.value("use_for_qc").toBool();
                            profileBins.append(bin);
                        }
                    }
                    m_settings.cnoScoring.elevationBinsByProfile[it.key()] = profileBins;
                }
            }
        }

        if (cnoScoringObj.contains("core") && cnoScoringObj.value("core").isObject()) {
            QJsonObject coreObj = cnoScoringObj.value("core").toObject();
            if (coreObj.contains("top_n")) m_settings.cnoScoring.core.topN = coreObj.value("top_n").toInt(4);
            if (coreObj.contains("min_required_for_full_core")) m_settings.cnoScoring.core.minRequiredForFullCore = coreObj.value("min_required_for_full_core").toInt(4);
            
            if (coreObj.contains("piecewise_points") && coreObj.value("piecewise_points").isArray()) {
                QJsonArray ptsArray = coreObj.value("piecewise_points").toArray();
                m_settings.cnoScoring.core.piecewisePoints.clear();
                for (const auto& ptVal : ptsArray) {
                    if (ptVal.isObject()) {
                        QJsonObject ptObj = ptVal.toObject();
                        PiecewisePoint pt;
                        pt.cno = ptObj.value("cno").toDouble();
                        pt.score = ptObj.value("score").toDouble();
                        m_settings.cnoScoring.core.piecewisePoints.append(pt);
                    }
                }
            }
        }

        if (cnoScoringObj.contains("availability") && cnoScoringObj.value("availability").isObject()) {
            QJsonObject availObj = cnoScoringObj.value("availability").toObject();
            if (availObj.contains("usable_cno_threshold")) m_settings.cnoScoring.availability.usableCnoThreshold = availObj.value("usable_cno_threshold").toDouble(30.0);
            if (availObj.contains("n_target_profile")) m_settings.cnoScoring.availability.nTargetProfile = availObj.value("n_target_profile").toString("multi_gnss_field");
            
            if (availObj.contains("n_target_values") && availObj.value("n_target_values").isObject()) {
                QJsonObject valObj = availObj.value("n_target_values").toObject();
                for (auto it = valObj.begin(); it != valObj.end(); ++it) {
                    m_settings.cnoScoring.availability.nTargetValues[it.key()] = it.value().toInt();
                }
            }
        }

        if (cnoScoringObj.contains("temporal_penalty") && cnoScoringObj.value("temporal_penalty").isObject()) {
            QJsonObject tempObj = cnoScoringObj.value("temporal_penalty").toObject();
            if (tempObj.contains("bad_cno_threshold")) m_settings.cnoScoring.temporalPenalty.badCnoThreshold = tempObj.value("bad_cno_threshold").toDouble(20.0);
            if (tempObj.contains("min_consecutive_epochs")) m_settings.cnoScoring.temporalPenalty.minConsecutiveEpochs = tempObj.value("min_consecutive_epochs").toInt(3);
            if (tempObj.contains("min_window_presence_ratio")) m_settings.cnoScoring.temporalPenalty.minWindowPresenceRatio = tempObj.value("min_window_presence_ratio").toDouble(0.20);
            if (tempObj.contains("penalty_per_satellite")) m_settings.cnoScoring.temporalPenalty.penaltyPerSatellite = tempObj.value("penalty_per_satellite").toDouble(5.0);
            if (tempObj.contains("max_penalty")) m_settings.cnoScoring.temporalPenalty.maxPenalty = tempObj.value("max_penalty").toDouble(15.0);
        }
    }

    // Parse log paths
    if (root.contains("log_paths") && root.value("log_paths").isObject()) {
        QJsonObject logsObj = root.value("log_paths").toObject();
        if (logsObj.contains("raw_dir")) m_settings.logPaths.rawDir = logsObj.value("raw_dir").toString("logs/raw");
        if (logsObj.contains("summary_dir")) m_settings.logPaths.summaryDir = logsObj.value("summary_dir").toString("logs/summary");
        if (logsObj.contains("windows_dir")) m_settings.logPaths.windowsDir = logsObj.value("windows_dir").toString("logs/windows");
        if (logsObj.contains("events_dir")) m_settings.logPaths.eventsDir = logsObj.value("events_dir").toString("logs/events");
    }

    // Parse quality thresholds
    if (root.contains("thresholds") && root.value("thresholds").isObject()) {
        QJsonObject thObj = root.value("thresholds").toObject();
        if (thObj.contains("cno") && thObj.value("cno").isObject()) {
            QJsonObject cnoObj = thObj.value("cno").toObject();
            m_settings.thresholds.cno.excellent = cnoObj.value("excellent").toDouble(40.0);
            m_settings.thresholds.cno.good = cnoObj.value("good").toDouble(35.0);
            m_settings.thresholds.cno.fair = cnoObj.value("fair").toDouble(30.0);
        }
        if (thObj.contains("accuracy") && thObj.value("accuracy").isObject()) {
            QJsonObject accObj = thObj.value("accuracy").toObject();
            m_settings.thresholds.accuracy.excellent = accObj.value("excellent").toDouble(2.0);
            m_settings.thresholds.accuracy.good = accObj.value("good").toDouble(5.0);
        }
        if (thObj.contains("hdop") && thObj.value("hdop").isObject()) {
            QJsonObject hdopObj = thObj.value("hdop").toObject();
            m_settings.thresholds.hdop.excellent = hdopObj.value("excellent").toDouble(1.0);
        }
    }

    if (root.contains("accuracy_scoring") && root.value("accuracy_scoring").isObject()) {
        QJsonObject accuracyScoringObj = root.value("accuracy_scoring").toObject();
        if (accuracyScoringObj.contains("accuracy_penalty_per_meter_after_excellent")) {
            m_settings.accuracyScoring.accuracyPenaltyPerMeterAfterExcellent =
                accuracyScoringObj.value("accuracy_penalty_per_meter_after_excellent").toDouble(m_settings.accuracyScoring.accuracyPenaltyPerMeterAfterExcellent);
        }
        if (accuracyScoringObj.contains("accuracy_penalty_per_meter_after_good")) {
            m_settings.accuracyScoring.accuracyPenaltyPerMeterAfterGood =
                accuracyScoringObj.value("accuracy_penalty_per_meter_after_good").toDouble(m_settings.accuracyScoring.accuracyPenaltyPerMeterAfterGood);
        }
        if (accuracyScoringObj.contains("hdop_penalty_per_unit_after_excellent")) {
            m_settings.accuracyScoring.hdopPenaltyPerUnitAfterExcellent =
                accuracyScoringObj.value("hdop_penalty_per_unit_after_excellent").toDouble(m_settings.accuracyScoring.hdopPenaltyPerUnitAfterExcellent);
        }
    }

    if (root.contains("fix_scoring") && root.value("fix_scoring").isObject()) {
        QJsonObject fixScoringObj = root.value("fix_scoring").toObject();
        if (fixScoringObj.contains("fix_loss_penalty")) {
            m_settings.fixScoring.fixLossPenalty =
                fixScoringObj.value("fix_loss_penalty").toDouble(m_settings.fixScoring.fixLossPenalty);
        }
        if (fixScoringObj.contains("outage_penalty_per_second")) {
            m_settings.fixScoring.outagePenaltyPerSecond =
                fixScoringObj.value("outage_penalty_per_second").toDouble(m_settings.fixScoring.outagePenaltyPerSecond);
        }
    }

    if (root.contains("rf_scoring") && root.value("rf_scoring").isObject()) {
        QJsonObject rfScoringObj = root.value("rf_scoring").toObject();
        if (rfScoringObj.contains("critical_jamming_penalty")) {
            m_settings.rfScoring.criticalJammingPenalty =
                rfScoringObj.value("critical_jamming_penalty").toDouble(m_settings.rfScoring.criticalJammingPenalty);
        }
        if (rfScoringObj.contains("warning_jamming_penalty")) {
            m_settings.rfScoring.warningJammingPenalty =
                rfScoringObj.value("warning_jamming_penalty").toDouble(m_settings.rfScoring.warningJammingPenalty);
        }
        if (rfScoringObj.contains("antenna_short_penalty")) {
            m_settings.rfScoring.antennaShortPenalty =
                rfScoringObj.value("antenna_short_penalty").toDouble(m_settings.rfScoring.antennaShortPenalty);
        }
        if (rfScoringObj.contains("antenna_open_penalty")) {
            m_settings.rfScoring.antennaOpenPenalty =
                rfScoringObj.value("antenna_open_penalty").toDouble(m_settings.rfScoring.antennaOpenPenalty);
        }
        if (rfScoringObj.contains("jamming_thresholds") && rfScoringObj.value("jamming_thresholds").isObject()) {
            QJsonObject threshObj = rfScoringObj.value("jamming_thresholds").toObject();
            if (threshObj.contains("warning_cw_suppression")) {
                m_settings.rfScoring.thresholds.warningCwSuppression = threshObj.value("warning_cw_suppression").toInt(m_settings.rfScoring.thresholds.warningCwSuppression);
            }
            if (threshObj.contains("critical_cw_suppression")) {
                m_settings.rfScoring.thresholds.criticalCwSuppression = threshObj.value("critical_cw_suppression").toInt(m_settings.rfScoring.thresholds.criticalCwSuppression);
            }
        }
    }

    if (root.contains("static_stability") && root.value("static_stability").isObject()) {
        QJsonObject stabilityObj = root.value("static_stability").toObject();
        if (stabilityObj.contains("profile")) {
            m_settings.staticStability.profile = stabilityObj.value("profile").toString(m_settings.staticStability.profile);
        }

        if (stabilityObj.contains("profiles") && stabilityObj.value("profiles").isObject()) {
            QJsonObject profilesObj = stabilityObj.value("profiles").toObject();
            for (auto it = profilesObj.begin(); it != profilesObj.end(); ++it) {
                if (!it.value().isObject()) continue;
                StaticStabilityProfile fallback = m_settings.staticStability.profiles.value(it.key(), StaticStabilityProfile());
                m_settings.staticStability.profiles[it.key()] = staticStabilityProfileFromJson(it.value().toObject(), fallback);
            }
        }
    }

    if (root.contains("weather_attenuation") && root.value("weather_attenuation").isObject()) {
        QJsonObject weatherObj = root.value("weather_attenuation").toObject();
        if (weatherObj.contains("good_db")) m_settings.weatherAttenuation.goodDb = weatherObj.value("good_db").toDouble(0.0);
        if (weatherObj.contains("cloudy_db")) m_settings.weatherAttenuation.cloudyDb = weatherObj.value("cloudy_db").toDouble(1.5);
        if (weatherObj.contains("rain_db")) m_settings.weatherAttenuation.rainDb = weatherObj.value("rain_db").toDouble(3.0);
    }
            }
        }
    }
    
    // Always force unselected on load
    m_settings.activeWeatherAttenuationDb = -1.0;

    ensureDirectoriesAndGuides();

    return true;
}

bool ConfigManager::saveConfig(const QString& filePath) {
    QString path = filePath.isEmpty() ? getDefaultConfigPath() : filePath;
    // Try reading existing content first to preserve comments and other keys
    QJsonObject root;
    QFile readFile(path);
    if (readFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QJsonDocument readDoc = QJsonDocument::fromJson(readFile.readAll());
        if (readDoc.isObject()) {
            root = readDoc.object();
        }
        readFile.close();
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Could not open config file for writing:" << path;
        return false;
    }

    root.insert("gnss_profile", m_settings.gnssProfile);
    root.insert("nmea_activation_command", m_settings.nmeaActivationCommand);
    root.insert("test_duration_seconds", m_settings.testDurationSeconds);
    root.insert("window_seconds", m_settings.windowSeconds);
    root.insert("static_position_test", m_settings.staticPositionTest);
    root.insert("language", m_settings.language);

    // Serial
    QJsonObject serialObj;
    serialObj.insert("port_name", m_settings.serial.portName);
    serialObj.insert("baudrate", m_settings.serial.baudRate);
    serialObj.insert("databits", m_settings.serial.dataBits);
    serialObj.insert("parity", m_settings.serial.parity);
    serialObj.insert("stopbits", m_settings.serial.stopBits);
    serialObj.insert("flowcontrol", m_settings.serial.flowControl);
    root.insert("serial", serialObj);

    // Weights
    QJsonObject weightsObj;
    weightsObj.insert("signal", m_settings.weights.signal);
    weightsObj.insert("accuracy", m_settings.weights.accuracy);
    weightsObj.insert("fix", m_settings.weights.fix);
    weightsObj.insert("stability", m_settings.weights.stability);
    weightsObj.insert("rf", m_settings.weights.rf);
    weightsObj.insert("serial", m_settings.weights.serial);
    root.insert("weights", weightsObj);

    // Log paths
    QJsonObject logsObj;
    logsObj.insert("raw_dir", m_settings.logPaths.rawDir);
    logsObj.insert("summary_dir", m_settings.logPaths.summaryDir);
    logsObj.insert("windows_dir", m_settings.logPaths.windowsDir);
    logsObj.insert("events_dir", m_settings.logPaths.eventsDir);
    root.insert("log_paths", logsObj);

    // Save quality thresholds
    QJsonObject thObj;
    QJsonObject cnoObj;
    cnoObj.insert("excellent", m_settings.thresholds.cno.excellent);
    cnoObj.insert("good", m_settings.thresholds.cno.good);
    cnoObj.insert("fair", m_settings.thresholds.cno.fair);
    thObj.insert("cno", cnoObj);

    QJsonObject accObj;
    accObj.insert("excellent", m_settings.thresholds.accuracy.excellent);
    accObj.insert("good", m_settings.thresholds.accuracy.good);
    thObj.insert("accuracy", accObj);

    QJsonObject hdopObj;
    hdopObj.insert("excellent", m_settings.thresholds.hdop.excellent);
    thObj.insert("hdop", hdopObj);

    root.insert("thresholds", thObj);

    QJsonObject accuracyScoringObj;
    accuracyScoringObj.insert("accuracy_penalty_per_meter_after_excellent", m_settings.accuracyScoring.accuracyPenaltyPerMeterAfterExcellent);
    accuracyScoringObj.insert("accuracy_penalty_per_meter_after_good", m_settings.accuracyScoring.accuracyPenaltyPerMeterAfterGood);
    accuracyScoringObj.insert("hdop_penalty_per_unit_after_excellent", m_settings.accuracyScoring.hdopPenaltyPerUnitAfterExcellent);
    root.insert("accuracy_scoring", accuracyScoringObj);

    QJsonObject fixScoringObj;
    fixScoringObj.insert("fix_loss_penalty", m_settings.fixScoring.fixLossPenalty);
    fixScoringObj.insert("outage_penalty_per_second", m_settings.fixScoring.outagePenaltyPerSecond);
    root.insert("fix_scoring", fixScoringObj);

    QJsonObject rfScoringObj;
    rfScoringObj.insert("critical_jamming_penalty", m_settings.rfScoring.criticalJammingPenalty);
    rfScoringObj.insert("warning_jamming_penalty", m_settings.rfScoring.warningJammingPenalty);
    rfScoringObj.insert("antenna_short_penalty", m_settings.rfScoring.antennaShortPenalty);
    rfScoringObj.insert("antenna_open_penalty", m_settings.rfScoring.antennaOpenPenalty);

    QJsonObject jammingThresholdsObj;
    jammingThresholdsObj.insert("warning_cw_suppression", m_settings.rfScoring.thresholds.warningCwSuppression);
    jammingThresholdsObj.insert("critical_cw_suppression", m_settings.rfScoring.thresholds.criticalCwSuppression);
    rfScoringObj.insert("jamming_thresholds", jammingThresholdsObj);

    root.insert("rf_scoring", rfScoringObj);

    // Save advanced C/N0 scoring configuration
    QJsonObject cnoScoringObj;
    cnoScoringObj.insert("enabled", m_settings.cnoScoring.enabled);
    cnoScoringObj.insert("use_only_satellites_used_in_fix", m_settings.cnoScoring.useOnlySatellitesUsedInFix);
    cnoScoringObj.insert("fallback_to_tracked_satellites_if_used_unknown", m_settings.cnoScoring.fallbackToTrackedSatellitesIfUsedUnknown);
    cnoScoringObj.insert("weight_cno_score", m_settings.cnoScoring.weightCnoScore);
    cnoScoringObj.insert("weight_elevation_cno", m_settings.cnoScoring.weightElevationCno);
    
    QJsonObject cnoWeights;
    cnoWeights.insert("core", m_settings.cnoScoring.weightCore);
    cnoWeights.insert("availability", m_settings.cnoScoring.weightAvailability);
    cnoScoringObj.insert("weights", cnoWeights);

    QJsonObject binsByProfileObj;
    for (auto it = m_settings.cnoScoring.elevationBinsByProfile.begin(); it != m_settings.cnoScoring.elevationBinsByProfile.end(); ++it) {
        QJsonArray binArray;
        for (const auto& bin : it.value()) {
            QJsonObject binObj;
            binObj.insert("min_deg", bin.minDeg);
            binObj.insert("max_deg", bin.maxDeg);
            binObj.insert("expected_cno", bin.expectedCno);
            binObj.insert("use_for_qc", bin.useForQc);
            binArray.append(binObj);
        }
        binsByProfileObj.insert(it.key(), binArray);
    }
    cnoScoringObj.insert("elevation_bins_by_profile", binsByProfileObj);

    QJsonObject coreObj;
    coreObj.insert("top_n", m_settings.cnoScoring.core.topN);
    coreObj.insert("min_required_for_full_core", m_settings.cnoScoring.core.minRequiredForFullCore);
    QJsonArray ptsArray;
    for (const auto& pt : m_settings.cnoScoring.core.piecewisePoints) {
        QJsonObject ptObj;
        ptObj.insert("cno", pt.cno);
        ptObj.insert("score", pt.score);
        ptsArray.append(ptObj);
    }
    coreObj.insert("piecewise_points", ptsArray);
    cnoScoringObj.insert("core", coreObj);

    QJsonObject availObj;
    availObj.insert("usable_cno_threshold", m_settings.cnoScoring.availability.usableCnoThreshold);
    availObj.insert("n_target_profile", m_settings.cnoScoring.availability.nTargetProfile);
    QJsonObject valObj;
    for (auto it = m_settings.cnoScoring.availability.nTargetValues.begin(); it != m_settings.cnoScoring.availability.nTargetValues.end(); ++it) {
        valObj.insert(it.key(), it.value());
    }
    availObj.insert("n_target_values", valObj);
    cnoScoringObj.insert("availability", availObj);

    QJsonObject tempObj;
    tempObj.insert("bad_cno_threshold", m_settings.cnoScoring.temporalPenalty.badCnoThreshold);
    tempObj.insert("min_consecutive_epochs", m_settings.cnoScoring.temporalPenalty.minConsecutiveEpochs);
    tempObj.insert("min_window_presence_ratio", m_settings.cnoScoring.temporalPenalty.minWindowPresenceRatio);
    tempObj.insert("penalty_per_satellite", m_settings.cnoScoring.temporalPenalty.penaltyPerSatellite);
    tempObj.insert("max_penalty", m_settings.cnoScoring.temporalPenalty.maxPenalty);
    cnoScoringObj.insert("temporal_penalty", tempObj);

    root.insert("cno_scoring", cnoScoringObj);

    QJsonObject staticStabilityObj;
    staticStabilityObj.insert("profile", m_settings.staticStability.profile);
    QJsonObject stabilityProfilesObj;
    for (auto it = m_settings.staticStability.profiles.begin(); it != m_settings.staticStability.profiles.end(); ++it) {
        stabilityProfilesObj.insert(it.key(), staticStabilityProfileToJson(it.value()));
    }
    staticStabilityObj.insert("profiles", stabilityProfilesObj);
    root.insert("static_stability", staticStabilityObj);

    QJsonObject weatherObj;
    weatherObj.insert("good_db", m_settings.weatherAttenuation.goodDb);
    weatherObj.insert("cloudy_db", m_settings.weatherAttenuation.cloudyDb);
    weatherObj.insert("rain_db", m_settings.weatherAttenuation.rainDb);
    root.insert("weather_attenuation", weatherObj);

    QJsonDocument doc(root);
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();

    return true;
}

void ConfigManager::ensureDirectoriesAndGuides() {
    QDir appDir(getAppDirPath());

    // Create logs structure
    QStringList dirs = {
        m_settings.logPaths.rawDir,
        m_settings.logPaths.summaryDir,
        m_settings.logPaths.windowsDir,
        m_settings.logPaths.eventsDir
    };
    for (const auto& dirPath : dirs) {
        QDir d = QDir::isRelativePath(dirPath) ? QDir(appDir.filePath(dirPath)) : QDir(dirPath);
        if (!d.exists()) {
            d.mkpath(".");
        }
    }

    // Write user_guide_en.txt
    QString guideEnPath = appDir.filePath("user_guide_en.txt");
    if (!QFile::exists(guideEnPath)) {
        QFile file(guideEnPath);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QString content = 
                "# GNSS RS232 Analyzer User Guide\n\n"
                "## 1. Connect Device\n"
                "* Select the COM port and appropriate Baudrate for your GNSS device.\n"
                "* Select the default command profile (Auto Detect or NMEA Only).\n"
                "* Click **Connect COM** to start communication.\n\n"
                "## 2. Testing\n"
                "* Choose the default test duration (1, 2, or 5 minutes).\n"
                "* Click **Start Test** to initiate the signal evaluation process.\n"
                "* You can click **Abort Test** at any time.\n\n"
                "## 3. Analysis & Diagnosis Reports\n"
                "* Switch to the **Analysis & Reports** tab to see detailed C/N0 charts and static position stability.\n"
                "* View diagnosis reports for suspected hardware or software faults.\n";
            file.write(content.toUtf8());
            file.close();
        }
    }

    // Write user_guide_vi.txt
    QString guideViPath = appDir.filePath("user_guide_vi.txt");
    if (!QFile::exists(guideViPath)) {
        QFile file(guideViPath);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QString content = 
                "# Hướng dẫn sử dụng GNSS RS232 Analyzer\n\n"
                "## 1. Kết nối thiết bị\n"
                "* Chọn cổng COM mặc định và tốc độ Baudrate phù hợp với thiết bị GNSS của bạn.\n"
                "* Chọn cấu hình cấu lệnh phù hợp (Auto Detect hoặc NMEA Only).\n"
                "* Nhấn nút **Kết nối COM** để bắt đầu giao tiếp.\n\n"
                "## 2. Kiểm thử thiết bị\n"
                "* Chọn thời gian test mặc định (1 phút, 2 phút hoặc 5 phút).\n"
                "* Nhấn nút **Bắt đầu Test** để khởi chạy quá trình đánh giá chất lượng tín hiệu.\n"
                "* Bạn có thể nhấn **Hủy Test** bất cứ lúc nào nếu cần.\n\n"
                "## 3. Xem báo cáo & Chẩn đoán lỗi\n"
                "* Chuyển qua tab **Analysis & Reports** để xem chi tiết biểu đồ C/N0, độ ổn định vị trí tĩnh.\n"
                "* Xem báo cáo chẩn đoán sự cố phần cứng/phần mềm ở góc dưới của tab phân tích.\n";
            file.write(content.toUtf8());
            file.close();
        }
    }
}

} // namespace GnssAnalyzer::Config
