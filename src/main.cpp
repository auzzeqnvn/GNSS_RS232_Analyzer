#include <QApplication>
#include "ui/MainWindow.h"
#include "config/ConfigManager.h"

int main(int argc, char* argv[]) {
    // Enable High DPI scaling
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);

    QApplication app(argc, argv);
    app.setApplicationName("GNSS RS232 Quality Analyzer");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("VCS");

    // Load active configuration settings
    GnssAnalyzer::Config::ConfigManager::instance().loadConfig();

    // Show GUI
    GnssAnalyzer::Ui::MainWindow window;
    window.show();

    return app.exec();
}
