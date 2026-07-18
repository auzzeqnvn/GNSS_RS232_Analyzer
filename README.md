# GNSS RS232 Quality Analyzer

**Version 1.2.1** — Desktop application (C++20 / Qt 5) for automated GNSS signal quality testing and analysis in manufacturing/QC environments.

---

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Architecture](#architecture)
- [Module Reference](#module-reference)
- [Data Flow](#data-flow)
- [Scoring System](#scoring-system)
- [Diagnosis Engine](#diagnosis-engine)
- [Configuration Reference](#configuration-reference)
- [Supported GNSS Protocols](#supported-gnss-protocols)
- [Build Instructions](#build-instructions)
- [Usage Guide](#usage-guide)
- [Logging Output](#logging-output)
- [Project Structure](#project-structure)

---

## Overview

GNSS RS232 Quality Analyzer connects to a GNSS-enabled device via a Windows COM serial port, collects NMEA and proprietary messages in real-time, and performs objective quality scoring across 6 dimensions. At the end of each test session, the system generates structured log files and a diagnostic report identifying the root cause of any detected quality issue.

The application is designed for factory floor use: one operator, one device, one test cycle — producing a clear PASS / FAIL verdict.

---

## Features

- **Real-time serial communication** over Windows COM port (Win32 API, polled I/O)
- **NMEA 0183 parsing** — GGA, RMC, GSA, GSV sentences + PQTM proprietary sentences
- **UBX binary protocol** support — u-blox MON-VER, MON-RF for RF health and firmware version polling
- **Automatic GNSS module detection** — u-blox, Quectel, generic NMEA-only modes
- **6-dimension scoring engine** — Signal, Accuracy, Fix, Stability, RF, Serial
- **Elevation-weighted C/N0 scoring** with configurable profile bins
- **Temporal penalty** for persistently weak satellites
- **Static position stability** — CEP95 + static speed analysis
- **Weather attenuation offset** — adjust expected C/N0 for rain/cloud conditions
- **Automated root-cause diagnosis** with 9 ordered rules and confidence levels
- **30-second window summaries** for trend monitoring
- **Structured logging** — raw bytes, NMEA events, window summaries, final report
- **Bilingual UI** — Vietnamese and English, runtime-switchable
- **Configurable** — all thresholds, weights, and paths persisted in JSON (`config.json`)
- **Portable** — single `.exe` with no external runtime dependencies beyond Qt 5 (with native Windows 7 64-bit support)

---

## Architecture

The application follows a **layered singleton pipeline** design:

```
Serial Port (Win32)
        |  lineRead / packetRead signals
        v
ProtocolDispatcher
        |  NMEA parsing (NmeaParser)
        |  UBX binary parsing (inline)
        |  snapshotUpdated signal
        v
TestController ----- RealtimeAnalyzer ----- WindowAnalyzer
        |                   |
        |           (accumulates statistics,
        |            event log, snapshot history)
        |
        v  (on test complete)
ScoringEngine ----- CnoScoreCalculator
        |
        v
DiagnosisEngine
        |
        v
LoggerManager  ----- raw.log / events.csv / windows.csv / summary.txt
        |
        v
UI (MainWindow -> DashboardTab, AnalysisTab, SettingsTab, AboutTab)
```

All major components are **Meyers singletons** (`static T inst; return inst;`) to simplify inter-component wiring. Signal/slot connections are established in constructors.

---

## Module Reference

### `src/model/GnssSnapshot.h`

Central data model — a flat, copyable **value object** passed through the pipeline.

| Struct | Purpose |
|--------|---------|
| `GnssSnapshot` | Top-level container (timestamp + all sub-structs) |
| `GnssFixState` | Position, fix type, DOP, accuracy, speed, heading |
| `SatelliteInfo` | Per-satellite: system, SV ID, C/N0, elevation, azimuth, usedInFix |
| `RfStatus` | Jamming state, antenna status, noise/ms |
| `SerialStatus` | Byte counters, message counters, error counters |
| `DeviceInfo` | IMEI, device type, firmware (from proprietary commands) |
| `GnssModuleInfo` | Vendor, module name, firmware/protocol version |
| `ScoreResult` | All 6 dimension scores + overall + `StabilityBreakdown` |
| `DiagnosisResult` | cause, confidence, evidence, action, result grade |
| `WindowSummary` | 30-second block averages: C/N0, SVs, HDOP, HACC, 3D fix ratio, RF warnings |

**Enums:** `FixType`, `GnssSystem`, `JammingState`, `AntennaStatus`

---

### `src/serial/SerialPortManager`

Win32-based serial port manager. Uses `CreateFile` / `ReadFile` / `WriteFile` with a polled `QTimer` (no threads).

| Method | Description |
|--------|-------------|
| `availablePorts()` | Enumerates COM1–COM99 by attempting `CreateFile` |
| `connectPort(config)` | Opens port with DCB settings; starts 50 ms poll timer |
| `disconnectPort()` | Closes handle; stops timer |
| `writeCommand(cmd)` | Sends NMEA string as UTF-8 bytes + `\r\n` |
| `writeBinaryCommand(data)` | Sends raw byte array (for UBX frames) |
| `statistics()` | Returns `SerialStatus` with byte/error counts |

**Signals:**
- `lineRead(QString)` — emitted for each complete text line
- `packetRead(QByteArray)` — emitted for UBX binary frames
- `connectionStatusChanged(bool, bool)` — connected/disconnected
- `rawBytesLogged(QByteArray, bool)` — for raw terminal display

The RX buffer processes data in two modes: **text line mode** (`\n`-terminated) and **UBX packet mode** (`0xB5 0x62` sync word detection).

---

### `src/protocol/ProtocolDispatcher`

Bridges serial data to `GnssSnapshot` updates.

| Method | Description |
|--------|-------------|
| `processRawLine(line)` | Slot: receives text line, verifies NMEA checksum, dispatches to `NmeaParser` |
| `processRawPacket(packet)` | Slot: receives UBX binary packet, verifies UBX checksum, parses inline |
| `verifyChecksum(sentence)` | XOR checksum verification for NMEA sentences |
| `verifyUbxChecksum(packet)` | Fletcher-8 CK_A / CK_B checksum for UBX frames |
| `currentSnapshot()` | Returns the in-progress `GnssSnapshot` |
| `clearSnapshot()` | Resets snapshot to defaults |

**UBX messages handled:**
- `0x0A 0x04` (MON-VER) — firmware version, module name, protocol version
- `0x0A 0x38` (MON-RF) — antenna status, antenna power, noise/ms, jamming indicator

After every processed message, emits `snapshotUpdated(GnssSnapshot)`.

A noise-tolerant heuristic detects multi-packet device lines (containing `#` + `GS`/`HT`/`SHT` markers) and splits them before parsing.

---

### `src/protocol/nmea/NmeaParser`

Stateless parser (except for GSV cycle tracking).

| Method | Sentence(s) parsed | Key fields extracted |
|--------|--------------------|---------------------|
| `parseGGA` | GGA | lat, lon, alt, svsUsed, hdop, fixType, timestamp |
| `parseRMC` | RMC | lat, lon, speed, heading, fixValid, timestamp |
| `parseGSA` | GSA, GNGSA | fixType (2D/3D), pdop, hdop, vdop, svIds used |
| `parseGSV` | GPGSV, GLGSV, GAGSV, GBGSV | per-satellite C/N0, elevation, azimuth |
| `parsePQTMEPE` | PQTMEPE | horizontal/vertical accuracy estimate |
| `parsePQTMJamming` | PQTMJAM | jamming state |
| `parsePQTMAntenna` | PQTMANT | antenna status (Normal/Open/Short) |

**GSV cycle state** is maintained per talker ID to detect complete satellite list updates and avoid stale data.

---

### `src/analysis/RealtimeAnalyzer`

Accumulates statistics across all snapshots received during a test session.

| Metric | Method |
|--------|--------|
| Average C/N0 | `averageCno()` |
| Average SVs used/visible | `averageSvsUsed()`, `averageSvsVisible()` |
| Average HDOP / HACC | `averageHdop()`, `averageHacc()` |
| 3D fix ratio | `fix3dRatio()` |
| Fix loss count | `fixLossCount()` |
| Longest outage | `longestOutageSeconds()` |
| CEP95 (2D position scatter) | `calculateCEP95()` |
| Static speed (avg / max) | `averageStaticSpeed()`, `maxStaticSpeed()` |
| RF / antenna event counts | `rfWarningCount()`, `rfCriticalCount()`, `antennaOpenCount()`, `antennaShortCount()` |
| C/N0 score (per epoch) | `averageCnoScore()`, `averageCnoScoreResult()` |
| Snapshot history | `snapshotHistory()` — full list for post-analysis |
| Event log | `eventLogs()` — typed events (fix loss, jamming, antenna fault, etc.) |

---

### `src/analysis/WindowAnalyzer`

Divides the test session into **30-second windows** (configurable via `windowSeconds`).

| Method | Description |
|--------|-------------|
| `addSnapshotSample(snapshot)` | Buffers snapshot for current window |
| `computeWindowBlock(index, start, end)` | Computes and emits `WindowSummary` for the current block |
| `windowLogs()` | All accumulated `WindowSummary` records |

Each `WindowSummary` contains average C/N0, average SVs used/visible, average HDOP, average HACC, 3D fix ratio, RF warning count, and a composite window score.

---

### `src/scoring/ScoringEngine`

Computes the final `ScoreResult` after test completion. All scores are in the range **[10, 100]**.

| Dimension | Weight (default) | Key inputs |
|-----------|-----------------|-----------|
| Signal | 25% | Average C/N0 score (CnoScoreCalculator) + Elevation-C/N0 score |
| Accuracy | 25% | Average HACC vs thresholds, average HDOP |
| Fix | 20% | 3D fix ratio, fix loss count, longest outage |
| Stability | 15% | CEP95 vs profile, average/max static speed |
| RF | 10% | Jamming events, antenna fault events |
| Serial | 5% | Checksum error rate, framing/parity/overrun errors |

**RF scoring is disabled** when `gnssProfile = nmea_only` or when auto-detection finds no known vendor. Remaining weights are normalized to sum to 1.0.

**Overall score** = weighted sum of all active dimensions, clamped to [10, 100].

---

### `src/scoring/CnoScoreCalculator`

Per-epoch C/N0 quality score with three components:

| Component | Weight | Description |
|-----------|--------|-------------|
| Core score | 65% | Piecewise-linear scoring of top-4 C/N0 values |
| Availability score | 35% | Count of "usable" satellites (C/N0 >= 30 dBHz) vs target profile |
| Temporal penalty | subtracted | Penalty for satellites persistently weak (< 20 dBHz) for >= 3 consecutive epochs |

**Piecewise C/N0 to score mapping (default):**

| C/N0 (dBHz) | Score |
|-------------|-------|
| <= 20 | 0 |
| 28 | 50 |
| 33 | 70 |
| 36 | 85 |
| >= 40 | 100 |

**Availability target profiles:**

| Profile | Target satellite count |
|---------|----------------------|
| `single_gnss` | 5 |
| `multi_gnss_field` | 7 |
| `multi_gnss_open_sky_qc` | 10 |
| `multi_gnss_strict_lab` | 12 |

---

### `src/scoring/ScoringEngine::calculateElevationCnoScore`

Secondary signal score component based on **median C/N0 per elevation bin** compared to expected values for the active profile.

Residual formula: `residual = medianCno - expectedCno`

| Residual (dB) | Score |
|---------------|-------|
| >= 0 | 100 |
| -3 | 85 |
| -6 | 60 |
| -10 | 30 |
| < -10 | max(0, 30 + residual x 3) |

**Elevation bins (open_sky_qc profile):**

| Elevation | Expected C/N0 | Used for QC |
|-----------|--------------|------------|
| 0-10 deg | 25 dBHz | No |
| 10-20 deg | 30 dBHz | No |
| 20-40 deg | 36 dBHz | Yes |
| 40-60 deg | 41 dBHz | Yes |
| 60-90 deg | 45 dBHz | Yes |

Weather attenuation offset (cloud/rain) is subtracted from expected C/N0 before comparison.

---

### `src/diagnosis/DiagnosisEngine`

Rule-based diagnosis applied once after test completion. Rules are evaluated in priority order:

| Priority | Rule | Trigger condition |
|----------|------|------------------|
| 1 | DATA_QUALITY_INVALID | Serial score < 80 |
| 2 | RF_INTERFERENCE_OR_JAMMING | RF score < 70 or any jamming events |
| 3 | HIGH_ELEVATION_SIGNAL_WEAK | Median high-elev C/N0 < (expected - 5 dB) |
| 4 | HIGH_ELEVATION_BELOW_QC | Median high-elev C/N0 < expected |
| 5 | SYSTEM_RF_PATH_WEAK | Avg C/N0 < 33 and signal score < 70 |
| 6 | LOW_ELEVATION_MULTIPATH | Stability < 75, high-elev C/N0 >= 40, large CEP95 |
| 7 | POOR_SATELLITE_GEOMETRY | Accuracy < 70, avg HDOP > 2.5 |
| 8 | STATIC_STABILITY_UNKNOWN | Stability < 75 (no specific cause found) |
| 9 | PASS | None of the above triggered |

**Result grades:**

| Overall score | Grade |
|---------------|-------|
| >= 90 | EXCELLENT |
| >= 80 | GOOD |
| >= 70 | FAIR |
| >= 50 | POOR |
| < 50 | FAIL |

#### Fuzzy Logic Diagnosis Engine (`FuzzyEngine`)

In addition to the deterministic rules, a multi-variable fuzzy inference engine (`src/diagnosis/FuzzyEngine.h/.cpp`) evaluates components using membership functions defined in `fuzzy.json`:

- **Antenna Health**: Combines AGC deviation and CW jamming level to evaluate `Good`, `Suspect`, or `Fault`.
- **Position Quality**: Combines high-elevation C/N0 median values and HDOP to evaluate `Good`, `Medium`, or `Poor`.
- **External Interference**: Evaluates CW jamming and noise levels to detect `None`, `Moderate`, or `Severe` interference.
- **Module Health**: Evaluates if the receiver module is functional (`Good`, `Suspect`, or `Fault`) based on serial responses and NMEA telemetry streams.

**Jamming Gating**: If **External Interference** is evaluated as `Severe`, the Antenna Health and Position Quality assessments are set to `Indeterminate (masked by interference)` to avoid false positive diagnostic reports.

Fuzzy outputs are dynamically translated using the selected language (English or Vietnamese) and saved as structured fields inside the dynamic session summary JSON logs.

---

### `src/app/TestController`

Orchestrates the full test lifecycle.

**Test sequence:**

1. Check serial port connected; read settings
2. Reset `RealtimeAnalyzer` and `WindowAnalyzer`
3. Start `LoggerManager` (creates log files)
4. Send `READ01<DDMMYY>#` command — wait up to 5 seconds for device IMEI response
5. Send NMEA activation command (default: `$PCGPS#`)
6. If `auto` profile: send probe commands (`$PQTMVERNO`, `$PMTK605`, `$PAIR020`, `$PUBX,00`)
7. If u-blox detected: send UBX MON-VER (`0x0A 0x04`) + MON-RF (`0x0A 0x38`), poll MON-RF every 2 s
8. Tick 1-second timer; at each 30-second boundary compute window block
9. At test end: run `ScoringEngine` -> `DiagnosisEngine` -> write summary log -> emit `testFinished`

**States:** `Idle -> Running -> Completed / Aborted`

---

### `src/logging/LoggerManager`

Creates and writes four log files per test session in the configured directories.

| File type | Directory config key | Content |
|-----------|---------------------|---------|
| `raw_<IMEI>_<timestamp>.log` | `rawDir` | Hex + ASCII dump of all RX/TX bytes |
| `events_<IMEI>_<timestamp>.csv` | `eventsDir` | Timestamped event log (fix loss, jamming, etc.) |
| `windows_<IMEI>_<timestamp>.csv` | `windowsDir` | 30-second window summaries |
| `summary_<IMEI>_<timestamp>.txt` | `summaryDir` | Final scores, diagnosis, all key metrics |

---

### `src/config/ConfigManager`

Loads and saves `config.json` to `QCoreApplication::applicationDirPath()/config.json`. All settings are in `AppSettings` struct.

**Top-level settings:**

| Key | Type | Default | Description |
|-----|------|---------|-------------|
| `gnssProfile` | string | `auto` | `auto`, `ublox`, `quectel`, `nmea_only` |
| `testDurationSeconds` | int | 120 | Test duration in seconds |
| `windowSeconds` | int | 30 | Window block size in seconds |
| `staticPositionTest` | bool | true | Enable CEP95/static speed stability scoring |
| `nmeaActivationCommand` | string | `$PCGPS#` | Command sent to activate NMEA output |
| `language` | string | `EN` | UI language: `EN` or `VI` |
| `activeWeatherAttenuationDb` | double | -1.0 | Weather offset (dB); -1 = not selected |

---

### `src/config/TranslationManager`

Runtime bilingual support (Vietnamese / English). All user-visible strings in diagnosis results and UI labels are keyed through `TranslationManager::translate(key)`. Language switch triggers `languageChanged` signal, causing all UI panels to call `retranslateUi()`.

---

### `src/ui/` — User Interface

| Class | Description |
|-------|-------------|
| `MainWindow` | Top-level window; `QTabWidget` with 4 tabs; status bar with port/progress |
| `DashboardTab` | COM port controls, device info, live GNSS data, satellite signal chart, satellite table, skyplot, elevation table, raw terminal |
| `AnalysisTab` | Score gauges (overall circular gauge + 6 progress bars), diagnosis panel, window table, event table, log path/export buttons |
| `SettingsTab` | Serial settings, score weights, log paths, profile/duration/window, language, CNO scoring toggle |
| `AboutTab` | Application info |
| `SatelliteSignalChart` | Custom `QWidget`, paints C/N0 bar chart with color coding (green/yellow/red) |
| `OverallScoreGauge` | Custom `QWidget`, paints circular arc gauge for overall score |
| `SkyplotWidget` | Custom `QWidget`, paints polar sky plot of satellite positions |

---

## Data Flow

```
RS232 bytes
    | SerialPortManager::handlePollRead()
    | ReadFile() -> m_rxBuffer
    | extractBufferedPackets()
        | UBX frame detected? -> emit packetRead()
        | \n line detected?   -> emit lineRead()
    | ProtocolDispatcher::processRawLine() / processRawPacket()
        | verifyChecksum / verifyUbxChecksum
        | NmeaParser::parse() / inline UBX handler
        | GnssSnapshot updated
    | emit snapshotUpdated(GnssSnapshot)
        | TestController::handleSnapshotUpdated()
            | RealtimeAnalyzer::processSnapshot()
            | WindowAnalyzer::addSnapshotSample()
        | MainWindow::handleSnapshotUpdated()
            | DashboardTab::updateSnapshot()
    | [every 30 s] WindowAnalyzer::computeWindowBlock()
        | emit windowAdded(WindowSummary)
            | LoggerManager::handleWindowAdded()
            | AnalysisTab::handleWindowAdded()
    | [test complete] ScoringEngine::calculateFinalScores()
        | CnoScoreCalculator::calculate()
        | DiagnosisEngine::runDiagnosis()
        | LoggerManager::writeSummaryLog()
        | emit testFinished(ScoreResult, DiagnosisResult)
            | AnalysisTab::handleTestFinished()
```

---

## Scoring System

All 6 dimension scores are individually clamped to **[10, 100]** before weighting. The overall score is also clamped to **[10, 100]**.

Default weights (normalized if RF is disabled):

```
Signal    : 25%
Accuracy  : 25%
Fix       : 20%
Stability : 15%
RF        : 10%   (disabled if no proprietary RF data available)
Serial    : 5%
```

Score weights are user-configurable in Settings and auto-normalized by the engine.

---

## Supported GNSS Protocols

| Protocol | Source | Messages |
|----------|--------|----------|
| NMEA 0183 | All GNSS modules | GGA, RMC, GSA, GSV |
| PQTM (Quectel) | Quectel GNSS modules | PQTMEPE, PQTMJAM, PQTMANT, PQTMVERNO |
| UBX (u-blox) | u-blox NEO/MAX/ZED series | MON-VER (0x0A:0x04), MON-RF (0x0A:0x38) |
| GSHT device protocol | Proprietary device | READ01 command, IMEI/firmware info |

---

## Build Instructions

### Windows (MinGW)
**Prerequisites:**
- Windows 7/10/11 (x64)
- Qt 5.15.2 (Core + Widgets)
- CMake >= 3.24
- MinGW 8.1.0 (64-bit)

```bash
# Configure (Release) using MinGW 8.1.0
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="C:/Qt/5.15.2/mingw81_64" -DCMAKE_CXX_COMPILER="C:/Qt/Tools/mingw810_64/bin/g++.exe" -DCMAKE_C_COMPILER="C:/Qt/Tools/mingw810_64/bin/gcc.exe" -DCMAKE_MAKE_PROGRAM="C:/Qt/Tools/mingw810_64/bin/mingw32-make.exe"

# Build
cmake --build build --config Release

# Output binary
build/GNSS_RS232_Analyzer.exe
```

The CMake configuration copies `user_guide_vi.txt` and `user_guide_en.txt` to the build directory automatically.

### Linux (Debian / Ubuntu / Mint)
**Prerequisites:**
- Qt 6.5+ (qt6-base-dev, qt6-serialport-dev)
- CMake >= 3.24
- GCC/G++ supporting C++20

We provide an automated script [build_linux.sh](file:///d:/OneDrive%20-%20vlvnz/Mydata/GPS%20test%20-%20RS232/build_linux.sh) to compile and assemble the distribution folder:

```bash
# Make script executable
chmod +x build_linux.sh

# Run compilation
./build_linux.sh
```

The outputs will be compiled and organized into `dist_linux/`.

### AppImage Packaging (Linux)
To package the application as a standalone executable (`.AppImage`) for other Linux machines:
1. Download `linuxdeployqt`:
   ```bash
   wget https://github.com/probonopd/linuxdeployqt/releases/download/continuous/linuxdeployqt-continuous-x86_64.AppImage
   chmod +x linuxdeployqt-continuous-x86_64.AppImage
   sudo mv linuxdeployqt-continuous-x86_64.AppImage /usr/local/bin/linuxdeployqt
   ```
2. Build the distribution folder and package:
   ```bash
   # Re-generate desktop entry
   rm -f dist_linux/default.desktop
   ./build_linux.sh
   
   # Package AppImage
   linuxdeployqt dist_linux/GNSS_RS232_Analyzer -appimage -unsupported-allow-new-glibc -no-translations -qmake=/usr/bin/qmake6
   ```

---

## Usage Guide

1. **Connect** the GNSS device to a COM/TTY port
2. Select the port and baud rate (default 115200) in the Dashboard tab
3. Click **Connect**
4. Optionally click **Get Device Info** to pre-read the device IMEI
5. Configure the test profile (`auto` recommended) and duration (default 120 s)
6. Set the weather condition if applicable
7. Click **Start Test** — the application will:
   - Send device activation command
   - Probe for GNSS module type
   - Collect data for the configured duration
   - Automatically stop and display results
8. Review scores in the **Analysis** tab
9. Export results or open the log folder from the Analysis tab

---

## Logging & Configuration Output

All logs are saved under the configured directories. Log filenames include the device IMEI and a timestamp.

### Path Resolution & Portability (including AppImage)
* **Standard execution**: Relative paths (such as the default `logs/` directory and `config.json`) are resolved relative to the folder containing the application binary (`QCoreApplication::applicationDirPath()`).
* **AppImage execution (Linux)**: Because an AppImage mounts to a read-only filesystem under `/tmp/.mount_XXXXXX/`, relative files cannot be written there. The application automatically detects if it is running within an AppImage (via the `APPIMAGE` environment variable) and resolves relative log paths and the `config.json` file **directly in the directory containing the `.AppImage` file**. This allows true portability with zero configuration.

**Example log directory structure:**
```
logs/
+-- raw/
|   +-- raw_123456789012345_20260709_143000.log
+-- events/
|   +-- events_123456789012345_20260709_143000.csv
+-- windows/
|   +-- windows_123456789012345_20260709_143000.csv
+-- summary/
    +-- summary_123456789012345_20260709_143000.txt
```

---

## Project Structure

```
GNSS_RS232_Analyzer/
+-- CMakeLists.txt
+-- README.md
+-- config.json                        (generated at first run)
+-- user_guide_vi.txt
+-- user_guide_en.txt
+-- src/
    +-- main.cpp
    +-- model/
    |   +-- GnssSnapshot.h             (all data model structs & enums)
    +-- serial/
    |   +-- SerialPortManager.h/.cpp   (Win32 COM port I/O)
    +-- protocol/
    |   +-- ProtocolDispatcher.h/.cpp  (message routing & checksum)
    |   +-- nmea/
    |       +-- NmeaParser.h/.cpp      (NMEA 0183 sentence parser)
    +-- analysis/
    |   +-- RealtimeAnalyzer.h/.cpp    (stat accumulation, event log)
    |   +-- WindowAnalyzer.h/.cpp      (30-second window summaries)
    +-- scoring/
    |   +-- ScoringEngine.h/.cpp       (6-dimension scoring)
    |   +-- CnoScoreCalculator.h/.cpp  (per-epoch C/N0 score)
    +-- diagnosis/
    |   +-- DiagnosisEngine.h/.cpp     (9-rule root-cause diagnosis)
    +-- logging/
    |   +-- LoggerManager.h/.cpp       (file output: raw/events/windows/summary)
    +-- config/
    |   +-- ConfigManager.h/.cpp       (JSON config load/save)
    |   +-- TranslationManager.h/.cpp  (EN/VI i18n)
    +-- app/
    |   +-- TestController.h/.cpp      (test lifecycle orchestration)
    +-- ui/
        +-- MainWindow.h/.cpp
        +-- panels/
        |   +-- DashboardTab.h/.cpp    (serial controls, live data, signal chart)
        |   +-- AnalysisTab.h/.cpp     (score display, diagnosis, export)
        |   +-- SettingsTab.h/.cpp     (all configurable parameters)
        |   +-- AboutTab.h/.cpp
        +-- widgets/
            +-- SkyplotWidget.h/.cpp   (polar sky plot)
```

---

## Implementation Notes

- The application uses **no multi-threading** — all I/O is event-driven through Qt's event loop with a 50 ms poll timer.
- The serial port is accessed via **Win32 API directly** (not `QSerialPort`) for fine-grained control over DCB settings and error detection.
- All singletons are initialized lazily on first access; construction order is implicitly defined by the first component to call `instance()`.
- The scoring engine gracefully handles missing data: if no RF data is available, the RF weight is set to zero and the remaining weights are renormalized.
- CEP95 is computed from the 95th percentile radius of accumulated static position scatter, using the mean position as the reference point.
- The `StabilityBreakdown` struct in `ScoreResult` carries penalty explanations as translatable strings for display in the diagnosis report.
