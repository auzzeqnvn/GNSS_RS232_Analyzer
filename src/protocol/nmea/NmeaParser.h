#ifndef NMEA_PARSER_H
#define NMEA_PARSER_H

#include "model/GnssSnapshot.h"
#include <QHash>
#include <QSet>

namespace GnssAnalyzer::Protocol::Nmea {

class NmeaParser {
public:
    static NmeaParser& instance();

    bool parse(const QString& sentence, Model::GnssSnapshot& snapshot);

private:
    NmeaParser() = default;
    ~NmeaParser() = default;
    NmeaParser(const NmeaParser&) = delete;
    NmeaParser& operator=(const NmeaParser&) = delete;

    void parseGGA(const QStringList& fields, Model::GnssFixState& fixState);
    void parseRMC(const QStringList& fields, Model::GnssFixState& fixState);
    void parseGSA(const QStringList& fields, Model::GnssFixState& fixState, QMap<int, Model::SatelliteInfo>& satellites);
    void parseGSV(const QStringList& fields, QMap<int, Model::SatelliteInfo>& satellites);
    void parsePQTMEPE(const QStringList& fields, Model::GnssFixState& fixState);
    void parsePQTMJamming(const QStringList& fields, Model::RfStatus& rf);
    void parsePQTMAntenna(const QStringList& fields, Model::RfStatus& rf);

    struct GsvCycleState {
        int expectedMessages = 0;
        QSet<int> seenSvIds;
    };

    QHash<int, GsvCycleState> m_gsvCycles;
};

} // namespace GnssAnalyzer::Protocol::Nmea

#endif // NMEA_PARSER_H
