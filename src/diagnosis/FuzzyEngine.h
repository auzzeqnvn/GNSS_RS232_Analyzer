#ifndef FUZZY_ENGINE_H
#define FUZZY_ENGINE_H

#include <QString>
#include <QMap>
#include <QJsonObject>
#include <QVector>

namespace GnssAnalyzer::Diagnosis {

struct FuzzyInputs {
    double cn0_high = 0.0;
    double cn0_drop = 0.0;
    double sat_used = 0.0;
    double hdop = 0.0;
    double cn0_var_low = 0.0;
    double agc_dev = 0.0;
    double cw = 0.0;
    double noise_dev = 0.0;
    double agc_resp = 0.0;
    QString aStatus = "Normal"; // Normal, Open, Short
    bool dummy_load = false;
};

struct FuzzyResult {
    QString antenna_health = "Indeterminate";
    QString position_quality = "Indeterminate";
    QString external_interf = "Indeterminate";
    QString module_health = "Indeterminate";
    QString hint = "";
};

class FuzzyEngine {
public:
    static FuzzyEngine& instance();

    bool loadConfig(const QString& filepath);
    FuzzyResult evaluate(const FuzzyInputs& inputs);

private:
    FuzzyEngine();
    ~FuzzyEngine() = default;
    FuzzyEngine(const FuzzyEngine&) = delete;
    FuzzyEngine& operator=(const FuzzyEngine&) = delete;

    double trap(double x, double a, double b, double c, double d);
    double getMembership(const QString& variable, const QString& set, double x);

    QString evalExternal(const FuzzyInputs& inputs);
    QString evalAntenna(const FuzzyInputs& inputs);
    QString evalPosition(const FuzzyInputs& inputs);
    QString evalModule(const FuzzyInputs& inputs);

    QJsonObject m_config;
};

} // namespace GnssAnalyzer::Diagnosis

#endif // FUZZY_ENGINE_H
