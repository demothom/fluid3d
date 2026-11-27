#include "camera.h"

Camera::Camera(QQuaternion r, QVector3D p)
    : rotation(r)
    , position(p)
    , trackball()
{

    upVec = rotation.conjugate().rotatedVector(QVector3D(0.0, 1.0, 0.0));
}

void Camera::rotate(QPointF newPos, QPointF oldPos) {
    QQuaternion r =  trackball.getRotation(newPos, oldPos, rotation);
    rotate(r);
}

void Camera::rotate(QQuaternion r)
{
    rotation *= r;
    position = r.conjugate().rotatedVector(position);
    upVec = rotation.conjugate().rotatedVector(QVector3D(0.0, 1.0, 0.0));
}


void Camera::setDistance(float d) {
    position = rotation.conjugate().rotatedVector(QVector3D(0.0, 0.0, d));
}

void Camera::zoom(float amount)
{
    setDistance(qMax(0.5, position.length() - amount / ZOOM_FACTOR));
}

QQuaternion Camera::getRotation() {
    return rotation;
}

QVector3D Camera::getPosition() {
    return position;
}


QVector3D Camera::getUpVector() {
    return upVec;
}
