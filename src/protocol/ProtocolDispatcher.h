#ifndef PROTOCOL_DISPATCHER_H
#define PROTOCOL_DISPATCHER_H

#include <QObject>
#include <QByteArray>
#include "model/GnssSnapshot.h"

namespace GnssAnalyzer::Protocol {

class ProtocolDispatcher : public QObject {
    Q_OBJECT
public:
    static ProtocolDispatcher& instance();

    const Model::GnssSnapshot& currentSnapshot() const { return m_snapshot; }
    void clearSnapshot();

public slots:
    void processRawLine(const QString& line);
    void processRawPacket(const QByteArray& packet);

signals:
    void snapshotUpdated(const Model::GnssSnapshot& snapshot);

private:
    ProtocolDispatcher();
    ~ProtocolDispatcher() = default;
    ProtocolDispatcher(const ProtocolDispatcher&) = delete;
    ProtocolDispatcher& operator=(const ProtocolDispatcher&) = delete;

    Model::GnssSnapshot m_snapshot;
    bool verifyChecksum(const QString& sentence) const;
    bool verifyUbxChecksum(const QByteArray& packet) const;
    void processSinglePacket(const QString& packet);
    void processUbxPacket(const QByteArray& packet);
    void syncSerialStatistics();
};

} // namespace GnssAnalyzer::Protocol

#endif // PROTOCOL_DISPATCHER_H
