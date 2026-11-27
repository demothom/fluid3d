#include "glwidget.h"

GLWidget::GLWidget(QWidget *parent) :
    QGLWidget(parent)
  , displaywidth(WIDTH)
  , displayheight(HEIGHT)
  , mousePosition(QVector3D())
  , frames(0)
  , dataRotation(true)
{
    camera = new Camera(QQuaternion(), QVector3D(0.0f, 0.0f, 2.0f));
    projectionMatrix = QMatrix4x4();
    projectionMatrix.perspective(FOVY, (float)WIDTH / (float)HEIGHT, NEARPLANE, FARPLANE);

    simTimer = new QTimer();
    simTimer->setInterval(16);
    connect(simTimer, SIGNAL(timeout()), this, SLOT(updateGL()));

    frameTimer = new QTimer();
    frameTimer->setInterval(1000);
    connect(frameTimer, SIGNAL(timeout()), this, SLOT(frameTimeout()));

    dt = (float)simTimer->interval() / 1000.0f;
}

GLWidget::~GLWidget()
{
    delete quad;
    fluidSolver->releaseCLResources();
    fluidSolver->destroyGLBuffer();
    delete fluidSolver;
    destroyGLTexture();
    destroyGLShaders();
    delete camera;
}

QSize GLWidget::sizeHint()
{
    return QSize(displaywidth, displayheight);
}

void GLWidget::initializeGL()
{
    glewInit();

//    cube = new Cube();
    quad = new Quad();
    fluidSolver = new CLFluidSolver(camera, SIMSIZE);

    connect(fluidSolver, SIGNAL(clDevice(QString)), this, SLOT(setDevice(QString)));
    createGLTexture();
    createGLShaders();

    fluidSolver->initializeCL();
    if(!error) fluidSolver->createGLBuffer(glTexture, displaywidth, displayheight);
    if(error) return;
    fluidSolver->setDT(dt);
    connect(fluidSolver, SIGNAL(clErrorSignal(QString)), this, SLOT(clError(QString)));

    //glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glEnable(GL_CULL_FACE);

    simTimer->start();
    frameTimer->start();
}


void GLWidget::createGLTexture()
{
    glGenTextures(1, &glTexture);
    glBindTexture(GL_TEXTURE_2D, glTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F,
                 displaywidth, displayheight,
                 0, GL_RGB, GL_FLOAT, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
}

void GLWidget::destroyGLTexture()
{
    glDeleteTextures(1, &glTexture);
}

void GLWidget::createGLShaders()
{
    displayProgram = new QGLShaderProgram();
    displayVertexShader = new QGLShader(QGLShader::Vertex);
    displayVertexShader->compileSourceFile(DISPLAY_VERTEX_SHADER_PATH);
    displayFragmentShader = new QGLShader(QGLShader::Fragment);
    displayFragmentShader->compileSourceFile(DISPLAY_FRAGMENT_SHADER_PATH);
    displayProgram->addShader(displayVertexShader);
    displayProgram->addShader(displayFragmentShader);
    displayProgram->link();
}

void GLWidget::destroyGLShaders()
{
    displayProgram->release();
    displayProgram->removeAllShaders();
    delete displayVertexShader;
    delete displayFragmentShader;
    delete displayProgram;
}


void GLWidget::paintGL()
{
    if(error) return;

    fluidSolver->runCLKernels();
    fluidSolver->draw();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glBindTexture(GL_TEXTURE_2D, glTexture);

    displayProgram->bind();
    displayProgram->setUniformValue("tex", 0);
    quad->paint();

    displayProgram->release();

    frames++;
}

void GLWidget::resizeGL(int w, int h)
{
    displaywidth = w;
    displayheight = h ? h : 1;

    glViewport(0, 0, displaywidth, displayheight);

    projectionMatrix = QMatrix4x4();
    projectionMatrix.perspective(FOVY, (float)displaywidth / (float)displayheight, NEARPLANE, FARPLANE);

    fluidSolver->destroyGLBuffer();
    destroyGLTexture();
    createGLTexture();
    fluidSolver->createGLBuffer(glTexture, displaywidth, displayheight);

    updateGL();
}


void GLWidget::rotateData()
{

    if(!dataRotation || error) return;
    if(QVector3D::dotProduct(camera->getPosition(), QVector3D(-1.f, 0.f, 1.f)) < 0.f)
    {
        QQuaternion r = QQuaternion::fromAxisAndAngle(.0f, 1.f, .0f, 90.f);
        camera->rotate(r);
        fluidSolver->rotateData(YCW, r);
    }
    else if(QVector3D::dotProduct(camera->getPosition(), QVector3D(1.f, 0.f, 1.f)) < 0.f)
    {
        QQuaternion r = QQuaternion::fromAxisAndAngle(.0f, 1.f, .0f, -90.f);
        camera->rotate(r);
        fluidSolver->rotateData(YCCW, r);
    }

    if(QVector3D::dotProduct(camera->getPosition(), QVector3D(0.f, -1.f, 1.f)) < 0.f)
    {
        QQuaternion r = QQuaternion::fromAxisAndAngle(1.f, .0f, .0f, -90.f);
        camera->rotate(r);
        fluidSolver->rotateData(XCCW, r);
    }
    else if(QVector3D::dotProduct(camera->getPosition(), QVector3D(0.f, 1.f, 1.f)) < 0.f)
    {
        QQuaternion r = QQuaternion::fromAxisAndAngle(1.f, .0f, .0f, 90.f);
        camera->rotate(r);
        fluidSolver->rotateData(XCW, r);
    }

    if(QVector3D::dotProduct(QVector3D::crossProduct(camera->getPosition(), camera->getUpVector()),
                             QVector3D(-1.f, 1.f, .0f)) < 0.f)
    {
        QQuaternion r = QQuaternion::fromAxisAndAngle(0.f, .0f, 1.0f, 90.f);
        camera->rotate(r);
        fluidSolver->rotateData(ZCW, r);
    }
    else if(QVector3D::dotProduct(QVector3D::crossProduct(camera->getPosition(), camera->getUpVector()),
                                  QVector3D(-1.f, -1.f, .0f)) < 0.f)
    {
        QQuaternion r = QQuaternion::fromAxisAndAngle(0.0f, .0f, 1.0f, -90.f);
        camera->rotate(r);
        fluidSolver->rotateData(ZCCW, r);
    }
}

void GLWidget::mousePressEvent(QMouseEvent *event)
{
    mouseEventPosition = processMousePosition(event);
    mousePosition = getMousePosition(mouseEventPosition);
    if((event->buttons() & Qt::LeftButton) == Qt::LeftButton)
    {
        fluidSolver->setMousePosition(mousePosition, mousePosition);
    }
}

void GLWidget::mouseMoveEvent(QMouseEvent *event)
{
    QPointF newEventPosition = processMousePosition(event);

    if((event->buttons() & Qt::RightButton) == Qt::RightButton)
    {
        camera->rotate(newEventPosition, mouseEventPosition);
        rotateData();
    }

    if((event->buttons() & Qt::LeftButton) == Qt::LeftButton)
    {
        QVector3D newMousePos = getMousePosition(newEventPosition);
        fluidSolver->setMousePosition(mousePosition, newMousePos);
        mousePosition = newMousePos;
    }

    mouseEventPosition = newEventPosition;
    //if(!simTimer->isActive()) updateGL();
}

void GLWidget::wheelEvent(QWheelEvent *event)
{
    camera->zoom(event->delta());
    //if(!simTimer->isActive()) updateGL();
}

QPointF GLWidget::processMousePosition(QMouseEvent *event)
{
    return QPointF(2.0 * event->posF().x() / displaywidth - 1.0,
                   1.0 - 2.0 * event->posF().y() / displayheight);
}

QVector3D GLWidget::getMousePosition(QPointF eventPosition) {

    float len = camera->getPosition().length() / (float)min(displaywidth, displayheight);
    QVector3D dir = len * QVector3D((eventPosition.x() * displaywidth),
                                    (eventPosition.y() * displayheight),
                                     0.f);
    return camera->getRotation().conjugate().rotatedVector(dir);
}

void GLWidget::frameTimeout()
{
    emit showFps(frames);
    dt = 1.0f / (float)frames;
    fluidSolver->setDT(dt);
    frames = 0;
}

void GLWidget::setColor(QVector4D c0, QVector4D c1, QVector4D bg)
{
    fluidSolver->setColor(c0, c1, bg);
}

void GLWidget::setStaticForce(bool val)
{
    fluidSolver->setStaticForce(val);
}

void GLWidget::setMacCormack(bool val)
{
    fluidSolver->setMacCormack(val);
}

void GLWidget::setMip(bool val)
{
    fluidSolver->setMip(val);
}

void GLWidget::setSimulate(bool val)
{
    fluidSolver->setSimulate(val);
}

void GLWidget::setClear()
{
    fluidSolver->setClear();
}

void GLWidget::setJacobi(int val)
{
    fluidSolver->setJacobi(val);
}

void GLWidget::setDamping(double val)
{
    fluidSolver->setDamping(val);
}

void GLWidget::setRotateData(bool val)
{
    dataRotation = val;
    rotateData();
}

void GLWidget::setBouyancy(double val)
{
    fluidSolver->setBouyancy(val);
}

void GLWidget::setStaticUpvec(bool val)
{
    fluidSolver->setStaticUpvec(val);
}

void GLWidget::clError(QString err)
{
    error = true;
    QMessageBox::critical(this, tr("CL Error"), err);
    emit errorSignal();
}

void GLWidget::setDevice(QString device)
{
    emit clDevice(device);
}

void GLWidget::setSimSize(int val)
{
    fluidSolver->setSimSize(val);
}

