#pragma once
#include "universe/UniverseSnapshot.hpp"
#include "universe/SpatialCamera.hpp"
#include "universe/CameraFlight.hpp"
#include <QTimer>
#include <QElapsedTimer>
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
 void setMercuryImage(const QImage& image);
 void setMercuryRotation(std::optional<std::array<double,9>> rotation);
 void focus(int id,bool animate=true);
 bool flying()const{return flight_.has_value();}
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
 void beginFlight(int id,double distance);
 void advanceFlight();
 void uploadImages();
 unsigned int upload(const QImage&);
 void drawSphere(int id,double radiusKm,unsigned int texture,bool emissive,const QMatrix4x4& orientation);
 double minimumDistance()const;
 universe::SpatialCamera camera_;
 std::optional<universe::UniverseSnapshot> snapshot_;
 std::optional<astro::LunarBodyFrame> lunar_;
 double gmst_=0;
 int focusId_=399;
 struct ActiveFlight{universe::FlightPose start;int targetId;double endDistance;};
 std::optional<ActiveFlight> flight_;
 QTimer flightTimer_;
 QElapsedTimer flightClock_;
 std::optional<std::array<double,9>> mercuryRotation_;
 QPoint last_;
 QOpenGLShaderProgram program_;
 unsigned int vao_=0,vbo_=0,ebo_=0,earthTex_=0,moonTex_=0,mercuryTex_=0;
 int indexCount_=0;
 QImage earthImage_,moonImage_,mercuryImage_;
 bool initialized_=false,imagesDirty_=true;
 QMatrix4x4 projection_;
};
}
