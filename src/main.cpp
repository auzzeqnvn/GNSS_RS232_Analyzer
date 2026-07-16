#include <QApplication>
#include "ui/MainWindow.h"
#include "config/ConfigManager.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("GNSS RS232 Quality Analyzer");
    app.setApplicationVersion("1.2.0");
    app.setOrganizationName("VCS");

    // Load active configuration settings
    GnssAnalyzer::Config::ConfigManager::instance().loadConfig();

    // Show GUI
    GnssAnalyzer::Ui::MainWindow window;
    window.show();

    return app.exec();
}
