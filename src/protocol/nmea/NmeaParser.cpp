#include "protocol/nmea/NmeaParser.h"
#include <QStringList>
#include <QDebug>

namespace GnssAnalyzer::Protocol::Nmea {

NmeaParser& NmeaParser::instance() {
    static NmeaParser inst;
    return inst;
}

bool NmeaParser::parse(const QString& sentence, Model::GnssSnapshot& snapshot) {
    if (!sentence.startsWith('$')) return false;

    // Handle GSHT custom device info query protocol (with noise tolerance)
    bool isGsht = sentence.startsWith('$') && sentence.contains('#') && 
                  sentence.contains('<') && sentence.contains('>') &&
                  (sentence.contains("GS") || sentence.contains("HT") || sentence.contains("SHT"));
                  
    if (isGsht) {
        int hashIdx = sentence.lastIndexOf('#');
        if (hashIdx == -1) return false;
        int lastCommaIdx = sentence.lastIndexOf(',', hashIdx);
        if (lastCommaIdx == -1) return false;

        QString dataPart = sentence.left(lastCommaIdx + 1);
        QString checksumPart = sentence.mid(lastCommaIdx + 1, hashIdx - lastCommaIdx - 1);

        int sum = 0;
        for (int i = 0; i < dataPart.length(); ++i) {
            sum += dataPart.at(i).toLatin1();
        }
        int computedChecksum = sum & 255;

        // Log checksum warning but do NOT abort parsing in production to survive high transmission noise
        if (computedChecksum != checksumPart.toInt()) {
            qWarning() << "GSHT Checksum warning (noise detected)! Computed:" << computedChecksum << "Received:" << checksumPart << "Packet:" << sentence;
            snapshot.serial.invalidChecksumCount++;
        }

        int startAngle = sentence.indexOf('<');
        if (startAngle != -1) {
            int endContentIdx = lastCommaIdx;
            if (endContentIdx > startAngle) {
                QString contentPart = sentence.mid(startAngle + 1, endContentIdx - startAngle - 1);
                
                // Remove '>' characters if they exist (standard or corrupted)
                contentPart.remove('>');

                int commaIdx = contentPart.indexOf(',');
                if (commaIdx != -1) {
                    int infoCode = contentPart.left(commaIdx).toInt();
                    QString infoContent = contentPart.mid(commaIdx + 1);

                    if (infoCode == 2) {
                        snapshot.device.deviceType = infoContent;
                        snapshot.device.valid = true;
                    } else if (infoCode == 3) {
                        snapshot.device.imei = infoContent;
                        snapshot.device.valid = true;
                    }
                }
            }
        }
        snapshot.serial.validProprietaryCount++;
        return true;
    }

    // Strips NMEA standard checksum
    QString cleanData = sentence;
    int asteriskIdx = cleanData.indexOf('*');
    if (asteriskIdx != -1) {
        cleanData = cleanData.left(asteriskIdx);
    }

    QStringList fields = cleanData.split(',');
    if (fields.isEmpty()) return false;

    QString header = fields[0];
    QString cleanDataLower = cleanData.toLower();

    if (header.endsWith("GGA")) {
        parseGGA(fields, snapshot.fixState);
        snapshot.serial.validNmeaCount++;
        return true;
    } else if (header.endsWith("RMC")) {
        parseRMC(fields, snapshot.fixState);
        snapshot.serial.validNmeaCount++;
        return true;
    } else if (header.endsWith("GSA")) {
        parseGSA(fields, snapshot.fixState, snapshot.satellites);
        snapshot.serial.validNmeaCount++;
        return true;
    } else if (header.endsWith("GSV")) {
        parseGSV(fields, snapshot.satellites);
        snapshot.fixState.svsVisible = fields[3].toInt();
        snapshot.serial.validNmeaCount++;
        return true;
    } else if (header == "$GPTXT" && cleanDataLower.contains("pcgp inv format")) {
        snapshot.gnssModule.vendor = "u-blox";
        if (snapshot.gnssModule.moduleName == "--") {
            snapshot.gnssModule.moduleName = "u-blox (auto-detected)";
        }
        snapshot.serial.validProprietaryCount++;
        return true;
    } else if (header.startsWith("$PQTM")) {
        snapshot.gnssModule.vendor = "Quectel";
        if (header == "$PQTMVERNO") {
            snapshot.gnssModule.moduleName = "Quectel";
            if (fields.size() > 1) {
                snapshot.gnssModule.firmwareVersion = fields.mid(1).join(",");
            }
        }
        if (header == "$PQTMEPE") {
            parsePQTMEPE(fields, snapshot.fixState);
        } else if (header == "$PQTMJAMMINGSTATUS") {
            parsePQTMJamming(fields, snapshot.rf);
        } else if (header == "$PQTMANTENNASTATUS") {
            parsePQTMAntenna(fields, snapshot.rf);
        }
        snapshot.serial.validProprietaryCount++;
        return true;
    } else if (header.startsWith("$PMTK")) {
        snapshot.gnssModule.vendor = "Quectel";
        snapshot.gnssModule.moduleName = "Quectel legacy";
        if (header == "$PMTK705" && fields.size() > 1) {
            snapshot.gnssModule.firmwareVersion = fields.mid(1).join(",");
        }
        snapshot.serial.validProprietaryCount++;
        return true;
    } else if (header.startsWith("$PAIR")) {
        snapshot.gnssModule.vendor = "Quectel";
        snapshot.gnssModule.moduleName = "Quectel PAIR";
        if (header == "$PAIR020" && fields.size() > 1) {
            snapshot.gnssModule.firmwareVersion = fields.mid(1).join(",");
        }
        snapshot.serial.validProprietaryCount++;
        return true;
    } else if (header.startsWith("$PUBX")) {
        snapshot.gnssModule.vendor = "u-blox";
        if (snapshot.gnssModule.moduleName == "--") {
            snapshot.gnssModule.moduleName = "u-blox";
        }
        snapshot.serial.validProprietaryCount++;
        return true;
    }

    snapshot.serial.unknownMessageCount++;
    return false;
}

void NmeaParser::parseGGA(const QStringList& fields, Model::GnssFixState& fixState) {
    if (fields.size() < 10) return;

    // Fix status quality
    int quality = fields[6].toInt();
    int svs = fields[7].toInt();
    double hdop = fields[8].toDouble();
    double alt = fields[9].toDouble();

    fixState.svsUsed = svs;
    fixState.hdop = hdop;
    fixState.altitude = alt;

    if (quality == 1) fixState.fixType = Model::FixType::Fix3D;
    else if (quality == 2) fixState.fixType = Model::FixType::Fix3D;
    else if (quality == 4 || quality == 5) fixState.fixType = Model::FixType::Fix3D; // RTK
    else if (quality == 6) fixState.fixType = Model::FixType::DeadReckoning;
    else {
        fixState.fixType = Model::FixType::NoFix;
        fixState.fixValid = false;
        fixState.latitude = 0.0;
        fixState.longitude = 0.0;
        fixState.altitude = 0.0;
    }

    if (quality > 0) {
        fixState.fixValid = true;
    }

    // Parse latitude DDMM.MMMM
    if (!fields[2].isEmpty()) {
        double rawLat = fields[2].toDouble();
        int deg = static_cast<int>(rawLat / 100.0);
        double min = rawLat - (deg * 100.0);
        double lat = deg + (min / 60.0);
        if (fields[3] == "S") lat = -lat;
        fixState.latitude = lat;
    }

    // Parse longitude DDDMM.MMMM
    if (!fields[4].isEmpty()) {
        double rawLon = fields[4].toDouble();
        int deg = static_cast<int>(rawLon / 100.0);
        double min = rawLon - (deg * 100.0);
        double lon = deg + (min / 60.0);
        if (fields[5] == "W") lon = -lon;
        fixState.longitude = lon;
    }
}

void NmeaParser::parseRMC(const QStringList& fields, Model::GnssFixState& fixState) {
    if (fields.size() < 9) return;

    QString status = fields[2];
    double speedKnots = fields[7].toDouble();
    double course = fields[8].toDouble();

    fixState.fixValid = (status == "A");
    if (fixState.fixValid) {
        fixState.speed = speedKnots * 1.852; // Convert knots to km/h
        fixState.heading = course;

        // Parse latitude DDMM.MMMM
        if (!fields[3].isEmpty()) {
            double rawLat = fields[3].toDouble();
            int deg = static_cast<int>(rawLat / 100.0);
            double min = rawLat - (deg * 100.0);
            double lat = deg + (min / 60.0);
            if (fields[4] == "S") lat = -lat;
            fixState.latitude = lat;
        }

        // Parse longitude DDDMM.MMMM
        if (!fields[5].isEmpty()) {
            double rawLon = fields[5].toDouble();
            int deg = static_cast<int>(rawLon / 100.0);
            double min = rawLon - (deg * 100.0);
            double lon = deg + (min / 60.0);
            if (fields[6] == "W") lon = -lon;
            fixState.longitude = lon;
        }
    } else {
        fixState.fixType = Model::FixType::NoFix;
        fixState.latitude = 0.0;
        fixState.longitude = 0.0;
        fixState.speed = 0.0;
        fixState.heading = 0.0;
    }
}

void NmeaParser::parseGSV(const QStringList& fields, QMap<int, Model::SatelliteInfo>& satellites) {
    if (fields.size() < 4) return;

    QString header = fields[0];
    Model::GnssSystem system = Model::GnssSystem::Unknown;
    if (header.startsWith("$GP") || header.startsWith("$BDGP")) system = Model::GnssSystem::GPS;
    else if (header.startsWith("$GL")) system = Model::GnssSystem::GLONASS;
    else if (header.startsWith("$GA")) system = Model::GnssSystem::Galileo;
    else if (header.startsWith("$GB") || header.startsWith("$BD")) system = Model::GnssSystem::BeiDou;

    int totalMsgs = fields[1].toInt();
    int msgNum    = fields[2].toInt();
    const int systemKey = static_cast<int>(system);
    auto& cycleState = m_gsvCycles[systemKey];
    if (msgNum <= 1) {
        cycleState.expectedMessages = totalMsgs;
        cycleState.seenSvIds.clear();
    } else if (cycleState.expectedMessages != totalMsgs) {
        cycleState.expectedMessages = totalMsgs;
    }

    // Parse up to 4 satellites per sentence
    int numFields = fields.size();
    for (int i = 4; i < numFields - 3; i += 4) {
        if (i + 3 >= numFields) break;

        int svId = fields[i].toInt();
        double elev = fields[i + 1].toDouble();
        double azim = fields[i + 2].toDouble();
        double cno = fields[i + 3].toDouble();

        if (svId == 0) continue;

        // Preserve usedInFix if satellite already exists
        bool previouslyUsed = false;
        if (satellites.contains(svId)) {
            previouslyUsed = satellites[svId].usedInFix;
        }

        Model::SatelliteInfo sat;
        sat.system = system;
        sat.svId = svId;
        sat.elevation = elev;
        sat.azimuth = azim;
        sat.cno = cno;
        sat.usedInFix = previouslyUsed;
        sat.signalName = system == Model::GnssSystem::GPS ? "L1 C/A"
                       : system == Model::GnssSystem::GLONASS ? "L1OF"
                       : system == Model::GnssSystem::Galileo ? "E1" : "B1I";

        satellites[svId] = sat;
        cycleState.seenSvIds.insert(svId);
    }

    if (totalMsgs > 0 && msgNum >= totalMsgs) {
        QList<int> missingSvIds;
        for (auto it = satellites.cbegin(); it != satellites.cend(); ++it) {
            if (it.value().system == system && !cycleState.seenSvIds.contains(it.value().svId)) {
                missingSvIds.append(it.key());
            }
        }

        for (int svId : missingSvIds) {
            satellites.remove(svId);
        }

        cycleState.seenSvIds.clear();
        cycleState.expectedMessages = 0;
    }
}

void NmeaParser::parsePQTMEPE(const QStringList& fields, Model::GnssFixState& fixState) {
    if (fields.size() < 6) return;

    double epe2d = fields[4].toDouble();
    double epe3d = fields[5].toDouble();

    fixState.hAcc = epe2d;
    fixState.vAcc = epe3d;
    fixState.hasAccuracy = true;
}

void NmeaParser::parsePQTMJamming(const QStringList& fields, Model::RfStatus& rf) {
    if (fields.size() < 3) return;

    int state = fields[2].toInt();
    
    if (state == 1) {
        rf.jammingState = Model::JammingState::Healthy;
    } else if (state == 2) {
        rf.jammingState = Model::JammingState::Warning;
        rf.warningCount++;
    } else if (state == 3) {
        rf.jammingState = Model::JammingState::Critical;
        rf.criticalCount++;
    } else {
        rf.jammingState = Model::JammingState::Unknown;
    }
}

void NmeaParser::parsePQTMAntenna(const QStringList& fields, Model::RfStatus& rf) {
    if (fields.size() < 3) return;

    int state = fields[2].toInt();
    if (fields.size() > 3) {
        rf.antennaPower = fields[3] == "1" ? "on" : fields[3] == "0" ? "off" : "unknown";
    }

    if (state == 1) {
        rf.antennaStatus = Model::AntennaStatus::Normal;
    } else if (state == 2) {
        rf.antennaStatus = Model::AntennaStatus::Open;
        rf.antennaOpenCount++;
    } else if (state == 3) {
        rf.antennaStatus = Model::AntennaStatus::Short;
        rf.antennaShortCount++;
    } else {
        rf.antennaStatus = Model::AntennaStatus::Unknown;
    }
}

void NmeaParser::parseGSA(const QStringList& fields, Model::GnssFixState& fixState, QMap<int, Model::SatelliteInfo>& satellites) {
    if (fields.size() < 15) return;

    QString header = fields[0];
    Model::GnssSystem targetSystem = Model::GnssSystem::Unknown;
    if (header.startsWith("$GP") || header.startsWith("$BDGP")) targetSystem = Model::GnssSystem::GPS;
    else if (header.startsWith("$GL")) targetSystem = Model::GnssSystem::GLONASS;
    else if (header.startsWith("$GA")) targetSystem = Model::GnssSystem::Galileo;
    else if (header.startsWith("$GB") || header.startsWith("$BD")) targetSystem = Model::GnssSystem::BeiDou;

    const int pdopIdx = fields.size() - 3;
    const int hdopIdx = fields.size() - 2;
    const int vdopIdx = fields.size() - 1;

    if (pdopIdx >= 0 && pdopIdx < fields.size() && !fields[pdopIdx].isEmpty()) {
        fixState.pdop = fields[pdopIdx].toDouble();
    }
    if (hdopIdx >= 0 && hdopIdx < fields.size() && !fields[hdopIdx].isEmpty()) {
        fixState.hdop = fields[hdopIdx].toDouble();
    }
    if (vdopIdx >= 0 && vdopIdx < fields.size() && !fields[vdopIdx].isEmpty()) {
        fixState.vdop = fields[vdopIdx].toDouble();
    }

    // Reset usedInFix for all satellites belonging to the target constellation before reading active list
    for (auto it = satellites.begin(); it != satellites.end(); ++it) {
        if (targetSystem == Model::GnssSystem::Unknown || it.value().system == targetSystem) {
            it.value().usedInFix = false;
        }
    }

    // Parse the 12 satellite slots (index 3 to 14) in the GSA sentence
    for (int i = 3; i <= 14; ++i) {
        if (i >= fields.size()) break;
        if (fields[i].isEmpty()) continue;
        int svId = fields[i].toInt();
        if (svId == 0) continue;

        if (satellites.contains(svId)) {
            satellites[svId].usedInFix = true;
        } else {
            Model::SatelliteInfo sat;
            sat.svId = svId;
            sat.system = targetSystem;
            sat.usedInFix = true;
            sat.cno = 0.0;
            sat.signalName = targetSystem == Model::GnssSystem::GPS ? "L1 C/A" : targetSystem == Model::GnssSystem::GLONASS ? "L1OF" : targetSystem == Model::GnssSystem::Galileo ? "E1" : "B1I";
            satellites[svId] = sat;
        }
    }
}

} // namespace GnssAnalyzer::Protocol::Nmea
