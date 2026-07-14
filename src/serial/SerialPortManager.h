#ifndef SERIAL_PORT_MANAGER_H
#define SERIAL_PORT_MANAGER_H

#include <QObject>
#include <QTimer>
#include "model/GnssSnapshot.h"
#include "config/ConfigManager.h"

#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <errno.h>
#endif

namespace GnssAnalyzer::Serial {

class SerialPortManager : public QObject {
    Q_OBJECT
public:
    static SerialPortManager& instance();

    QStringList availablePorts() const;
    
    bool connectPort(const Config::SerialConfig& config);
    void disconnectPort();
    
    bool isConnected() const { return m_connected; }
    void writeCommand(const QString& command);
    void writeBinaryCommand(const QByteArray& command);

    Model::SerialStatus statistics() const { return m_stats; }
    void clearStatistics();

signals:
    void lineRead(const QString& line);
    void packetRead(const QByteArray& packet);
    void statsUpdated(const Model::SerialStatus& stats);
    void connectionStatusChanged(bool connected, bool simulating);
    void rawBytesLogged(const QByteArray& bytes, bool isRx);

private slots:
    void handlePollRead();

private:
    SerialPortManager();
    ~SerialPortManager();
    SerialPortManager(const SerialPortManager&) = delete;
    SerialPortManager& operator=(const SerialPortManager&) = delete;

#ifdef Q_OS_WIN
    HANDLE m_hComm = INVALID_HANDLE_VALUE;
#else
    int m_fd = -1;
#endif
    QTimer* m_pollTimer = nullptr;

    bool m_connected = false;
    QByteArray m_rxBuffer;
    bool m_waitingForPacketCompletion = false;
    int m_partialPacketChunkCount = 0;

    // Statistics
    Model::SerialStatus m_stats;

    // Helpers
    void extractBufferedPackets();
    void markPacketFragmented();
    void markPacketCompleted(bool reassembled);
    QByteArray formatBinaryPacketForLog(const QByteArray& packet) const;
};

} // namespace GnssAnalyzer::Serial

#endif // SERIAL_PORT_MANAGER_H
