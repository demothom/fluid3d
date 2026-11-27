#ifndef CAMERA_H
#define CAMERA_H

#include <QObject>
#include <QQuaternion>
#include "trackball.h"

#define ZOOM_FACTOR 1.0f / 256.0f

class Camera
{

public:
    Camera(QQuaternion r, QVector3D p);

    void rotate(QPointF newPos, QPointF oldPos);
    void rotate(QQuaternion r);
    void setDistance(float d);
    void zoom(float amount);

    QQuaternion getRotation();
    QVector3D getPosition();
    QVector3D getUpVector();

private:
    QQuaternion rotation;
    QVector3D position;
    QVector3D upVec;

    Trackball trackball;
};

#endif // CAMERA_H
