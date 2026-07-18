#include "diagnosis/FuzzyEngine.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <algorithm>

#include <QCoreApplication>
#include <QDir>

namespace GnssAnalyzer::Diagnosis {

FuzzyEngine& FuzzyEngine::instance() {
    static FuzzyEngine inst;
    return inst;
}

FuzzyEngine::FuzzyEngine() {
    QString appPath = QDir(QCoreApplication::applicationDirPath()).filePath("fuzzy.json");
    if (QFile::exists(appPath)) {
        loadConfig(appPath);
    } else {
        loadConfig("fuzzy.json");
    }
}

bool FuzzyEngine::loadConfig(const QString& filepath) {
    QFile file(filepath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Could not open fuzzy config:" << filepath;
        return false;
    }
    
    QByteArray data = file.readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        qWarning() << "Invalid JSON format in fuzzy config:" << filepath;
        return false;
    }
    
    m_config = doc.object();
    return true;
}

double FuzzyEngine::trap(double x, double a, double b, double c, double d) {
    if (x <= a || x >= d) return 0.0;
    if (x >= b && x <= c) return 1.0;
    if (x > a && x < b) return (x - a) / (b - a);
    if (x > c && x < d) return (d - x) / (d - c);
    return 0.0;
}

double FuzzyEngine::getMembership(const QString& variable, const QString& set, double x) {
    if (!m_config.contains("sets")) return 0.0;
    QJsonObject setsObj = m_config["sets"].toObject();
    
    if (!setsObj.contains(variable)) return 0.0;
    QJsonObject varObj = setsObj[variable].toObject();
    
    if (!varObj.contains(set)) return 0.0;
    QJsonArray pts = varObj[set].toArray();
    
    if (pts.size() == 4) {
        return trap(x, pts[0].toDouble(), pts[1].toDouble(), pts[2].toDouble(), pts[3].toDouble());
    } else if (pts.size() == 3) {
        return trap(x, pts[0].toDouble(), pts[1].toDouble(), pts[1].toDouble(), pts[2].toDouble());
    }
    return 0.0;
}

QString FuzzyEngine::evalExternal(const FuzzyInputs& inputs) {
    double cw_high = getMembership("cw", "High", inputs.cw);
    double cw_med = getMembership("cw", "Med", inputs.cw);
    double cw_low = getMembership("cw", "Low", inputs.cw);
    
    double agc_high = getMembership("agc_dev", "High", inputs.agc_dev);
    
    double noise_high = getMembership("noise_dev", "High", inputs.noise_dev);
    double noise_elevated = getMembership("noise_dev", "Elevated", inputs.noise_dev);
    double noise_base = getMembership("noise_dev", "Base", inputs.noise_dev);
    
    double cn0_med = getMembership("cn0_high", "Med", inputs.cn0_high);
    
    double severe = std::max(std::min(cw_high, agc_high), std::min(noise_high, cw_low));
    double moderate = std::min(std::max(cw_med, noise_elevated), cn0_med);
    double none = std::min(cw_low, noise_base);
    
    if (severe > moderate && severe > none && severe > 0.3) return "Severe";
    if (moderate > none && moderate > 0.3) return "Moderate";
    return "None";
}

QString FuzzyEngine::evalAntenna(const FuzzyInputs& inputs) {
    double agc_high = getMembership("agc_dev", "High", inputs.agc_dev);
    double agc_normal = getMembership("agc_dev", "Normal", inputs.agc_dev);
    
    double cn0_low = getMembership("cn0_high", "Low", inputs.cn0_high);
    double cn0_med = getMembership("cn0_high", "Med", inputs.cn0_high);
    double cn0_high = getMembership("cn0_high", "High", inputs.cn0_high);
    
    double cw_low = getMembership("cw", "Low", inputs.cw);
    
    double agc_frozen = getMembership("agc_resp", "Frozen", inputs.agc_resp);
    double agc_responsive = getMembership("agc_resp", "Responsive", inputs.agc_resp);
    
    double fault_1 = std::min({agc_high, cn0_low, cw_low});
    double fault_2 = std::min(agc_frozen, 1.0 - cn0_low); 
    
    double fault = std::max(fault_1, fault_2);
    
    double good = std::min({cn0_high, agc_normal, agc_responsive});
    double suspect = std::min(cn0_med, agc_normal);
    
    if (fault > good && fault > suspect && fault > 0.3) return "Fault";
    if (suspect > good && suspect > 0.3) return "Suspect";
    if (good > 0.3) return "Good";
    return "Suspect";
}

QString FuzzyEngine::evalPosition(const FuzzyInputs& inputs) {
    double drop_large = getMembership("cn0_drop", "Large", inputs.cn0_drop);
    double drop_med = getMembership("cn0_drop", "Med", inputs.cn0_drop);
    
    double sat_few = getMembership("sat_used", "Few", inputs.sat_used);
    double sat_many = getMembership("sat_used", "Many", inputs.sat_used);
    
    double cn0_high = getMembership("cn0_high", "High", inputs.cn0_high);
    
    double var_fluct = getMembership("cn0_var_low", "Fluct", inputs.cn0_var_low);
    
    double hdop_poor = getMembership("hdop", "Poor", inputs.hdop);
    double hdop_fair = getMembership("hdop", "Fair", inputs.hdop);
    double hdop_good = getMembership("hdop", "Good", inputs.hdop);
    
    double poor_1 = std::min(drop_large, sat_few);
    double poor_2 = std::min(var_fluct, hdop_poor);
    double poor = std::max(poor_1, poor_2);
    
    double marginal = std::max(drop_med, hdop_fair);
    double good = std::min({cn0_high, sat_many, hdop_good});
    
    if (poor > marginal && poor > good && poor > 0.3) return "Poor";
    if (marginal > good && marginal > 0.3) return "Marginal";
    if (good > 0.3) return "Good";
    return "Marginal";
}

QString FuzzyEngine::evalModule(const FuzzyInputs& inputs) {
    double noise_high = getMembership("noise_dev", "High", inputs.noise_dev);
    double noise_base = getMembership("noise_dev", "Base", inputs.noise_dev);
    
    double agc_high = getMembership("agc_dev", "High", inputs.agc_dev);
    double cw_low = getMembership("cw", "Low", inputs.cw);
    
    double fault = noise_high;
    double suspect = std::min(agc_high, noise_base);
    double good = std::min(noise_base, cw_low);
    
    if (fault > suspect && fault > good && fault > 0.3) return "Fault";
    if (suspect > good && suspect > 0.3) return "Suspect";
    if (good > 0.3) return "Good";
    return "Good";
}

FuzzyResult FuzzyEngine::evaluate(const FuzzyInputs& inputs) {
    FuzzyResult res;
    
    QString ext = evalExternal(inputs);
    res.external_interf = ext;
    
    if (inputs.aStatus == "Open" || inputs.aStatus == "Short") {
        res.antenna_health = "Fault";
    }
    
    if (inputs.dummy_load) {
        res.module_health = evalModule(inputs);
    } else {
        res.module_health = "N/A (No dummy load)";
    }
    
    if (ext == "Severe") {
        if (res.antenna_health != "Fault") {
            res.antenna_health = "Indeterminate (masked by interference)";
        }
        res.position_quality = "Indeterminate (masked by interference)";
        res.hint = "Tắt nguồn nhiễu (sạc tẩu/dashcam) rồi đo lại.";
    } else {
        if (res.antenna_health != "Fault") {
            res.antenna_health = evalAntenna(inputs);
        }
        res.position_quality = evalPosition(inputs);
    }
    
    return res;
}

} // namespace GnssAnalyzer::Diagnosis
