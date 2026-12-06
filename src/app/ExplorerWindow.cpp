#include "app/ExplorerWindow.hpp"
#include "render/UniverseViewport.hpp"
#include "universe/BodyCatalog.hpp"
#include "astronomy/SolarGeometry.hpp"
#include <QComboBox>
#include <QDateTimeEdit>
#include <QDir>
#include <QCoreApplication>
#include <QFileInfo>
#include <QStandardPaths>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSaveFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPixmap>
namespace atlas {
ExplorerWindow::ExplorerWindow(const QString& earthPath,const QString& moonPath,const QString& mercuryPath,QWidget* parent):QMainWindow(parent){
 setWindowTitle(QStringLiteral("Celestial Atlas | Universe Explorer — development preview"));resize(1200,760);
 auto* page=new QWidget;auto* root=new QVBoxLayout(page);root->setContentsMargins(12,10,12,10);
 auto* top=new QHBoxLayout;auto* title=new QLabel(QStringLiteral("CELESTIAL ATLAS   /   UNIVERSE"));
 title->setStyleSheet(QStringLiteral("font-size:17px;font-weight:600;color:#e5eef9"));top->addWidget(title,1);
 auto* targets=new QComboBox;
 int index=0,earthIndex=0;
 for(const auto& body:universe::solarSystemCatalog()){
  if(body.id==1)targets->addItem(QStringLiteral("Mercury / 水星"),199);
  else targets->addItem(QString::fromUtf8(body.englishName.data(),int(body.englishName.size())),body.id);
  if(body.id==399)earthIndex=index;++index;
 }
 targets->setCurrentIndex(earthIndex);top->addWidget(targets);
 auto* overview=new QPushButton(QStringLiteral("Solar overview"));top->addWidget(overview);
 root->addLayout(top);
 view_=new UniverseViewport;root->addWidget(view_,1);
 auto* bottom=new QHBoxLayout;utc_=new QDateTimeEdit(QDateTime::currentDateTimeUtc());
 utc_->setTimeSpec(Qt::UTC);utc_->setDisplayFormat(QStringLiteral("yyyy-MM-dd HH:mm:ss 'UTC'"));utc_->setCalendarPopup(true);
 bottom->addWidget(utc_);status_=new QLabel;status_->setWordWrap(true);bottom->addWidget(status_,1);root->addLayout(bottom);
 setCentralWidget(page);
 setStyleSheet(QStringLiteral("QMainWindow,QWidget{background:#101a28;color:#c8d8ec;} QComboBox,QDateTimeEdit,QPushButton{background:#1d2c3f;border:1px solid #3a4c63;padding:7px;} QPushButton:hover{background:#2b4059;}"));
 connect(targets,&QComboBox::currentIndexChanged,this,[this,targets](int i){view_->focus(targets->itemData(i).toInt());});
 connect(overview,&QPushButton::clicked,this,[this,targets]{targets->setCurrentIndex(0);view_->overview();});
 connect(utc_,&QDateTimeEdit::dateTimeChanged,this,[this]{refresh();});
 const auto override=qEnvironmentVariable("ATLAS_SPICE_KERNEL_DIR");
 QString path=override.isEmpty()?QDir(QCoreApplication::applicationDirPath()).filePath("kernels"):override;
 if(override.isEmpty()&&!QFileInfo::exists(QDir(path).filePath("de442s.bsp")))path=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/kernels";
 const QDir kernels(path);std::string error;
 ready_=spice_.loadKernels(kernels.filePath("naif0012.tls").toStdString(),kernels.filePath("de442s.bsp").toStdString(),error);
 if(ready_)spice_.loadMoonOrientation(kernels.filePath("moon_de440_250416.tf").toStdString(),kernels.filePath("moon_pa_de440_200625.bpc").toStdString(),error);
 if(ready_)planetPckReady_=spice_.loadPlanetConstants(kernels.filePath("pck00011.tpc").toStdString(),error);
 view_->setImages(QImage(earthPath),QImage(moonPath));view_->setMercuryImage(QImage(mercuryPath));refresh();
}
void ExplorerWindow::setUtc(const QDateTime& time){utc_->setDateTime(time.toUTC());refresh();}
void ExplorerWindow::focus(int id){view_->focus(id,false);}
void ExplorerWindow::refresh(){
 using namespace std::chrono;
 const auto t=system_clock::time_point(milliseconds(utc_->dateTime().toMSecsSinceEpoch()));
 std::string error;
 auto ids=universe::solarSystemTargetIds();ids.push_back(199);auto snapshot=spice_.sampleSnapshot(10,ids,t,error);
 std::optional<astro::LunarBodyFrame> lunar;
 astro::LunarBodyFrame frame;std::string frameError;
 if(snapshot&&spice_.sampleMoonBodyFrame(t,frame,frameError))lunar=frame;
 status_->setText(snapshot?(lunar?QStringLiteral("JPL DE442s · DE440 lunar frame · Earth GMST approximate"):
 QStringLiteral("JPL positions available · lunar attitude unavailable")):QStringLiteral("Ephemeris unavailable: ")+QString::fromStdString(error));
 std::array<double,9> mercury{};std::string mercuryError;
 const bool mercuryReady=snapshot&&planetPckReady_&&spice_.sampleBodyRotation("IAU_MERCURY",t,mercury,mercuryError);
 view_->setMercuryRotation(mercuryReady?std::optional{mercury}:std::nullopt);
 view_->setEpoch(std::move(snapshot),astro::solarGeometry(t).greenwichMeanSiderealDeg,std::move(lunar));
 if(!mercuryReady)status_->setText(status_->text()+QStringLiteral(" · Mercury PCK unavailable"));
}
bool ExplorerWindow::capture(const QString& path){
 if(!view_->isValid()||!view_->captureReady())return false;
 const auto pixels=view_->grabFramebuffer();
 if(pixels.isNull()||!pixels.save(path,"PNG"))return false;
 QJsonObject m{{"renderer","OpenGL 3.3 shared GPU sphere scene"},{"focus_naif_id",view_->focusId()},
 {"simulated_utc",utc_->dateTime().toUTC().toString(Qt::ISODate)},{"frame","Sun-centered geometric J2000"},
 {"earth_texture","NASA Blue Marble"},{"moon_texture","NASA LROC"},{"earth_attitude","approximate GMST"},
 {"planet_barycenters","markers only"},{"mercury_texture","USGS MESSENGER MDIS enhanced color, not natural color"},{"mercury_attitude","IAU_MERCURY / pck00011.tpc"},{"physical_scale",true}};
 QSaveFile out(path+".provenance.json");
 if(!out.open(QIODevice::WriteOnly))return false;
 auto data=QJsonDocument(m).toJson();return out.write(data)==data.size()&&out.commit();
}
}
