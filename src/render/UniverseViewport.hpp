#pragma once
#include "universe/UniverseSnapshot.hpp"
#include "universe/SpatialCamera.hpp"
#include "astronomy/SpiceEphemeris.hpp"
#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QImage>
#include <QPoint>
#include <QMatrix4x4>
#include <optional>
namespace atlas {
class UniverseViewport final : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
public:
 explicit UniverseViewport(QWidget* parent=nullptr);
 ~UniverseViewport() override;
 void setImages(const QImage& earth,const QImage& moon);
 void setEpoch(std::optional<universe::UniverseSnapshot> snapshot,
               double gmstDeg,std::optional<astro::LunarBodyFrame> lunar);
 void focus(int id);
 void overview();
 bool captureReady()const;
 int focusId()const{return focusId_;}
protected:
 void initializeGL()override;
 void paintGL()override;
 void mousePressEvent(QMouseEvent*)override;
 void mouseMoveEvent(QMouseEvent*)override;
 void wheelEvent(QWheelEvent*)override;
private:
 void cleanup();
 void uploadImages();
 unsigned int upload(const QImage&);
 void drawSphere(int id,double radiusKm,unsigned int texture,bool emissive,const QMatrix4x4& orientation);
 double minimumDistance()const;
 universe::SpatialCamera camera_;
 std::optional<universe::UniverseSnapshot> snapshot_;
 std::optional<astro::LunarBodyFrame> lunar_;
 double gmst_=0;
 int focusId_=399;
 QPoint last_;
 QOpenGLShaderProgram program_;
 unsigned int vao_=0,vbo_=0,ebo_=0,earthTex_=0,moonTex_=0;
 int indexCount_=0;
 QImage earthImage_,moonImage_;
 bool initialized_=false,imagesDirty_=true;
 QMatrix4x4 projection_;
};
}
