#ifndef GLWIDGET_H
#define GLWIDGET_H


#include "glincludes.h"
//#include "GL/glut.h"
#include <QDebug>
#include <QGLWidget>
#include <QMouseEvent>
#include <QGLShader>
#include <QResource>
#include <QTimer>
#include "clfluidsolver.h"
#include "camera.h"
#include "trackball.h"
#include "quad.h"

#define GL_SHARING_EXTENSION "cl_khr_gl_sharing"
#define DISPLAY_VERTEX_SHADER_PATH ":/display.vert"
#define DISPLAY_FRAGMENT_SHADER_PATH ":/display.frag"

#define PI 3.14159265f

#define WIDTH 800
#define HEIGHT 600

#define NEARPLANE 0.01f
#define FARPLANE 32.0f
#define FOVY 45.0f

class GLWidget : public QGLWidget
{
    Q_OBJECT
public:
    explicit GLWidget(QWidget *parent = 0);
    ~GLWidget();

    QSize sizeHint();
signals:
    void showFps(int frames);
    void errorSignal();
    void clDevice(QString device);

public slots:
    void frameTimeout();
    void setColor(QVector4D c0, QVector4D c1, QVector4D bg);
    void setStaticForce(bool val);
    void setMacCormack(bool val);
    void setMip(bool val);
    void setSimulate(bool val);
    void setClear();
    void setJacobi(int val);
    void setDamping(double val);
    void setRotateData(bool val);
    void setBouyancy(double val);
    void setStaticUpvec(bool val);
    void setSimSize(int val);
    void clError(QString err);
    void setDevice(QString device);

protected:
    void initializeGL();
    void destroyGLShaders();
    void createGLShaders();
    void createGLTexture();
    void destroyGLTexture();

    void paintGL();
    void resizeGL(int w, int h);
    void mousePressEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event);
    void wheelEvent(QWheelEvent *event);

    void rotateData();

    QPointF processMousePosition(QMouseEvent *event);
    QVector3D getMousePosition(QPointF eventPosition);

    GLuint glVelocity;
    GLuint glDensity;

    GLuint glTexture;

    QGLShaderProgram * displayProgram;
    QGLShader * displayVertexShader;
    QGLShader * displayFragmentShader;

    Quad * quad;
    Camera * camera;
    QPointF mouseEventPosition;
    QVector3D mousePosition;

    QMatrix4x4 projectionMatrix;

    GLuint displaywidth, displayheight;

    CLFluidSolver *fluidSolver;
    QTimer *simTimer, *frameTimer;
    int frames;
    float dt;
    bool dataRotation;

    bool error;
    
};

#endif // GLWIDGET_H
