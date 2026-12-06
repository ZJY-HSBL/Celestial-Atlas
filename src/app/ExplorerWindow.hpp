#pragma once
#include "astronomy/SpiceEphemeris.hpp"
#include <QMainWindow>
#include <QDateTime>
#include <QImage>
class QLabel;
class QDateTimeEdit;
namespace atlas {
class UniverseViewport;
class ExplorerWindow final:public QMainWindow {
public:
 explicit ExplorerWindow(const QString& earthPath,const QString& moonPath,const QString& mercuryPath,QWidget* parent=nullptr);
 void setUtc(const QDateTime&);
 void focus(int id);
 bool capture(const QString& path);
private:
 void refresh();
 astro::SpiceEphemeris spice_;
 UniverseViewport* view_=nullptr;
 QLabel* status_=nullptr;
 QDateTimeEdit* utc_=nullptr;
 bool ready_=false;
 bool planetPckReady_=false;
};
}
