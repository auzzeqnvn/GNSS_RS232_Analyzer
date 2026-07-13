# Changelog

All notable changes to the GNSS RS232 Quality Analyzer project are documented in this file.

## [1.1.0] - 2026-07-13

### Added
- **Delayed Test Startup**: The application now waits for at least 2 valid NMEA sentences to be received from the serial link before starting the 60-second test timer and logging, ensuring a clean and steady stream.
- **Detailed Events Log**: Events in the UI table and `events.csv` log files now include raw measured parameters for deeper diagnostics:
  - `FIX_LOST` shows lost fix mode and current satellite count.
  - `FIX_RECOVERED` shows recovered 2D/3D fix type, satellite count, and HDOP.
  - `RF_WARNING` / `RF_CRITICAL` show raw CW jamming percentages and background noise values.
- **Detailed RF Diagnosis**: The diagnostic engine now explicitly identifies the main cause of RF & Antenna score drops (e.g., Antenna Short Circuit, Antenna Open Circuit, Critical Jamming, or Jamming Warning) in both English and Vietnamese.
- **AGC Monitor Widget**: Added a dedicated AGC Monitor parameter displayed as a percentage (%).
- **Noise Level Rating Label**: Displays qualitative ratings next to raw noise metrics (e.g., Ideal, Very Clean, Normal, Increased, Poor) based on RF noise per millisecond.
- **Aesthetics & Layout**: Grid layout Row 5 now aligns the 3 RF widgets (CW Jamming Indicator, AGC Monitor, and Noise Level) horizontally using styled, rounded border panels. Row 6 displays RS232 Statistics.

### Fixed
- **Startup False Alarm**: Initialized lock transition tracking using the first valid sample state, resolving the false `FIX_LOST` warning at the start of a test run.
- **u-blox MON-RF Parser Offsets**: Corrected offset calculations for reading `noisePerMs`, `agcCnt`, and `jamInd` from `UBX-MON-RF` packets.

### Changed
- **CW Jamming Indicator**: Normalized the raw indicator to percentage (%).
- **Interactive Tooltip**: Added a tooltip to the Noise Level rating describing the RF noise scales in detail.
