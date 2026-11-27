#ifndef QUAD_H
#define QUAD_H

#include "glincludes.h"
#include <QObject>
#include <QDebug>

class Quad : public QObject
{
    Q_OBJECT
public:
    explicit Quad(QObject *parent = 0);
    ~Quad();
    void paint();
    
signals:
    
public slots:

protected:
    void createVbo();
    void destroyVbo();

    GLuint vboVertBuf;
    GLuint vboIdxBuf;
    GLuint vboTexBuf;

    GLuint vao;
    
};

#endif // QUAD_H
