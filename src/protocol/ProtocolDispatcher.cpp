#include "protocol/ProtocolDispatcher.h"
#include "protocol/nmea/NmeaParser.h"
#include "serial/SerialPortManager.h"
#include <QDebug>

namespace GnssAnalyzer::Protocol {

ProtocolDispatcher& ProtocolDispatcher::instance() {
    static ProtocolDispatcher inst;
    return inst;
}

ProtocolDispatcher::ProtocolDispatcher() {
    clearSnapshot();
    // Connect to serial port manager read stream
    connect(&Serial::SerialPortManager::instance(), &Serial::SerialPortManager::lineRead, 
            this, &ProtocolDispatcher::processRawLine);
    connect(&Serial::SerialPortManager::instance(), &Serial::SerialPortManager::packetRead,
            this, &ProtocolDispatcher::processRawPacket);
}

void ProtocolDispatcher::clearSnapshot() {
    m_snapshot = Model::GnssSnapshot();
    m_snapshot.pcTimestamp = QDateTime::currentDateTime();
}

bool ProtocolDispatcher::verifyChecksum(const QString& sentence) const {
    if (!sentence.startsWith('$')) return false;

    int asteriskIdx = sentence.indexOf('*');
    if (asteriskIdx == -1 || asteriskIdx + 2 >= sentence.length()) return false;

    QString data = sentence.mid(1, asteriskIdx - 1);
    QString hex = sentence.mid(asteriskIdx + 1, 2).toUpper();

    char computed = 0;
    for (int i = 0; i < data.length(); ++i) {
        computed ^= data.at(i).toLatin1();
    }

    QString computedHex = QString::number(computed, 16).toUpper().rightJustified(2, '0');
    return computedHex == hex;
}

bool ProtocolDispatcher::verifyUbxChecksum(const QByteArray& packet) const {
    if (packet.size() < 8 || static_cast<quint8>(packet[0]) != 0xB5 || static_cast<quint8>(packet[1]) != 0x62) {
        return false;
    }

    quint8 ckA = 0;
    quint8 ckB = 0;
    for (int i = 2; i < packet.size() - 2; ++i) {
        ckA = static_cast<quint8>(ckA + static_cast<quint8>(packet[i]));
        ckB = static_cast<quint8>(ckB + ckA);
    }

    return ckA == static_cast<quint8>(packet[packet.size() - 2]) &&
           ckB == static_cast<quint8>(packet[packet.size() - 1]);
}

void ProtocolDispatcher::processRawLine(const QString& line) {
    m_snapshot.pcTimestamp = QDateTime::currentDateTime();

    // Check if the received line contains multiple concatenated device packets (no newlines between them)
    // Noise-tolerant check: look for '#' and any GSHT-like indicators
    bool containsGsht = line.contains('#') && (line.contains("GS") || line.contains("HT") || line.contains("SHT"));
    if (containsGsht) {
        int startIdx = 0;
        while ((startIdx = line.indexOf('$', startIdx)) != -1) {
            int endIdx = line.indexOf('#', startIdx);
            if (endIdx == -1) break;

            QString singlePacket = line.mid(startIdx, endIdx - startIdx + 1);
            processSinglePacket(singlePacket);
            
            startIdx = endIdx + 1;
        }
    } else {
        processSinglePacket(line);
    }

    syncSerialStatistics();
    emit snapshotUpdated(m_snapshot);
}

void ProtocolDispatcher::processRawPacket(const QByteArray& packet) {
    m_snapshot.pcTimestamp = QDateTime::currentDateTime();
    processUbxPacket(packet);
    syncSerialStatistics();
    emit snapshotUpdated(m_snapshot);
}

void ProtocolDispatcher::processSinglePacket(const QString& packet) {
    if (packet.isEmpty()) return;

    // Verify NMEA checksum
    if (packet.startsWith('$')) {
        // Noise-tolerant check for device packet
        bool isGsht = packet.contains('#') && (packet.contains("GS") || packet.contains("HT") || packet.contains("SHT"));
        if (isGsht || verifyChecksum(packet)) {
            // Checksum matches or it's a device info packet, parse
            Nmea::NmeaParser::instance().parse(packet, m_snapshot);
        } else {
            m_snapshot.serial.invalidChecksumCount++;
            qWarning() << "Parser check: Invalid checksum on packet:" << packet;
        }
    } else {
        m_snapshot.serial.parserErrorCount++;
    }
}

void ProtocolDispatcher::processUbxPacket(const QByteArray& packet) {
    if (!verifyUbxChecksum(packet)) {
        m_snapshot.serial.invalidChecksumCount++;
        qWarning() << "Parser check: Invalid UBX checksum on packet:" << packet.toHex().toUpper();
        return;
    }

    if (packet.size() < 8) {
        m_snapshot.serial.parserErrorCount++;
        return;
    }

    const quint8 messageClass = static_cast<quint8>(packet[2]);
    const quint8 messageId = static_cast<quint8>(packet[3]);
    const quint16 payloadLength =
        static_cast<quint8>(packet[4]) |
        (static_cast<quint16>(static_cast<quint8>(packet[5])) << 8);
    const QByteArray payload = packet.mid(6, payloadLength);

    if (messageClass == 0x0A && messageId == 0x04) {
        const QList<QByteArray> fields = payload.split('\0');
        for (const QByteArray& rawField : fields) {
            QString field = QString::fromLatin1(rawField).trimmed();
            if (field.isEmpty()) continue;
            if (m_snapshot.gnssModule.firmwareVersion == "--") {
                m_snapshot.gnssModule.firmwareVersion = field;
            }
            if (field.startsWith("PROTVER=", Qt::CaseInsensitive)) {
                m_snapshot.gnssModule.protocolVersion = field.section('=', 1);
            } else if (field.startsWith("MOD=", Qt::CaseInsensitive)) {
                m_snapshot.gnssModule.moduleName = field.section('=', 1);
            }
        }

        if (m_snapshot.gnssModule.vendor == "--") {
            m_snapshot.gnssModule.vendor = "u-blox";
        }
        if (m_snapshot.gnssModule.moduleName == "--") {
            m_snapshot.gnssModule.moduleName = "u-blox";
        }
        m_snapshot.serial.validProprietaryCount++;
        return;
    }

    if (messageClass == 0x0A && messageId == 0x38 && payload.size() >= 20) {
        if (m_snapshot.gnssModule.vendor == "--") {
            m_snapshot.gnssModule.vendor = "u-blox";
        }

        const int blockOffset = payload.size() >= 28 ? 4 : 0;
        if (payload.size() >= blockOffset + 15) {
            const quint8 antStatus = static_cast<quint8>(payload[blockOffset + 2]);
            const quint8 antPower = static_cast<quint8>(payload[blockOffset + 3]);
            const quint16 noisePerMs =
                static_cast<quint8>(payload[blockOffset + 10]) |
                (static_cast<quint16>(static_cast<quint8>(payload[blockOffset + 11])) << 8);
            const quint8 jamInd = static_cast<quint8>(payload[blockOffset + 14]);

            if (jamInd >= 100) {
                m_snapshot.rf.jammingState = Model::JammingState::Critical;
            } else if (jamInd >= 40) {
                m_snapshot.rf.jammingState = Model::JammingState::Warning;
            } else if (jamInd > 0) {
                m_snapshot.rf.jammingState = Model::JammingState::Healthy;
            }

            switch (antStatus) {
            case 2:
                m_snapshot.rf.antennaStatus = Model::AntennaStatus::Normal;
                break;
            case 3:
                m_snapshot.rf.antennaStatus = Model::AntennaStatus::Short;
                break;
            case 4:
                m_snapshot.rf.antennaStatus = Model::AntennaStatus::Open;
                break;
            default:
                m_snapshot.rf.antennaStatus = Model::AntennaStatus::Unknown;
                break;
            }

            m_snapshot.rf.antennaPower =
                antPower == 1 ? "off" :
                antPower == 2 ? "on" :
                antPower == 3 ? "unknown" :
                "unknown";
            m_snapshot.rf.noisePerMs = noisePerMs;
        }

        m_snapshot.serial.validProprietaryCount++;
        return;
    }

    m_snapshot.serial.unknownMessageCount++;
}

void ProtocolDispatcher::syncSerialStatistics() {
    auto stats = Serial::SerialPortManager::instance().statistics();
    m_snapshot.serial.rxBytes = stats.rxBytes;
    m_snapshot.serial.txBytes = stats.txBytes;
    m_snapshot.serial.framingErrorCount = stats.framingErrorCount;
    m_snapshot.serial.parityErrorCount = stats.parityErrorCount;
    m_snapshot.serial.overrunErrorCount = stats.overrunErrorCount;
    m_snapshot.serial.fragmentedPackets = stats.fragmentedPackets;
    m_snapshot.serial.reassembledPackets = stats.reassembledPackets;
    m_snapshot.serial.malformedPackets = stats.malformedPackets;
}

} // namespace GnssAnalyzer::Protocol
