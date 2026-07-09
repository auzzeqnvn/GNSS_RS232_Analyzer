cmake_minimum_required(VERSION 3.24)

project(GNSS_RS232_Analyzer
    VERSION 1.0.0
    DESCRIPTION "Desktop C++/Qt 6 application for GNSS RS232 quality analysis in manufacturing testing"
    LANGUAGES CXX
)

# Force C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable Qt auto compilers
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find Qt 6 libraries
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Widgets
)

# Standard setup helper for resources/assets
qt_standard_project_setup()

# Define project include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

# Collect all project source and header files
set(SOURCES
    src/main.cpp
    
    src/ui/MainWindow.cpp
    src/ui/panels/DashboardTab.cpp
    src/ui/panels/AnalysisTab.cpp
    src/ui/panels/SettingsTab.cpp
    src/ui/panels/AboutTab.cpp
    src/ui/widgets/SkyplotWidget.cpp
    
    src/serial/SerialPortManager.cpp
    src/protocol/ProtocolDispatcher.cpp
    src/protocol/nmea/NmeaParser.cpp
    
    src/analysis/RealtimeAnalyzer.cpp
    src/analysis/WindowAnalyzer.cpp
    src/scoring/ScoringEngine.cpp
    src/scoring/CnoScoreCalculator.cpp
    src/diagnosis/DiagnosisEngine.cpp
    src/logging/LoggerManager.cpp
    src/config/ConfigManager.cpp
    src/config/TranslationManager.cpp
    src/app/TestController.cpp
)

set(HEADERS
    src/ui/MainWindow.h
    src/ui/panels/DashboardTab.h
    src/ui/panels/AnalysisTab.h
    src/ui/panels/SettingsTab.h
    src/ui/panels/AboutTab.h
    src/ui/widgets/SkyplotWidget.h
    
    src/model/GnssSnapshot.h
    src/serial/SerialPortManager.h
    
    src/protocol/ProtocolDispatcher.h
    src/protocol/nmea/NmeaParser.h
    
    src/analysis/RealtimeAnalyzer.h
    src/analysis/WindowAnalyzer.h
    src/scoring/ScoringEngine.h
    src/scoring/CnoScoreCalculator.h
    src/diagnosis/DiagnosisEngine.h
    src/logging/LoggerManager.h
    src/config/ConfigManager.h
    src/config/TranslationManager.h
    src/app/TestController.h
)

# Declare executable target
add_executable(GNSS_RS232_Analyzer WIN32
    ${SOURCES}
    ${HEADERS}
)

# Link libraries
target_link_libraries(GNSS_RS232_Analyzer PRIVATE
    Qt6::Core
    Qt6::Widgets
)

# Enable compiler warnings
if(MSVC)
    target_compile_options(GNSS_RS232_Analyzer PRIVATE /W4 /WX-)
else()
    target_compile_options(GNSS_RS232_Analyzer PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy user guide files to build directory
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/user_guide_vi.txt DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/user_guide_en.txt DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
