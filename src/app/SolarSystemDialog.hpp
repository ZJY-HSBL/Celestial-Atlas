#pragma once
#include "astronomy/SpiceEphemeris.hpp"
#include <QDialog>
class QLabel;
class QTableWidget;
class QComboBox;
namespace atlas {
class SolarSystemMap;
class SolarSystemDialog final: public QDialog {
public:
 explicit SolarSystemDialog(QWidget* parent=nullptr);
 void updateEpoch(const astro::SpiceEphemeris& provider,
                  std::chrono::system_clock::time_point utc);
private:
 SolarSystemMap* map_=nullptr;
 QLabel* status_=nullptr;
 QTableWidget* table_=nullptr;
 QComboBox* scale_=nullptr;
 std::optional<std::chrono::system_clock::time_point> lastEpoch_;
};
}
