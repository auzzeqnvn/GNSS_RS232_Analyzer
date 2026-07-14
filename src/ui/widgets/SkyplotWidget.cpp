#include "ui/widgets/SkyplotWidget.h"
#include <QPainter>
#include <QtMath>

namespace GnssAnalyzer::Ui {

SkyplotWidget::SkyplotWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(220, 220);
}

void SkyplotWidget::setSatellites(const QMap<int, Model::SatelliteInfo>& satellites) {
    m_satellites = satellites;
    update();
}

void SkyplotWidget::clearSatellites() {
    m_satellites.clear();
    update();
}

void SkyplotWidget::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Dark background matching Dashboard theme
    painter.fillRect(rect(), QColor("#101524"));

    int size = qMin(width(), height()) - 30;
    if (size < 100) return;

    int centerX = width() / 2;
    int centerY = height() / 2;
    int radius = size / 2;

    // Draw polar grid rings (concentric circles)
    painter.setPen(QPen(QColor("#26354D"), 1, Qt::SolidLine));
    painter.setBrush(Qt::NoBrush);

    // Outer boundary (0 deg elevation)
    painter.drawEllipse(QPoint(centerX, centerY), radius, radius);

    // 30 deg elevation ring (Radius * 2/3)
    painter.drawEllipse(QPoint(centerX, centerY), radius * 2 / 3, radius * 2 / 3);

    // 60 deg elevation ring (Radius * 1/3)
    painter.drawEllipse(QPoint(centerX, centerY), radius / 3, radius / 3);

    // Draw Crosshairs (N-S, E-W axes)
    painter.setPen(QPen(QColor("#1F2937"), 1, Qt::DashLine));
    painter.drawLine(centerX - radius, centerY, centerX + radius, centerY);
    painter.drawLine(centerX, centerY - radius, centerX, centerY + radius);

    // Draw Labels for Cardinal Directions (N, S, E, W)
    painter.setPen(QColor("#9CA3AF"));
    QFont font = painter.font();
    font.setPointSize(8);
    font.setBold(true);
    painter.setFont(font);

    painter.drawText(centerX - 5, centerY - radius - 4, "N");
    painter.drawText(centerX - 5, centerY + radius + 12, "S");
    painter.drawText(centerX + radius + 4, centerY + 4, "E");
    painter.drawText(centerX - radius - 14, centerY + 4, "W");

    // Draw Elevation Labels (30, 60) along the vertical axis
    font.setBold(false);
    font.setPointSize(7);
    painter.setFont(font);
    painter.setPen(QColor("#4B5563"));
    painter.drawText(centerX + 3, centerY - (radius * 2 / 3) + 10, "30°");
    painter.drawText(centerX + 3, centerY - (radius / 3) + 10, "60°");

    if (m_satellites.isEmpty()) {
        font.setPointSize(9);
        painter.setFont(font);
        painter.setPen(QColor("#6B7280"));
        painter.drawText(rect(), Qt::AlignCenter, "No satellite data");
        return;
    }

    // Draw Satellites
    for (auto it = m_satellites.cbegin(); it != m_satellites.cend(); ++it) {
        const auto& sat = it.value();
        if (sat.cno <= 0.0) continue;

        // Polar coordinates conversion
        // R decreases linearly with elevation: R = 0 at elevation 90, R = radius at elevation 0
        double r = radius * (1.0 - (sat.elevation / 90.0));
        double azimuthRad = qDegreesToRadians(sat.azimuth);

        int satX = static_cast<int>(centerX + r * qSin(azimuthRad));
        int satY = static_cast<int>(centerY - r * qCos(azimuthRad));

        // Determine color
        QColor satColor;
        if (sat.usedInFix) {
            if (sat.cno >= 38.0) {
                satColor = QColor("#10B981"); // Green (Strong)
            } else if (sat.cno >= 28.0) {
                satColor = QColor("#F59E0B"); // Orange/Yellow (Normal)
            } else {
                satColor = QColor("#EF4444"); // Red (Weak)
            }
        } else {
            satColor = QColor("#6B7280"); // Gray (Unused)
        }

        // Draw dot
        painter.setBrush(satColor);
        if (sat.usedInFix) {
            painter.setPen(QPen(QColor("#FFFFFF"), 1.5)); // Solid white border for used in fix
        } else {
            painter.setPen(QPen(QColor("#4B5563"), 1, Qt::SolidLine)); // Solid dark gray border for unused
        }

        int dotRadius = 7;
        painter.drawEllipse(QPoint(satX, satY), dotRadius, dotRadius);

        // Draw text label: SV ID (e.g., G12, R5, E3)
        if (sat.usedInFix) {
            painter.setPen(QColor("#F3F4F6")); // Bright white for used
        } else {
            painter.setPen(QColor("#9CA3AF")); // Dimmer gray for unused
        }
        font.setPointSize(7);
        font.setBold(true);
        painter.setFont(font);
        
        QString sysPrefix = sat.system == Model::GnssSystem::GPS ? "G"
                          : sat.system == Model::GnssSystem::GLONASS ? "R"
                          : sat.system == Model::GnssSystem::Galileo ? "E" : "B";
        QString label = QString("%1%2").arg(sysPrefix).arg(sat.svId);

        // Offset text slightly so it doesn't overlap the dot
        painter.drawText(satX + 8, satY + 4, label);
    }
}

} // namespace GnssAnalyzer::Ui
