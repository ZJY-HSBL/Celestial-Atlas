#include "app/SolarSystemDialog.hpp"
#include "universe/BodyCatalog.hpp"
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
class SolarSystemMap final:public QWidget {
public:
 explicit SolarSystemMap(QWidget* parent=nullptr):QWidget(parent){setMinimumSize(420,320);}
 void setSnapshot(std::optional<universe::UniverseSnapshot> snapshot){snapshot_=std::move(snapshot);update();}
 void setScale(double halfWidthAu){halfWidthAu_=halfWidthAu;update();}
protected:
 void paintEvent(QPaintEvent*) override {
  QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
  p.fillRect(rect(),QColor("#08111d"));
  const double r=std::max(1.0,double(std::min(width(),height()))*0.40);
  const QPointF center(width()*0.5,height()*0.50);
  p.setPen(QColor("#34465d"));
  p.drawLine(QPointF(center.x()-r,center.y()),QPointF(center.x()+r,center.y()));
  p.drawLine(QPointF(center.x(),center.y()-r),QPointF(center.x(),center.y()+r));
  p.setPen(QColor("#aabbd0"));
  p.drawText(QRect(10,8,width()-20,30),Qt::AlignLeft|Qt::AlignVCenter,
    QStringLiteral("J2000 XY 投影 / 非黄道面 · ±%1 AU").arg(halfWidthAu_));
  p.drawText(QPointF(center.x()+r+3,center.y()),QStringLiteral("+X"));
  p.drawText(QPointF(center.x()+3,center.y()-r-5),QStringLiteral("+Y"));
  if(!snapshot_){p.drawText(rect(),Qt::AlignCenter,QStringLiteral("真实星历不可用 / No ephemeris"));return;}
  const double pxPerKm=r/(halfWidthAu_*auKm);
  for(const auto& body:universe::solarSystemCatalog()){
   // At this scale the Moon is indistinguishable from Earth; table retains both positions.
   if(body.id==universe::moonId)continue;
   const auto& v=snapshot_->positionKm(body.id);
   if(std::abs(v[0])*pxPerKm>r||std::abs(v[1])*pxPerKm>r)continue;
   const QPointF pt(center.x()+v[0]*pxPerKm,center.y()-v[1]*pxPerKm);
   const QColor color=body.id==universe::sunId?QColor("#ffd277"):QColor("#86c7f2");
   p.setPen(Qt::NoPen);p.setBrush(color);p.drawEllipse(pt,body.id==universe::sunId?5.0:3.5,body.id==universe::sunId?5.0:3.5);
   p.setPen(color);p.drawText(pt+QPointF(7,-5),name(body));
  }
  p.setPen(QColor("#aabbd0"));
  p.drawText(QRect(10,height()-38,width()-20,30),Qt::AlignLeft|Qt::AlignVCenter,
   QStringLiteral("符号大小非物理比例；月球仅列于表中；未绘制轨道"));
 }
private:
 std::optional<universe::UniverseSnapshot> snapshot_;
 double halfWidthAu_=35;
};
SolarSystemDialog::SolarSystemDialog(QWidget* parent):QDialog(parent){
 setWindowTitle(QStringLiteral("Celestial Atlas — 太阳系星历导航"));
 resize(1050,620);
 auto* root=new QVBoxLayout(this);
 auto* header=new QHBoxLayout;
 status_=new QLabel(QStringLiteral("等待星历 / Waiting for ephemeris"),this);
 status_->setWordWrap(true);header->addWidget(status_,1);
 scale_=new QComboBox(this);
 scale_->addItem(QStringLiteral("全太阳系 ±35 AU"),35.0);
 scale_->addItem(QStringLiteral("内太阳系 ±2 AU"),2.0);
 header->addWidget(scale_);root->addLayout(header);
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
 auto* disclosure=new QLabel(QStringLiteral("JPL DE442s / CSPICE · 太阳中心原点 · 几何 J2000 · 无光行时修正。行星系统质心不是行星中心；本视图是二维位置导航，不是三维行星表面渲染。"),this);
 disclosure->setWordWrap(true);root->addWidget(disclosure);
 connect(scale_,&QComboBox::currentIndexChanged,this,[this](int i){map_->setScale(scale_->itemData(i).toDouble());});
}
void SolarSystemDialog::updateEpoch(const astro::SpiceEphemeris& provider,
 std::chrono::system_clock::time_point utc){
 using namespace std::chrono;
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
 map_->setSnapshot(std::move(snapshot));
}
}
