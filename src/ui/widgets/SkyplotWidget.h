#ifndef SKYPLOT_WIDGET_H
#define SKYPLOT_WIDGET_H

#include <QWidget>
#include <QMap>
#include "model/GnssSnapshot.h"

namespace GnssAnalyzer::Ui {

class SkyplotWidget : public QWidget {
    Q_OBJECT
public:
    explicit SkyplotWidget(QWidget* parent = nullptr);
    void setSatellites(const QMap<int, Model::SatelliteInfo>& satellites);
    void clearSatellites();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QMap<int, Model::SatelliteInfo> m_satellites;
};

} // namespace GnssAnalyzer::Ui

#endif // SKYPLOT_WIDGET_H
