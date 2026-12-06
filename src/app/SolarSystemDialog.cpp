#include "app/SolarSystemDialog.hpp"
#include "universe/BodyCatalog.hpp"
#include "universe/OrbitCamera.hpp"
#include "universe/EphemerisTrails.hpp"
#include <QMouseEvent>
#include <QWheelEvent>
#include <QPushButton>
#include <QPixmap>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <functional>
#include <QComboBox>
#include <QDateTime>
#include <QHeaderView>
#include <QLabel>
#include <QPainter>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <algorithm>
#include <cmath>
#include <utility>
namespace atlas {
namespace {
constexpr double auKm=149597870.7;
QString name(const universe::CelestialBody& body){
 return QString::fromUtf8(body.chineseName.data(),int(body.chineseName.size()));
}
QString english(const universe::CelestialBody& body){
 return QString::fromUtf8(body.englishName.data(),int(body.englishName.size()));
}
}
class SolarSystemMap final:public QWidget{
public:
 explicit SolarSystemMap(QWidget* parent=nullptr):QWidget(parent){setMinimumSize(420,320);}
 void setSnapshot(std::optional<universe::UniverseSnapshot> s){snapshot_=std::move(s);if(!snapshot_)trails_.reset();update();}
 void setTrails(std::optional<universe::EphemerisTrails> s){trails_=std::move(s);update();}
 bool ready()const{return snapshot_.has_value();}
 bool hasTrails()const{return trails_.has_value();}
 void setScale(double half){focusId_=universe::sunId;camera_.distanceAu=half*2.8;update();}
 void focus(int id){
  if(!universe::findBody(id))return;
  focusId_=id;camera_.distanceAu=id==10?98.0:id==301||id==399?0.014:0.8;update();
 }
 std::function<void(int)> picked;
protected:
 void mousePressEvent(QMouseEvent* e)override{
  if(e->button()==Qt::LeftButton){last_=press_=e->position();dragged_=false;}
 }
 void mouseMoveEvent(QMouseEvent* e)override{
  if(!(e->buttons()&Qt::LeftButton))return;
  auto d=e->position()-last_;
  if((e->position()-press_).manhattanLength()>3)dragged_=true;
  if(dragged_){camera_.rotate(-d.x()*0.35,d.y()*0.35);update();}
  last_=e->position();
 }
 void mouseReleaseEvent(QMouseEvent* e)override{
  if(e->button()!=Qt::LeftButton||dragged_)return;
  double best=14;int id=-1;
  for(const auto& item:visible_){
   auto d=item.second-e->position();double dist=std::hypot(d.x(),d.y());
   if(dist<best){best=dist;id=item.first;}
  }
  if(id!=-1){focus(id);if(picked)picked(id);}
 }
 void wheelEvent(QWheelEvent* e)override{camera_.zoom(e->angleDelta().y()/120.0);update();e->accept();}
 void paintEvent(QPaintEvent*)override{
  QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
  p.fillRect(rect(),QColor("#08111d"));visible_.clear();
  p.setPen(QColor("#b9cce0"));
  p.drawText(QRect(10,5,width()-20,30),Qt::AlignLeft|Qt::AlignVCenter,
   QStringLiteral("J2000 3D · 相机距焦点 %1 AU").arg(camera_.distanceAu,0,'g',4));
  if(!snapshot_){p.drawText(rect(),Qt::AlignCenter,QStringLiteral("真实星历不可用 / No ephemeris"));return;}
  camera_.focusKm=snapshot_->positionKm(focusId_);
  const double pixels=std::min(width(),height())*0.47;
  const QPointF center(width()*0.5,height()*0.5);
  const QRectF clip(6,36,width()-12,height()-76);
  auto project=[&](const astro::Vec3& v)->std::optional<QPointF>{
   auto pp=camera_.project(v);
   if(!pp||std::abs(pp->x)>100||std::abs(pp->y)>100)return std::nullopt;
   return QPointF(center.x()+pp->x*pixels,center.y()-pp->y*pixels);
  };
  p.save();p.setClipRect(clip);
  if(trails_){
   p.setPen(QPen(QColor("#4d7895"),1.2));
   for(const auto& trail:trails_->bodies){
    std::optional<QPointF> previous;
    for(const auto& v:trail.positionsKm){auto pt=project(v);if(previous&&pt)p.drawLine(*previous,*pt);previous=pt;}
   }
  }
  struct Marker{int id;QPointF point;double depth;};std::vector<Marker> markers;
  for(const auto& body:universe::solarSystemCatalog()){
   if(body.id==301&&focusId_!=301&&focusId_!=399&&camera_.distanceAu>0.03)continue;
   const auto& v=snapshot_->positionKm(body.id);auto pt=project(v);auto pp=camera_.project(v);
   if(pt&&pp&&clip.contains(*pt))markers.push_back({body.id,*pt,pp->depthAu});
  }
  std::sort(markers.begin(),markers.end(),[](const auto& a,const auto& b){return a.depth>b.depth;});
  for(const auto& m:markers){
   const bool selected=m.id==focusId_;
   const QColor color=m.id==10?QColor("#ffd277"):m.id==399?QColor("#7ae3ba"):QColor("#86c7f2");
   p.setPen(Qt::NoPen);p.setBrush(color);p.drawEllipse(m.point,selected?6.0:4.0,selected?6.0:4.0);
   if(selected){p.setPen(QPen(color,1));p.setBrush(Qt::NoBrush);p.drawEllipse(m.point,10.0,10.0);}
   p.setPen(color);p.drawText(m.point+QPointF(9,-7),name(*universe::findBody(m.id)));
   visible_.emplace_back(m.id,m.point);
  }
  p.restore();p.setPen(QColor("#aabbd0"));
  p.drawText(QRect(10,height()-38,width()-20,34),Qt::AlignLeft|Qt::AlignVCenter|Qt::TextWordWrap,
   QStringLiteral("拖动旋转 · 滚轮缩放 · 点击聚焦 · 符号大小非物理比例"));
 }
private:
 std::optional<universe::UniverseSnapshot> snapshot_;
 std::optional<universe::EphemerisTrails> trails_;
 universe::OrbitCamera camera_;
 int focusId_=10;QPointF last_,press_;bool dragged_=false;
 std::vector<std::pair<int,QPointF>> visible_;
};
SolarSystemDialog::SolarSystemDialog(QWidget* parent):QDialog(parent){
 setWindowTitle(QStringLiteral("Celestial Atlas — 太阳系星历导航"));
 resize(1160,680);
 auto* root=new QVBoxLayout(this);
 auto* header=new QHBoxLayout;
 status_=new QLabel(QStringLiteral("等待星历 / Waiting for ephemeris"),this);
 status_->setWordWrap(true);header->addWidget(status_,1);
 scale_=new QComboBox(this);
 scale_->addItem(QStringLiteral("全太阳系 ±35 AU"),35.0);
 scale_->addItem(QStringLiteral("内太阳系 ±2 AU"),2.0);
 header->addWidget(scale_);
 auto* trailsButton=new QPushButton(QStringLiteral("采样过去365天轨迹"),this);
 header->addWidget(trailsButton);root->addLayout(header);
 trailStatus_=new QLabel(QStringLiteral("轨迹未采样；点击按钮生成固定时段历史路径"),this);
 trailStatus_->setWordWrap(true);root->addWidget(trailStatus_);
 connect(trailsButton,&QPushButton::clicked,this,[this]{loadTrails();});
 auto* content=new QHBoxLayout;
 map_=new SolarSystemMap(this);content->addWidget(map_,1);
 table_=new QTableWidget(int(universe::solarSystemCatalog().size()),4,this);
 table_->setHorizontalHeaderLabels({QStringLiteral("天体 / NAIF ID"),QStringLiteral("X (AU)"),QStringLiteral("Y (AU)"),QStringLiteral("Z (AU)")});
 table_->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Stretch);
 for(int c=1;c<4;++c)table_->horizontalHeader()->setSectionResizeMode(c,QHeaderView::ResizeToContents);
 table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
 table_->setSelectionBehavior(QAbstractItemView::SelectRows);
 table_->setMinimumWidth(410);
 int row=0;
 for(const auto& b:universe::solarSystemCatalog()){
  auto* item=new QTableWidgetItem(name(b)+QStringLiteral(" (%1)").arg(b.id));
  item->setToolTip(english(b));table_->setItem(row,0,item);
  for(int c=1;c<4;++c)table_->setItem(row,c,new QTableWidgetItem(QStringLiteral("—")));
  ++row;
 }
 content->addWidget(table_);root->addLayout(content,1);
 auto* disclosure=new QLabel(QStringLiteral("JPL DE442s / CSPICE · 太阳中心原点 · 几何 J2000 · 无光行时修正。行星系统质心不是行星中心；本视图为三维坐标透视导航，不是行星表面渲染。"),this);
 disclosure->setWordWrap(true);root->addWidget(disclosure);
 connect(scale_,&QComboBox::currentIndexChanged,this,[this](int i){map_->setScale(scale_->itemData(i).toDouble());});
 connect(table_,&QTableWidget::cellClicked,this,[this](int row,int){map_->focus(universe::solarSystemCatalog()[row].id);});
 map_->picked=[this](int id){
  int row=0;for(const auto& b:universe::solarSystemCatalog()){if(b.id==id){table_->selectRow(row);break;}++row;}
 };
}
void SolarSystemDialog::updateEpoch(const astro::SpiceEphemeris& provider,
 std::chrono::system_clock::time_point utc){
 using namespace std::chrono;
 provider_=&provider;
 const auto epoch= floor<seconds>(utc);
 if(lastEpoch_&&*lastEpoch_==epoch)return;
 lastEpoch_=epoch;
 const auto ids=universe::solarSystemTargetIds();
 std::string error;
 auto snapshot=provider.sampleSnapshot(universe::sunId,ids,epoch,error);
 const auto date=QDateTime::fromMSecsSinceEpoch(duration_cast<milliseconds>(epoch.time_since_epoch()).count(),Qt::UTC);
 status_->setText(date.toString(Qt::ISODate)+(snapshot?
   QStringLiteral(" · JPL DE442s / 真实星历"):
   QStringLiteral(" · 数据不可用：")+QString::fromStdString(error)));
 int row=0;
 for(const auto& body:universe::solarSystemCatalog()){
  for(int c=0;c<3;++c)table_->item(row,c+1)->setText(snapshot?
   QString::number(snapshot->positionKm(body.id)[c]/auKm,'f',6):QStringLiteral("—"));
  ++row;
 }
 if(!snapshot)trailStatus_->setText(QStringLiteral("当前星历不可用；历史轨迹已清除"));
 map_->setSnapshot(std::move(snapshot));
}
bool SolarSystemDialog::loadTrails(){
 if(!provider_||!lastEpoch_||!map_->ready())return false;
 auto ids=universe::solarSystemTargetIds();
 ids.erase(std::remove(ids.begin(),ids.end(),universe::moonId),ids.end());
 std::string error;
 auto trails=universe::sampleTrails(*provider_,*lastEpoch_,ids,365,128,error);
 if(!trails){map_->setTrails(std::nullopt);trailStatus_->setText(QStringLiteral("轨迹不可用：")+QString::fromStdString(error));return false;}
 using namespace std::chrono;
 auto iso=[](system_clock::time_point t){return QDateTime::fromMSecsSinceEpoch(duration_cast<milliseconds>(t.time_since_epoch()).count(),Qt::UTC).toString(Qt::ISODate);};
 trailStatus_->setText(QStringLiteral("历史轨迹：%1 至 %2 · 129 个真实星历采样点/天体 · 非闭合轨道").arg(iso(trails->startUtc),iso(trails->endUtc)));
 map_->setTrails(std::move(trails));return true;
}
bool SolarSystemDialog::capture(const QString& path){
 if(!map_->ready()||!map_->hasTrails()||!lastEpoch_)return false;
 const auto shot=grab();
 if(shot.isNull()||!shot.save(path,"PNG"))return false;
 using namespace std::chrono;
 const auto utc=QDateTime::fromMSecsSinceEpoch(duration_cast<milliseconds>(lastEpoch_->time_since_epoch()).count(),Qt::UTC).toString(Qt::ISODate);
 QJsonObject metadata{{"application",QStringLiteral("Celestial Atlas " ATLAS_VERSION)},
 {"simulated_utc",utc},{"source","JPL DE442s / NAIF CSPICE"},{"frame","Sun-centered geometric J2000"},
 {"trail_samples_per_body",129},{"trail_days",365},{"renderer","Qt painter perspective projected 3D markers, not planet surfaces"},
 {"marker_sizes","not physical scale"}};
 QSaveFile file(path+QStringLiteral(".provenance.json"));
 if(!file.open(QIODevice::WriteOnly))return false;
 auto data=QJsonDocument(metadata).toJson();
 if(file.write(data)!=data.size())return false;
 return file.commit();
}
}
