#ifndef TRACKBALL_H
#define TRACKBALL_H

#include <QObject>
#include <QPointF>
#include <QQuaternion>
#include <QMouseEvent>
#include <qmath.h>
#define ROTATION_FACTOR 180.0 / M_PI

class Trackball : public QObject
{
    Q_OBJECT
public:
    explicit Trackball(QObject *parent = 0);

    QQuaternion getRotation(QPointF newEventPosition, QPointF oldEventPosition, QQuaternion rot);
signals:

public slots:

protected:
//    QPointF oldEventPosition;
    QVector3D getTrackballPosition(QPointF position);
};

#endif // TRACKBALL_H
