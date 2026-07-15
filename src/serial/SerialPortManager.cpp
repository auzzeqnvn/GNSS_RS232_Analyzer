#include "serial/SerialPortManager.h"
#include <QDebug>
#include <QDir>
#include <QFileInfo>

#ifndef Q_OS_WIN
#include <sys/ioctl.h>
#include <linux/serial.h>
#endif

namespace GnssAnalyzer::Serial {

SerialPortManager& SerialPortManager::instance() {
    static SerialPortManager inst;
    return inst;
}

SerialPortManager::SerialPortManager() {
    m_pollTimer = new QTimer(this);
    connect(m_pollTimer, &QTimer::timeout, this, &SerialPortManager::handlePollRead);
}

SerialPortManager::~SerialPortManager() {
    disconnectPort();
}

QStringList SerialPortManager::availablePorts() const {
    QStringList ports;

#ifdef Q_OS_WIN
    // Query active COM ports from the Windows Hardware Registry
    HKEY hKey;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DEVICEMAP\\SERIALCOMM", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        char valueName[256];
        BYTE valueData[256];
        DWORD nameSize, dataSize, dataType;
        DWORD index = 0;
        
        while (true) {
            nameSize = sizeof(valueName);
            dataSize = sizeof(valueData);
            LSTATUS status = RegEnumValueA(hKey, index, valueName, &nameSize, NULL, &dataType, valueData, &dataSize);
            if (status == ERROR_SUCCESS) {
                QString portName = QString::fromLocal8Bit(reinterpret_cast<char*>(valueData));
                if (!ports.contains(portName)) {
                    ports.append(portName);
                }
                index++;
            } else {
                break;
            }
        }
        RegCloseKey(hKey);
    }
#else
    // Scan standard serial ports on Linux/Unix systems
    QDir devDir("/dev");
    QStringList filters;
    filters << "ttyUSB*" << "ttyACM*" << "ttyS*" << "ttyAMA*";
    QStringList files = devDir.entryList(filters, QDir::System);
    for (const QString& file : files) {
        if (file.startsWith("ttyS")) {
            // For ttyS* (standard PC serial ports), verify that a physical UART chip is present.
            int fd = ::open(("/dev/" + file).toLocal8Bit().constData(), O_RDWR | O_NONBLOCK | O_NOCTTY);
            if (fd >= 0) {
                struct serial_struct serinfo;
                if (::ioctl(fd, TIOCGSERIAL, &serinfo) == 0) {
                    if (serinfo.type != PORT_UNKNOWN) {
                        ports.append("/dev/" + file);
                    }
                }
                ::close(fd);
            }
        } else {
            // For dynamically created physical devices (ttyUSB*, ttyACM*, ttyAMA*), trust sysfs device symlink.
            if (QFileInfo::exists("/sys/class/tty/" + file + "/device")) {
                ports.append("/dev/" + file);
            }
        }
    }
#endif

    return ports;
}

bool SerialPortManager::connectPort(const Config::SerialConfig& config) {
    disconnectPort();
    clearStatistics();

#ifdef Q_OS_WIN
    // Use the uncpath format (\\\\.\\COM10) to support large COM index numbers
    QString portPath = "\\\\.\\" + config.portName;
    m_hComm = CreateFileA(
        portPath.toLocal8Bit().constData(),
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL
    );

    if (m_hComm == INVALID_HANDLE_VALUE) {
        qWarning() << "Failed to open COM port via CreateFileA, Error Code:" << GetLastError();
        return false;
    }

    // Configure non-blocking serial timeouts
    COMMTIMEOUTS timeouts = {};
    timeouts.ReadIntervalTimeout = MAXDWORD;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    timeouts.ReadTotalTimeoutConstant = 0;
    timeouts.WriteTotalTimeoutMultiplier = 0;
    timeouts.WriteTotalTimeoutConstant = 0;

    if (!SetCommTimeouts(m_hComm, &timeouts)) {
        qWarning() << "Failed to set Serial Timeouts!";
        CloseHandle(m_hComm);
        m_hComm = INVALID_HANDLE_VALUE;
        return false;
    }

    // Configure DCB Serial State Link Parameters
    DCB dcb = {};
    dcb.DCBlength = sizeof(dcb);
    if (!GetCommState(m_hComm, &dcb)) {
        qWarning() << "Failed to get Serial State DCB!";
        CloseHandle(m_hComm);
        m_hComm = INVALID_HANDLE_VALUE;
        return false;
    }

    dcb.BaudRate = config.baudRate;
    dcb.ByteSize = config.dataBits;

    // Parity mapping
    if (config.parity == "Odd") {
        dcb.Parity = ODDPARITY;
        dcb.fParity = TRUE;
    } else if (config.parity == "Even") {
        dcb.Parity = EVENPARITY;
        dcb.fParity = TRUE;
    } else {
        dcb.Parity = NOPARITY;
        dcb.fParity = FALSE;
    }

    // Stop Bits mapping
    if (config.stopBits == 2) {
        dcb.StopBits = TWOSTOPBITS;
    } else {
        dcb.StopBits = ONESTOPBIT;
    }

    // Flow Control configuration
    if (config.flowControl == "Hardware") {
        dcb.fOutxCtsFlow = TRUE;
        dcb.fRtsControl = RTS_CONTROL_HANDSHAKE;
    } else {
        dcb.fOutxCtsFlow = FALSE;
        dcb.fRtsControl = RTS_CONTROL_DISABLE;
    }

    if (!SetCommState(m_hComm, &dcb)) {
        qWarning() << "Failed to configure DCB Comm state parameters!";
        CloseHandle(m_hComm);
        m_hComm = INVALID_HANDLE_VALUE;
        return false;
    }

    m_connected = true;

    // Flush any pending bytes in buffer queues
    PurgeComm(m_hComm, PURGE_RXCLEAR | PURGE_TXCLEAR | PURGE_RXABORT | PURGE_TXABORT);

    // Start non-blocking polling timer every 25 milliseconds
    m_pollTimer->start(25);

    emit connectionStatusChanged(m_connected, false);
    return true;
#else
    m_fd = ::open(config.portName.toUtf8().constData(), O_RDWR | O_NOCTTY | O_NDELAY | O_CLOEXEC);
    if (m_fd < 0) {
        qWarning() << "Failed to open serial port:" << config.portName << "Error:" << errno;
        return false;
    }

    // Set non-blocking mode
    ::fcntl(m_fd, F_SETFL, FNDELAY);

    struct termios options = {};
    if (::tcgetattr(m_fd, &options) != 0) {
        qWarning() << "Failed to get Serial State termios options! Error:" << errno;
        ::close(m_fd);
        m_fd = -1;
        return false;
    }

    // Baudrate mapping
    speed_t speed = B115200;
    switch (config.baudRate) {
        case 4800:   speed = B4800; break;
        case 9600:   speed = B9600; break;
        case 19200:  speed = B19200; break;
        case 38400:  speed = B38400; break;
        case 57600:  speed = B57600; break;
        case 115200: speed = B115200; break;
        case 230400: speed = B230400; break;
        default:     speed = B115200; break;
    }
    ::cfsetispeed(&options, speed);
    ::cfsetospeed(&options, speed);

    // DataBits mapping
    options.c_cflag &= ~CSIZE;
    if (config.dataBits == 7) {
        options.c_cflag |= CS7;
    } else {
        options.c_cflag |= CS8;
    }

    // Parity mapping
    if (config.parity == "Odd") {
        options.c_cflag |= PARENB;
        options.c_cflag |= PARODD;
    } else if (config.parity == "Even") {
        options.c_cflag |= PARENB;
        options.c_cflag &= ~PARODD;
    } else {
        options.c_cflag &= ~PARENB;
    }

    // StopBits mapping
    if (config.stopBits == 2) {
        options.c_cflag |= CSTOPB;
    } else {
        options.c_cflag &= ~CSTOPB;
    }

    // Flow Control mapping
    if (config.flowControl == "Hardware") {
        options.c_cflag |= CRTSCTS;
    } else {
        options.c_cflag &= ~CRTSCTS;
    }

    // Enable receiver & set local mode
    options.c_cflag |= (CLOCAL | CREAD);

    // Raw mode inputs/outputs setup (prevent processing carriage returns, echo, etc.)
    options.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    options.c_oflag &= ~OPOST;
    options.c_iflag &= ~(IXON | IXOFF | IXANY);
    if (config.flowControl == "Software") {
        options.c_iflag |= (IXON | IXOFF);
    }
    options.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL);

    if (::tcsetattr(m_fd, TCSANOW, &options) != 0) {
        qWarning() << "Failed to apply termios configurations! Error:" << errno;
        ::close(m_fd);
        m_fd = -1;
        return false;
    }

    m_connected = true;

    // Flush any pending bytes in buffer queues
    ::tcflush(m_fd, TCIOFLUSH);

    // Start non-blocking polling timer every 25 milliseconds
    m_pollTimer->start(25);

    emit connectionStatusChanged(m_connected, false);
    return true;
#endif
}

void SerialPortManager::disconnectPort() {
    if (!m_connected) return;

    m_pollTimer->stop();
#ifdef Q_OS_WIN
    if (m_hComm != INVALID_HANDLE_VALUE) {
        CloseHandle(m_hComm);
        m_hComm = INVALID_HANDLE_VALUE;
    }
#else
    if (m_fd >= 0) {
        ::close(m_fd);
        m_fd = -1;
    }
#endif

    m_connected = false;
    m_rxBuffer.clear();
    m_waitingForPacketCompletion = false;
    m_partialPacketChunkCount = 0;
    emit connectionStatusChanged(m_connected, false);
}

void SerialPortManager::writeCommand(const QString& command) {
    if (!m_connected) return;

    QString cmd = command;
    if (!cmd.endsWith("\r\n")) {
        cmd += "\r\n";
    }

    QByteArray data = cmd.toUtf8();
    m_stats.txBytes += data.size();

#ifdef Q_OS_WIN
    if (m_hComm != INVALID_HANDLE_VALUE) {
        DWORD bytesWritten = 0;
        WriteFile(m_hComm, data.constData(), data.size(), &bytesWritten, NULL);
    }
#else
    if (m_fd >= 0) {
        ssize_t written = ::write(m_fd, data.constData(), data.size());
        if (written < 0) {
            qWarning() << "Failed to write data to serial port, error:" << errno;
        }
    }
#endif

    emit rawBytesLogged(data, false);
    emit statsUpdated(m_stats);
}

void SerialPortManager::writeBinaryCommand(const QByteArray& command) {
    if (!m_connected || command.isEmpty()) return;

    m_stats.txBytes += command.size();

#ifdef Q_OS_WIN
    if (m_hComm != INVALID_HANDLE_VALUE) {
        DWORD bytesWritten = 0;
        WriteFile(m_hComm, command.constData(), static_cast<DWORD>(command.size()), &bytesWritten, NULL);
    }
#else
    if (m_fd >= 0) {
        ssize_t written = ::write(m_fd, command.constData(), command.size());
        if (written < 0) {
            qWarning() << "Failed to write binary data to serial port, error:" << errno;
        }
    }
#endif

    emit rawBytesLogged(formatBinaryPacketForLog(command), false);
    emit statsUpdated(m_stats);
}

void SerialPortManager::clearStatistics() {
    m_stats = Model::SerialStatus();
    emit statsUpdated(m_stats);
}

void SerialPortManager::handlePollRead() {
#ifdef Q_OS_WIN
    if (m_hComm == INVALID_HANDLE_VALUE) return;

    char buffer[512];
    DWORD bytesRead = 0;

    // Read available bytes asynchronously
    if (ReadFile(m_hComm, buffer, sizeof(buffer) - 1, &bytesRead, NULL)) {
        if (bytesRead > 0) {
            m_stats.rxBytes += bytesRead;
            QByteArray rawData(buffer, bytesRead);
            m_rxBuffer.append(rawData);
            extractBufferedPackets();

            emit statsUpdated(m_stats);
        }
    } else {
        DWORD err = GetLastError();
        if (err != ERROR_IO_PENDING && err != 0) {
            qWarning() << "Win32 ReadFile failed! Error Code:" << err << ". Disconnecting port.";
            m_stats.overrunErrorCount++;
            emit statsUpdated(m_stats);
            disconnectPort(); // Disconnect immediately to stop the polling timer and prevent freeze loops
        }
    }
#else
    if (m_fd < 0) return;

    char buffer[512];
    int bytesRead = ::read(m_fd, buffer, sizeof(buffer) - 1);
    if (bytesRead > 0) {
        m_stats.rxBytes += bytesRead;
        QByteArray rawData(buffer, bytesRead);
        m_rxBuffer.append(rawData);
        extractBufferedPackets();

        emit statsUpdated(m_stats);
    } else if (bytesRead < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            qWarning() << "POSIX read failed! Error:" << errno << ". Disconnecting port.";
            m_stats.overrunErrorCount++;
            emit statsUpdated(m_stats);
            disconnectPort();
        }
    }
#endif
}

void SerialPortManager::extractBufferedPackets() {
    while (true) {
        int dollarIdx = m_rxBuffer.indexOf('$');
        int ubxIdx = m_rxBuffer.indexOf(QByteArray::fromHex("B562"));
        int startIdx = -1;
        bool startsWithUbx = false;

        if (dollarIdx == -1) {
            startIdx = ubxIdx;
            startsWithUbx = (ubxIdx != -1);
        } else if (ubxIdx == -1 || dollarIdx < ubxIdx) {
            startIdx = dollarIdx;
        } else {
            startIdx = ubxIdx;
            startsWithUbx = true;
        }

        if (startIdx == -1) {
            if (m_rxBuffer.size() > 2048) {
                m_stats.malformedPackets++;
                m_rxBuffer.clear();
            }
            return;
        }

        if (startIdx > 0) {
            m_stats.malformedPackets++;
            m_rxBuffer.remove(0, startIdx);
        }

        if (startsWithUbx || m_rxBuffer.startsWith(QByteArray::fromHex("B562"))) {
            if (m_rxBuffer.size() < 6) {
                markPacketFragmented();
                return;
            }

            const quint16 payloadLength =
                static_cast<quint8>(m_rxBuffer[4]) |
                (static_cast<quint16>(static_cast<quint8>(m_rxBuffer[5])) << 8);
            const int packetLength = 6 + static_cast<int>(payloadLength) + 2;

            if (m_rxBuffer.size() < packetLength) {
                markPacketFragmented();
                return;
            }

            QByteArray packetBytes = m_rxBuffer.left(packetLength);
            m_rxBuffer.remove(0, packetLength);
            markPacketCompleted(m_partialPacketChunkCount > 1);
            emit rawBytesLogged(formatBinaryPacketForLog(packetBytes), true);
            emit packetRead(packetBytes);
            continue;
        }

        int nextDollarIdx = m_rxBuffer.indexOf('$', 1);
        int hashIdx = m_rxBuffer.indexOf('#', 1);
        int asteriskIdx = m_rxBuffer.indexOf('*', 1);

        const bool looksLikeDevicePacket =
            m_rxBuffer.startsWith("$GS") || m_rxBuffer.startsWith("$HT") || m_rxBuffer.startsWith("$SHT");

        if (looksLikeDevicePacket && hashIdx != -1 && (nextDollarIdx == -1 || hashIdx < nextDollarIdx)) {
            QByteArray packetBytes = m_rxBuffer.left(hashIdx + 1);
            m_rxBuffer.remove(0, hashIdx + 1);
            QString packet = QString::fromUtf8(packetBytes).trimmed();
            if (!packet.isEmpty()) {
                markPacketCompleted(m_partialPacketChunkCount > 1);
                emit rawBytesLogged((packet + "\r\n").toUtf8(), true);
                emit lineRead(packet);
            }
            continue;
        }

        if (asteriskIdx != -1 && asteriskIdx + 2 < m_rxBuffer.size()) {
            int packetEnd = asteriskIdx + 3;
            if (packetEnd < m_rxBuffer.size() && m_rxBuffer[packetEnd] == '\r') packetEnd++;
            if (packetEnd < m_rxBuffer.size() && m_rxBuffer[packetEnd] == '\n') packetEnd++;

            QByteArray packetBytes = m_rxBuffer.left(packetEnd);
            m_rxBuffer.remove(0, packetEnd);
            QString packet = QString::fromUtf8(packetBytes).trimmed();
            if (!packet.isEmpty()) {
                markPacketCompleted(m_partialPacketChunkCount > 1);
                emit rawBytesLogged((packet + "\r\n").toUtf8(), true);
                emit lineRead(packet);
            }
            continue;
        }

        if (nextDollarIdx > 0) {
            m_stats.malformedPackets++;
            m_rxBuffer.remove(0, nextDollarIdx);
            continue;
        }

        markPacketFragmented();
        return;
    }
}

void SerialPortManager::markPacketFragmented() {
    if (!m_waitingForPacketCompletion) {
        m_waitingForPacketCompletion = true;
        m_partialPacketChunkCount = 1;
        m_stats.fragmentedPackets++;
        return;
    }
    m_partialPacketChunkCount++;
}

void SerialPortManager::markPacketCompleted(bool reassembled) {
    if (reassembled) {
        m_stats.reassembledPackets++;
    }
    m_waitingForPacketCompletion = false;
    m_partialPacketChunkCount = 0;
}

QByteArray SerialPortManager::formatBinaryPacketForLog(const QByteArray& packet) const {
    return "UBX:" + packet.toHex().toUpper();
}

} // namespace GnssAnalyzer::Serial
