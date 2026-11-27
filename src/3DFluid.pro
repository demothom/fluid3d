#-------------------------------------------------
#
# Project created by QtCreator 2013-06-24T16:50:32
#
#-------------------------------------------------

QT       += core gui opengl

TARGET = 3DFluid
TEMPLATE = app


SOURCES += main.cpp\
        mainwindow.cpp \
    glwidget.cpp \
    trackball.cpp \
    camera.cpp \
    clfluidsolver.cpp \
    quad.cpp

HEADERS  += mainwindow.h \
    glwidget.h \
    trackball.h \
    camera.h \
    glincludes.h \
    clfluidsolver.h \
    quad.h

LIBS += glew32.lib "C:/Progra~2/NVIDIA~2/CUDA/v5.0/lib/Win32/OpenCL.lib"


INCLUDEPATH += "C:/Progra~2/NVIDIA~2/CUDA/v5.0/include"

OTHER_FILES += \
    display.frag \
    display.vert \
    fluid.cl

RESOURCES += \
    Fluid3D.qrc
