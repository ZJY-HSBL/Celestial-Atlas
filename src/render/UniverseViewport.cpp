#include "render/UniverseViewport.hpp"
#include "universe/BodyCatalog.hpp"
#include <QMouseEvent>
#include <QWheelEvent>
#include <QPainter>
#include <QOpenGLContext>
#include <QVector3D>
#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>
#include <cstddef>
namespace atlas {
namespace {
constexpr double earthRadius=6371, moonRadius=1737.4, sunRadius=695700;
constexpr double au=149597870.7;
double radius(int id){return id==399?earthRadius:id==301?moonRadius:id==10?sunRadius:id==199?2439.4:0;}
QString bodyName(int id){
 if(id==199)return QStringLiteral("Mercury");
 const auto* b=universe::findBody(id);
 return b?QString::fromUtf8(b->englishName.data(),int(b->englishName.size())):QStringLiteral("Unknown");
}
QVector3D vector(const astro::Vec3& v){return {float(v[0]),float(v[1]),float(v[2])};}
struct Vertex{float x,y,z,u,v;};
const char* vs=R"GLSL(#version 330 core
layout(location=0) in vec3 aPosition;
layout(location=1) in vec2 aUV;
uniform mat4 uProjection;
uniform mat4 uRotation;
uniform vec3 uCenter;
uniform float uRadius;
out vec3 vNormal;
out vec2 vUV;
out float vDepth;
void main(){
 vNormal=mat3(uRotation)*aPosition;
 vUV=aUV;
 vec3 p=uCenter+uRadius*vNormal;
 vDepth=-p.z;
 gl_Position=uProjection*vec4(p,1.0);
}
)GLSL";
const char* fs=R"GLSL(#version 330 core
in vec3 vNormal;
in vec2 vUV;
in float vDepth;
uniform sampler2D uTexture;
uniform bool uTextured;
uniform bool uEmissive;
uniform vec3 uLight;
out vec4 fragColor;
void main(){
 vec3 albedo=uTextured?texture(uTexture,vUV).rgb:vec3(0.43,0.46,0.50);
 float d=max(dot(normalize(vNormal),normalize(uLight)),0.0);
 vec3 color=uEmissive?vec3(1.0,0.82,0.43):albedo*(0.035+0.965*d);
 fragColor=vec4(color,1.0);
 // Common logarithmic depth across all scales; camera-normalized units.
 gl_FragDepth=clamp(log(1.0+max(vDepth,0.0))/log(1.0+1e6),0.0,1.0);
}
)GLSL";
}
UniverseViewport::UniverseViewport(QWidget* parent):QOpenGLWidget(parent){
 setMinimumSize(600,420);flightTimer_.setInterval(16);
 connect(&flightTimer_,&QTimer::timeout,this,[this]{advanceFlight();});
}
UniverseViewport::~UniverseViewport(){if(context()){makeCurrent();cleanup();doneCurrent();}}
void UniverseViewport::cleanup(){
 if(earthTex_)glDeleteTextures(1,&earthTex_);
 if(moonTex_)glDeleteTextures(1,&moonTex_);
 if(mercuryTex_)glDeleteTextures(1,&mercuryTex_);
 if(ebo_)glDeleteBuffers(1,&ebo_);if(vbo_)glDeleteBuffers(1,&vbo_);if(vao_)glDeleteVertexArrays(1,&vao_);
 earthTex_=moonTex_=mercuryTex_=ebo_=vbo_=vao_=0;initialized_=false;imagesDirty_=true;
}
void UniverseViewport::setImages(const QImage& e,const QImage& m){earthImage_=e;moonImage_=m;imagesDirty_=true;update();}
void UniverseViewport::setMercuryImage(const QImage& image){mercuryImage_=image;imagesDirty_=true;update();}
void UniverseViewport::setMercuryRotation(std::optional<std::array<double,9>> rotation){mercuryRotation_=std::move(rotation);update();}
void UniverseViewport::setEpoch(std::optional<universe::UniverseSnapshot> s,double g,std::optional<astro::LunarBodyFrame> lunar){
 snapshot_=std::move(s);gmst_=g;lunar_=std::move(lunar);
 if(!snapshot_){flightTimer_.stop();flight_.reset();}
 else if(!flight_)camera_.anchorKm=snapshot_->positionKm(focusId_);
 if(snapshot_&&lunar_&&snapshot_->epochTdbSeconds()!=lunar_->ephemerisTimeTdbSeconds)lunar_.reset();
 update();
}
void UniverseViewport::focus(int id,bool animate){
 if(id!=199&&!universe::findBody(id))return;
 const double distance=radius(id)>0?radius(id)*3.6:0.8*au;
 if(animate&&isVisible()&&snapshot_){beginFlight(id,distance);return;}
 flightTimer_.stop();flight_.reset();focusId_=id;camera_.distanceKm=distance;
 if(snapshot_)camera_.anchorKm=snapshot_->positionKm(id);update();
}
void UniverseViewport::beginFlight(int id,double distance){
 if(!snapshot_)return;
 flight_=ActiveFlight{{camera_.anchorKm,camera_.distanceKm},id,distance};
 flightClock_.restart();flightTimer_.start();update();
}
void UniverseViewport::advanceFlight(){
 if(!flight_||!snapshot_){flightTimer_.stop();flight_.reset();return;}
 const double t=std::min(1.0,flightClock_.elapsed()/2600.0);
 const auto pose=universe::flightPose(flight_->start,{snapshot_->positionKm(flight_->targetId),flight_->endDistance},t);
 camera_.anchorKm=pose.anchorKm;camera_.distanceKm=pose.distanceKm;
 if(t>=1){focusId_=flight_->targetId;flight_.reset();flightTimer_.stop();}
 update();
}
void UniverseViewport::overview(){if(snapshot_&&isVisible())beginFlight(10,95*au);else {focusId_=10;camera_.distanceKm=95*au;update();}}
double UniverseViewport::minimumDistance()const{return radius(focusId_)>0?radius(focusId_)*1.08:10000;}
bool UniverseViewport::captureReady()const{return initialized_&&snapshot_.has_value()&&!flight_&&earthTex_&&moonTex_&&lunar_.has_value()&&(focusId_!=199||(mercuryTex_&&mercuryRotation_));}
void UniverseViewport::initializeGL(){
 if(!initializeOpenGLFunctions())return;
 connect(context(),&QOpenGLContext::aboutToBeDestroyed,this,[this]{makeCurrent();cleanup();doneCurrent();},Qt::DirectConnection);
 if(!program_.addShaderFromSourceCode(QOpenGLShader::Vertex,vs)||!program_.addShaderFromSourceCode(QOpenGLShader::Fragment,fs)||!program_.link()){
  qWarning("Universe shader: %s",qPrintable(program_.log()));return;
 }
 std::vector<Vertex> verts;std::vector<unsigned int> indices;
 constexpr int lat=96,lon=192;
 for(int j=0;j<=lat;++j){
  const double b=std::numbers::pi*(double(j)/lat-0.5);
  for(int i=0;i<=lon;++i){
   const double a=2*std::numbers::pi*(double(i)/lon-0.5);
   verts.push_back({float(std::cos(b)*std::cos(a)),float(std::cos(b)*std::sin(a)),float(std::sin(b)),float(i)/lon,float(j)/lat});
  }
 }
 for(int j=0;j<lat;++j)for(int i=0;i<lon;++i){
  unsigned int a=j*(lon+1)+i,b=a+lon+1;
  indices.insert(indices.end(),{a,a+1,b,a+1,b+1,b});
 }
 indexCount_=int(indices.size());
 glGenVertexArrays(1,&vao_);glBindVertexArray(vao_);
 glGenBuffers(1,&vbo_);glBindBuffer(GL_ARRAY_BUFFER,vbo_);glBufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(Vertex),verts.data(),GL_STATIC_DRAW);
 glGenBuffers(1,&ebo_);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo_);glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices.size()*sizeof(unsigned int),indices.data(),GL_STATIC_DRAW);
 glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
 glEnableVertexAttribArray(1);glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<const void*>(offsetof(Vertex,u)));
 glBindVertexArray(0);initialized_=true;imagesDirty_=true;
}
unsigned int UniverseViewport::upload(const QImage& source){
 if(source.isNull())return 0;
 const auto im=source.convertToFormat(QImage::Format_RGBA8888).mirrored(false,true);
 unsigned int t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);
 glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,im.width(),im.height(),0,GL_RGBA,GL_UNSIGNED_BYTE,im.constBits());
 glGenerateMipmap(GL_TEXTURE_2D);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glBindTexture(GL_TEXTURE_2D,0);return t;
}
void UniverseViewport::uploadImages(){
 if(!imagesDirty_)return;
 if(earthTex_)glDeleteTextures(1,&earthTex_);if(moonTex_)glDeleteTextures(1,&moonTex_);
 if(mercuryTex_)glDeleteTextures(1,&mercuryTex_);
 earthTex_=upload(earthImage_);moonTex_=upload(moonImage_);mercuryTex_=upload(mercuryImage_);imagesDirty_=false;
}
void UniverseViewport::drawSphere(int id,double r,unsigned int tex,bool emissive,const QMatrix4x4& orient){
 const auto pos=camera_.viewPosition(snapshot_->positionKm(id));
 if(pos[2]>=0||-pos[2]>1e6)return;
 const auto b=camera_.basis();
 QMatrix4x4 basis;
 for(int i=0;i<3;++i)for(int j=0;j<3;++j)basis(i,j)=float(b[i][j]);
 const auto light=id==10?astro::Vec3{1,0,0}:snapshot_->relativeKm(10,id);
 const auto lightView=vector(camera_.viewDirection(light)).normalized();
 program_.setUniformValue("uProjection",projection_);program_.setUniformValue("uRotation",basis*orient);
 program_.setUniformValue("uCenter",vector(pos));program_.setUniformValue("uRadius",float(r/camera_.distanceKm));
 program_.setUniformValue("uLight",lightView);program_.setUniformValue("uTextured",tex!=0);
 program_.setUniformValue("uEmissive",emissive);program_.setUniformValue("uTexture",0);
 glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex);glDrawElements(GL_TRIANGLES,indexCount_,GL_UNSIGNED_INT,nullptr);
}
void UniverseViewport::paintGL(){
 if(!initialized_)return;
 glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);
 glClearColor(0.006f,0.010f,0.018f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 uploadImages();
 if(!snapshot_){QPainter p(this);p.setPen(Qt::white);p.drawText(rect(),Qt::AlignCenter,QStringLiteral("JPL 星历不可用"));return;}
 if(!flight_)camera_.anchorKm=snapshot_->positionKm(focusId_);
 projection_.setToIdentity();projection_.perspective(45.0f,float(width())/std::max(1,height()),0.00001f,1e6f);
 QMatrix4x4 earth;earth.rotate(float(gmst_),0,0,1);
 QMatrix4x4 moon;
 if(lunar_)for(int i=0;i<3;++i)for(int j=0;j<3;++j)moon(i,j)=float(lunar_->meToJ2000[3*i+j]);
 program_.bind();glBindVertexArray(vao_);
 drawSphere(10,sunRadius,0,true,QMatrix4x4{});
 drawSphere(399,earthRadius,earthTex_,false,earth);
 if(lunar_)drawSphere(301,moonRadius,moonTex_,false,moon);
 if(mercuryRotation_){QMatrix4x4 mercury;for(int i=0;i<3;++i)for(int j=0;j<3;++j)mercury(i,j)=float((*mercuryRotation_)[3*i+j]);
  drawSphere(199,2439.4,mercuryTex_,false,mercury);}
 glBindVertexArray(0);glBindTexture(GL_TEXTURE_2D,0);program_.release();
 glDisable(GL_CULL_FACE);glDisable(GL_DEPTH_TEST);
 QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
 p.setPen(QColor("#c1d2e5"));
 p.drawText(QRect(18,14,width()-36,26),Qt::AlignLeft|Qt::AlignVCenter,
  (flight_?QStringLiteral("Flying to ")+bodyName(flight_->targetId):bodyName(focusId_))+QStringLiteral("  |  J2000  ·  %1 km").arg(camera_.distanceKm,0,'g',6));
 const double aspect=double(width())/std::max(1,height()),focal=2.414213562373095;
 for(const auto& entry:snapshot_->bodies()){
  const int id=entry.id;if(id==1)continue;
  const auto v=camera_.viewPosition(entry.positionKm);
  if(v[2]>=-1e-5||-v[2]>1e6)continue;
  const double x=focal*v[0]/(-v[2]*aspect),y=focal*v[1]/(-v[2]);
  if(std::abs(x)>0.94||std::abs(y)>0.88)continue;
  const double pixels=focal*radius(id)/camera_.distanceKm/(-v[2])*height()/2;
  if(pixels>10&&!(id==301&&!lunar_)&&!(id==199&&!mercuryRotation_))continue;
  QPointF pt(width()*(x+1)/2,height()*(1-y)/2);
  p.setPen(QColor("#b7cce0"));p.setBrush(Qt::NoBrush);p.drawEllipse(pt,3,3);
  p.drawText(pt+QPointF(8,-6),bodyName(id));
 }
 p.setPen(QColor("#a0b2c6"));
 p.drawText(QRect(18,height()-48,width()-36,40),Qt::AlignLeft|Qt::AlignVCenter|Qt::TextWordWrap,
 QStringLiteral("真实中心间距 / 球体半径 · Earth GMST 近似 · Sun 无纹理发光球 · Mercury MDIS 增强色（非自然色）· 其余行星系统仅质心标记"));
}
void UniverseViewport::mousePressEvent(QMouseEvent* e){last_=e->position().toPoint();}
void UniverseViewport::mouseMoveEvent(QMouseEvent* e){
 if(flight_||!(e->buttons()&Qt::LeftButton))return;
 auto p=e->position().toPoint();auto d=p-last_;last_=p;camera_.rotate(-d.x()*0.35,d.y()*0.35);update();
}
void UniverseViewport::wheelEvent(QWheelEvent* e){if(flight_){e->accept();return;}camera_.zoom(e->angleDelta().y()/120.0,minimumDistance());update();e->accept();}
}
