#include "trackball.h"

Trackball::Trackball(QObject *parent) :
    QObject(parent)
{
}

QQuaternion Trackball::getRotation(QPointF newEventPosition, QPointF oldEventPosition, QQuaternion rot)
{
    QVector3D oldPos = getTrackballPosition(oldEventPosition);
    QVector3D newPos = getTrackballPosition(newEventPosition);

    QVector3D rotationAxis = QVector3D::crossProduct(oldPos, newPos);
    rotationAxis = rot.conjugate().rotatedVector(rotationAxis);
    float rotationAngle = acosf(QVector3D::dotProduct(oldPos, newPos)) * ROTATION_FACTOR;
    return QQuaternion::fromAxisAndAngle(rotationAxis, rotationAngle);
}


/* Computes Trackball coordinates. Based on http://www.opengl.org/wiki/Trackball.
 */
QVector3D Trackball::getTrackballPosition(QPointF pos) {

    // The positions of mouse events are mapped to [-1,1]x[-1,1], so the shape of the trackball depends on
    // the width / height ratio. The trackball has a radius of 1.

    QVector3D position = QVector3D(pos.x(), pos.y(), 0.0);

    // Compute the z coordinate of a sphere if the distance to the center is smaller than r*r/2 (0.5).
    // If not, switch to a hyperbolic shape
    position.setZ(position.lengthSquared() < 0.5 ?
                      sqrt(1.0 - position.lengthSquared()) : (0.5 / position.length()) );

    return position.normalized();
}
