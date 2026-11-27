#ifndef CLFLUIDSOLVER_H
#define CLFLUIDSOLVER_H

#include "glincludes.h"
#include <QObject>
#include <QDebug>
#include <QGLContext>
#include <QFile>
#include <QVector>
#include <QMatrix4x4>
#include <QTimer>
#include <QElapsedTimer>
#include <QMessageBox>
#include "camera.h"

#include "CL/opencl.h"

#define GL_SHARING_EXTENSION        "cl_khr_gl_sharing"

#define CL_KERNEL_PATH              ":/fluid.cl"
#define CL_JACOBI_KERNEL            "jacobi"
#define CL_ADVECT_KERNEL            "advect"
#define CL_ADVECT_MACCORMACK_KERNEL "advectMacCormack"
#define CL_DIVERGENCE_KERNEL        "divergence"
#define CL_PROJECTION_KERNEL        "project"
#define CL_ADDFORCE_KERNEL          "addForce"
#define CL_CLEAR_KERNEL             "clear"
#define CL_DRAW_KERNEL              "draw"
#define CL_ROTATEXCW_KERNEL         "rotateXCW"
#define CL_ROTATEXCCW_KERNEL        "rotateXCCW"
#define CL_ROTATEYCW_KERNEL         "rotateYCW"
#define CL_ROTATEYCCW_KERNEL        "rotateYCCW"
#define CL_ROTATEZCW_KERNEL         "rotateZCW"
#define CL_ROTATEZCCW_KERNEL        "rotateZCCW"


#define SAFE_DELETE(ptr) {if(ptr){ delete ptr; ptr = NULL; }}
#define SAFE_DELETE_ARRAY(x) {if(x){delete [] x; x = NULL;}}

#define SAFE_RELEASE_KERNEL(ptr) {if(ptr){ clReleaseKernel(ptr); ptr = NULL; }}
#define SAFE_RELEASE_PROGRAM(ptr) {if(ptr){ clReleaseProgram(ptr); ptr = NULL; }}
#define SAFE_RELEASE_MEMOBJECT(ptr) {if(ptr){ clReleaseMemObject(ptr); ptr = NULL; }}
#define SAFE_RELEASE_SAMPLER(ptr) {if(ptr){ clReleaseSampler(ptr); ptr = NULL; }}
#define SAFE_RELEASE_CONTEXT(ptr) {if(ptr){ clReleaseContext(ptr); ptr = NULL; }}
#define SAFE_RELEASE_COMMANDQUEUE(ptr) {if(ptr){ clReleaseCommandQueue(ptr); ptr = NULL; }}

#define SIMSIZE 64
#define JACOBI_STEPS 20

#define CL_VELOCITY_BUFFERS 4

struct mat4
{
    cl_float4 r0;
    cl_float4 r1;
    cl_float4 r2;
    cl_float4 r3;
};
enum RotationDir{XCW = 0, XCCW, YCW, YCCW, ZCW, ZCCW};

class CLFluidSolver : public QObject
{
    Q_OBJECT
public:
    explicit CLFluidSolver(QObject *parent = 0);
    CLFluidSolver(Camera *c, size_t size);
    
signals:
    void clErrorSignal(QString msg);
    void clDevice(QString device);

public slots:
    bool initializeCL();
    void releaseCLResources();
    bool runCLKernels();
    void setMousePosition(QVector3D oldPos, QVector3D newPos);
    void setDT(float t);
    bool createGLBuffer(GLuint id, int w, int h);
    void destroyGLBuffer();
    bool draw();
    bool rotateData(RotationDir dir, QQuaternion r);

    void setStaticForce(bool val);
    void setMacCormack(bool val);
    void setMip(bool val);
    void setSimulate(bool val);
    void setClear();
    void setJacobi(int val);
    void setDamping(double val);
    void setBouyancy(double val);
    void setStaticUpvec(bool val);
    void setSimSize(int val);

//    void setSimulationProperty(SimulationProperty p, int val);
    void setColor(QVector4D c0, QVector4D c1, QVector4D bg);

protected:
    bool printBuildLog(cl_program Program, cl_device_id Device);
    bool loadProgram(const char *Path, char **pSource, size_t *SourceSize);
    size_t getGlobalWorkSize(size_t DataSize, size_t LocalWorkSize);

    bool createCLKernels();
    void destroyCLKernels();
    bool createCLBuffers();
    void destroyCLBuffers();

    bool clearCLBuffers();
    bool addForce();
    bool advect();
    bool divergence();
    bool jacobi();
    bool conserveMass();
    bool project();

    bool checkCLError(cl_int err, QString msg);

    cl_context clContext;
    cl_command_queue clCommandQueue;
    cl_platform_id clPlatformId;
    cl_device_id clDeviceId;

    cl_mem clVelocity[CL_VELOCITY_BUFFERS];
    cl_mem clDensity;
    cl_mem clPressure[2];
    cl_mem clDivergence;
    cl_mem glTexture;

    cl_program clFluidProgram;
    cl_kernel clAdvectionKernel;
    cl_kernel clAdvectionMacCormackKernel;
    cl_kernel clDivergenceKernel;
    cl_kernel clJacobiKernel;
    cl_kernel clProjectionKernel;
    cl_kernel clAddForceKernel;
    cl_kernel clClearKernel;
    cl_kernel clDrawKernel;
    cl_kernel clRotateKernel[6];
    cl_kernel clDensCopyKernel;

    size_t simsize[3];

    cl_uint velocityReadTex, velocityWriteTex;
    cl_uint pressureReadTex, pressureWriteTex;
    int displaywidth, displayheight;

    QVector3D mousePosition, forceDir, upVec;
    QVector4D color0, color1, bgcolor;
    Camera *camera;
    int jacobiSteps;
    float dt, damping, bouyancy;

    bool clear, forceAdded, staticForce, macCormackAdvection, simulate, staticUpvec;
    cl_uint mip;

};

#endif // CLFLUIDSOLVER_H
