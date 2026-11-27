#include "clfluidsolver.h"


char* CL_ROT_KERNEL[6] = {CL_ROTATEXCW_KERNEL, CL_ROTATEXCCW_KERNEL,
                          CL_ROTATEYCW_KERNEL, CL_ROTATEYCCW_KERNEL,
                          CL_ROTATEZCW_KERNEL, CL_ROTATEZCCW_KERNEL};

CLFluidSolver::CLFluidSolver(QObject *parent) :
    QObject(parent)
{

}

CLFluidSolver::CLFluidSolver(Camera *c, size_t size) :
    velocityReadTex(0)
  , velocityWriteTex(1)
  , pressureReadTex(0)
  , pressureWriteTex(1)
  , mousePosition(QVector3D())
  , forceDir(QVector3D())
  , upVec(QVector3D(0.f, 1.f, 0.f))
  , jacobiSteps(JACOBI_STEPS)
  , clear(false) , forceAdded(false), staticForce(false), macCormackAdvection(true), simulate(true), staticUpvec(false)
  , mip(true)
  , damping(.985f) , bouyancy(1.f)
  , color0(QVector4D(0.f, -0.4f, -1.f, 1.f)), color1(QVector4D(1.4f, 1.4f, 1.f, 1.f)), bgcolor(QVector4D(0.f, 0.f, 0.f, 1.f))
{
    for(int i = 0; i < 3; i++) simsize[i] = size;
    camera = c;
}

bool CLFluidSolver::initializeCL()
{
    cl_int clError;

    clError = clGetPlatformIDs(1, &clPlatformId, NULL);
    clError |= clGetDeviceIDs(clPlatformId, CL_DEVICE_TYPE_GPU, 1, &clDeviceId, NULL);

    char deviceName[256];
    clError |= clGetDeviceInfo(clDeviceId, CL_DEVICE_NAME, 256, &deviceName, NULL);
//    qDebug() << tr("Device: ") << deviceName;
    emit clDevice(tr(deviceName));

    //Create a new OpenCL context on the selected device which supports sharing with OpenGL
    size_t extensionSize;
    clError |= clGetDeviceInfo(clDeviceId, CL_DEVICE_EXTENSIONS, 0, NULL, &extensionSize);

    char* extensions = new char[extensionSize];
    clError |= clGetDeviceInfo(clDeviceId, CL_DEVICE_EXTENSIONS, extensionSize, extensions, &extensionSize);
    std::string strExtensions(extensions);
    delete [] extensions;

    if(!checkCLError(clError, "Failed to get device information: ")) return false;
    //the extension string is space delimited
    size_t szOldPos = 0;
    size_t szSpacePos = strExtensions.find(' ', szOldPos); // extensions string is space delimited
    bool sharingSupported = false;
    while (szSpacePos != strExtensions.npos)
    {
        if( strcmp(GL_SHARING_EXTENSION, strExtensions.substr(szOldPos, szSpacePos - szOldPos).c_str()) == 0 )
        {
            sharingSupported = true;
            break;
        }
        do
        {
            szOldPos = szSpacePos + 1;
            szSpacePos = strExtensions.find(' ', szOldPos);
        } while (szSpacePos == szOldPos);
    }

    if(!sharingSupported) emit clErrorSignal(tr("Sharing not supported"));

    cl_context_properties props[] =
    {
        CL_GL_CONTEXT_KHR, (cl_context_properties)wglGetCurrentContext(),
        CL_WGL_HDC_KHR, (cl_context_properties)wglGetCurrentDC(),
        CL_CONTEXT_PLATFORM, (cl_context_properties)clPlatformId,
        0
    };
    clContext = clCreateContext(props, 1, &clDeviceId, NULL, NULL, &clError);

    if(!checkCLError(clError, "Failed to create context: ")) return false;
    clCommandQueue = clCreateCommandQueue(clContext, clDeviceId, 0, &clError);

    if(!checkCLError(clError, "Failed to create command qeueue: ")) return false;
    qDebug() << tr("OpenCL context initialized.");

    createCLKernels();
    createCLBuffers();
}

void CLFluidSolver::releaseCLResources()
{
    destroyCLBuffers();
    destroyCLKernels();
    SAFE_RELEASE_COMMANDQUEUE(clCommandQueue);
    SAFE_RELEASE_CONTEXT(clContext);
}

bool CLFluidSolver::createCLKernels()
{
    cl_int clError;

    QFile fInput(CL_KERNEL_PATH);
    fInput.open(QIODevice::ReadOnly);

    QTextStream sin(&fInput);
    QString line = sin.readAll();
    fInput.close();

    QByteArray ba = line.toLocal8Bit();
    const char * src = ba.constData();
    size_t size = line.size();

    clFluidProgram =  clCreateProgramWithSource(clContext, 1, &src, &size, &clError);
    if(!checkCLError(clError, "Failed to create program: ")) return false;
    char compileOptions[2048];
    sprintf_s(compileOptions, "-cl-fast-relaxed-math " \
        "-D SIZE_X=%d -D SIZE_Y=%d -D SIZE_Z=%d " ,
              simsize[0], simsize[1], simsize[2]);

    clError = clBuildProgram(clFluidProgram, 1, &clDeviceId, compileOptions, NULL, NULL);

    if(!printBuildLog(clFluidProgram, clDeviceId)) return false;

    clAdvectionKernel = clCreateKernel(clFluidProgram, CL_ADVECT_KERNEL, &clError);
    if(!checkCLError(clError, "Failed to create advection kernel: ")) return false;
    clAdvectionMacCormackKernel = clCreateKernel(clFluidProgram, CL_ADVECT_MACCORMACK_KERNEL, &clError);
    if(!checkCLError(clError, "Failed to create advectionMacCormack kernel: ")) return false;
    clProjectionKernel = clCreateKernel(clFluidProgram, CL_PROJECTION_KERNEL, &clError);
    if(!checkCLError(clError, "Failed to create projection kernel: ")) return false;
    clJacobiKernel = clCreateKernel(clFluidProgram, CL_JACOBI_KERNEL, &clError);
    if(!checkCLError(clError, "Failed to create jacobi kernel: ")) return false;
    clDivergenceKernel = clCreateKernel(clFluidProgram, CL_DIVERGENCE_KERNEL, &clError);
    if(!checkCLError(clError, "Failed to create divergence kernel: ")) return false;
    clAddForceKernel = clCreateKernel(clFluidProgram, CL_ADDFORCE_KERNEL, &clError);
    if(!checkCLError(clError, "Failed to create addForce kernel: ")) return false;
    clClearKernel = clCreateKernel(clFluidProgram, CL_CLEAR_KERNEL, &clError);
    if(!checkCLError(clError, "Failed to create clear kernel: ")) return false;
    clDrawKernel = clCreateKernel(clFluidProgram, CL_DRAW_KERNEL, &clError);
    if(!checkCLError(clError, "Failed to create draw kernel: ")) return false;

    for(int i = 0; i < 6; i++)
    {
        clRotateKernel[i] = clCreateKernel(clFluidProgram, CL_ROT_KERNEL[i], &clError);
        if(!checkCLError(clError, "Failed to create rotation kernel: ")) return false;
    }

    return true;
}

void CLFluidSolver::destroyCLKernels()
{
    SAFE_RELEASE_KERNEL(clAdvectionKernel);
    SAFE_RELEASE_KERNEL(clAdvectionMacCormackKernel);
    SAFE_RELEASE_KERNEL(clProjectionKernel);
    SAFE_RELEASE_KERNEL(clDivergenceKernel);
    SAFE_RELEASE_KERNEL(clJacobiKernel);
    SAFE_RELEASE_KERNEL(clClearKernel);
    SAFE_RELEASE_KERNEL(clAddForceKernel);
    SAFE_RELEASE_KERNEL(clDrawKernel);
    for(int i = 0; i < 6; i++) SAFE_RELEASE_KERNEL(clRotateKernel[i]);
    SAFE_RELEASE_PROGRAM(clFluidProgram);
}

bool CLFluidSolver::createCLBuffers()
{
    size_t s = simsize[0] * simsize[1] * simsize[2];

    cl_int clError = CL_SUCCESS;
    cl_int clError2;

    for(int i = 0; i < CL_VELOCITY_BUFFERS; i++)
    {
        clVelocity[i] = clCreateBuffer(clContext, CL_MEM_READ_WRITE, s * sizeof(cl_float4), 0, &clError2);
        clError |= clError2;
    }
    if(!checkCLError(clError, tr("Failed to create velocity buffers: "))) return false;

    for(int i = 0; i < 2; i++)
    {
        clPressure[i] = clCreateBuffer(clContext, CL_MEM_READ_WRITE, s * sizeof(cl_float), 0, &clError2);
        clError |= clError2;
    }
    if(!checkCLError(clError, tr("Failed to create pressure buffer: "))) return false;
    clDivergence = clCreateBuffer(clContext, CL_MEM_READ_WRITE, s * sizeof(cl_float), 0, &clError);
    if(!checkCLError(clError, tr("Failed to create divergence buffer: "))) return false;
    clDensity = clCreateBuffer(clContext, CL_MEM_READ_WRITE, s * sizeof(cl_float), 0, &clError);
    if(!checkCLError(clError, tr("Failed to create density buffer: "))) return false;

    clear = true;
    return true;
}

void CLFluidSolver::destroyCLBuffers()
{
    for(int i = 0; i < CL_VELOCITY_BUFFERS; i++)
    {
        SAFE_RELEASE_MEMOBJECT(clVelocity[i]);
    }

    for(int i = 0; i < 2; i++)
    {
        SAFE_RELEASE_MEMOBJECT(clPressure[i]);
    }
    SAFE_RELEASE_MEMOBJECT(clDivergence);
    SAFE_RELEASE_MEMOBJECT(clDensity);
}

bool CLFluidSolver::createGLBuffer(GLuint id, int w, int h)
{
    displaywidth = w;
    displayheight = h;

    cl_int clError;
    glTexture = clCreateFromGLTexture2D(clContext, CL_MEM_WRITE_ONLY, GL_TEXTURE_2D, 0, id, &clError);
    if(!checkCLError(clError, tr("Failed to create gl texture: "))) return false;
    return true;
}

void CLFluidSolver::destroyGLBuffer()
{
    SAFE_RELEASE_MEMOBJECT(glTexture);
}

bool CLFluidSolver::clearCLBuffers()
{
    cl_int clError = CL_SUCCESS;

    size_t localWorkSize[3] = {16, 4, 4};

    for(int i = 0; i < 2; i++)
    {
        clError |= clSetKernelArg(clClearKernel, i, sizeof(cl_mem), (void *)&clVelocity[i]);
    }
    clError |= clSetKernelArg(clClearKernel, 2, sizeof(cl_mem), (void *)&clPressure[pressureReadTex]);
    if(!checkCLError(clError, "Failed to set clear kernel arg: ")) return false;
    clError |= clSetKernelArg(clClearKernel, 3, sizeof(cl_mem), (void *)&clDensity);
    if(!checkCLError(clError, "Failed to set clear kernel arg: ")) return false;

    clError = clEnqueueNDRangeKernel(clCommandQueue, clClearKernel, 3, 0, simsize, localWorkSize, 0, NULL, NULL);
    if(!checkCLError(clError, "Failed to run clear kernel: ")) return false;

    return true;
}

bool CLFluidSolver::runCLKernels()
{
    if(clear)
    {
        if(!clearCLBuffers()) return false;
        clear = false;
    }
    if(simulate)
    {


        if(!advect()) return false;

        if(!addForce()) return false;
        forceAdded = staticForce;

        if(!conserveMass()) return false;
    }

    return true;
}

void CLFluidSolver::setMousePosition(QVector3D oldPos, QVector3D newPos)
{

    forceDir = QVector3D((newPos.x() - oldPos.x()) * simsize[0],
                         (newPos.y() - oldPos.y()) * simsize[1],
                         (newPos.z() - oldPos.z()) * simsize[2]);
    mousePosition = QVector3D((newPos.x() * .5f + .5f) * 1.f * simsize[0],
                              (newPos.y() * .5f + .5f) * 1.f * simsize[1],
                              (newPos.z() * .5f + .5f) * 1.f * simsize[2]);
   forceAdded = true;//simulate;
}

void CLFluidSolver::setDT(float t)
{
    dt = min(0.2f, t * 8);
}

bool CLFluidSolver::addForce()
{
    cl_int clError;

    float mPos[4] = {mousePosition.x(), mousePosition.y(), mousePosition.z(), 1.0f};
    float fDir[4] = {forceDir.x(), forceDir.y(), forceDir.z(), 1.0f};
    float up[4]   = {staticUpvec ? upVec.x() : camera->getUpVector().x(),
                     staticUpvec ? upVec.y() : camera->getUpVector().y(),
                     staticUpvec ? upVec.z() : camera->getUpVector().z(),
                     0.f};

    cl_uint f = forceAdded ? 1 : 0;

    size_t localWorkSize[3] = {16, 4, 4};

    clError = clSetKernelArg(clAddForceKernel, 0, sizeof(cl_mem), (void *)&clVelocity[velocityReadTex]);
    if(!checkCLError(clError, "Failed to set addForce kernel arg 0: ")) return false;
    clError = clSetKernelArg(clAddForceKernel, 1, sizeof(cl_float4), (void *)&mPos);
    if(!checkCLError(clError, "Failed to set addForce kernel arg 1: ")) return false;
    clError = clSetKernelArg(clAddForceKernel, 2, sizeof(cl_float4), (void *)&fDir);
    if(!checkCLError(clError, "Failed to set addForce kernel arg 2: ")) return false;
    clError = clSetKernelArg(clAddForceKernel, 3, sizeof(cl_float4), (void *)&up);
    if(!checkCLError(clError, "Failed to set addForce kernel arg 3: ")) return false;
    clError = clSetKernelArg(clAddForceKernel, 4, sizeof(cl_float), (void *)&dt);
    if(!checkCLError(clError, "Failed to set addForce kernel arg 4: ")) return false;
    clError = clSetKernelArg(clAddForceKernel, 5, sizeof(cl_float), (void *)&bouyancy);
    if(!checkCLError(clError, "Failed to set addForce kernel arg 5: ")) return false;
    clError = clSetKernelArg(clAddForceKernel, 6, sizeof(cl_uint), (void *)&f);
    if(!checkCLError(clError, "Failed to set addForce kernel arg 6: ")) return false;

    clError = clEnqueueNDRangeKernel(clCommandQueue, clAddForceKernel, 3, NULL, simsize, localWorkSize, 0, NULL, NULL);
    if(!checkCLError(clError, "Failed to run addForce kernel: ")) return false;
    return true;
}

bool CLFluidSolver::advect()
{
    cl_int clError;

    size_t localWorkSize[3] = {16, 4, 4};
    float dT = dt;

    clError = clSetKernelArg(clAdvectionKernel, 0, sizeof(cl_mem), (void *)&clVelocity[velocityReadTex]);
    if(!checkCLError(clError, "Failed to set advection kernel arg 0: ")) return false;
    clError = clSetKernelArg(clAdvectionKernel, 1, sizeof(cl_mem), (void *)&clVelocity[velocityReadTex]);
    if(!checkCLError(clError, "Failed to set advection kernel arg 1: ")) return false;
    clError = clSetKernelArg(clAdvectionKernel, 2, sizeof(cl_mem),
                             macCormackAdvection ? (void *)&clVelocity[CL_VELOCITY_BUFFERS - 2] : (void *)&clVelocity[velocityWriteTex]);
    if(!checkCLError(clError, "Failed to set advection kernel arg 2: ")) return false;
    clError = clSetKernelArg(clAdvectionKernel, 3, sizeof(cl_float), (void *)&dT);
    if(!checkCLError(clError, "Failed to set advection kernel arg 3: ")) return false;


    clError = clEnqueueNDRangeKernel(clCommandQueue, clAdvectionKernel, 3, NULL, simsize, localWorkSize, 0, NULL, NULL);
    if(!checkCLError(clError, "Failed to run advection kernel: ")) return false;

    if(macCormackAdvection)
    {
        dT = -dT;

        clError = clSetKernelArg(clAdvectionKernel, 0, sizeof(cl_mem), (void *)&clVelocity[velocityReadTex]);
        if(!checkCLError(clError, "Failed to set advection kernel arg 0: ")) return false;
        clError = clSetKernelArg(clAdvectionKernel, 1, sizeof(cl_mem), (void *)&clVelocity[CL_VELOCITY_BUFFERS - 2]);
        if(!checkCLError(clError, "Failed to set advection kernel arg 1: ")) return false;
        clError = clSetKernelArg(clAdvectionKernel, 2, sizeof(cl_mem), (void *)&clVelocity[CL_VELOCITY_BUFFERS - 1]);
        if(!checkCLError(clError, "Failed to set advection kernel arg 2: ")) return false;
        clError = clSetKernelArg(clAdvectionKernel, 3, sizeof(cl_float), (void *)&dT);
        if(!checkCLError(clError, "Failed to set advection kernel arg 3: ")) return false;


        clError = clEnqueueNDRangeKernel(clCommandQueue, clAdvectionKernel, 3, NULL, simsize, localWorkSize, 0, NULL, NULL);
        if(!checkCLError(clError, "Failed to run advection kernel: ")) return false;

        dT = -dT;

        clError = clSetKernelArg(clAdvectionMacCormackKernel, 0, sizeof(cl_mem), (void *)&clVelocity[velocityReadTex]);
        if(!checkCLError(clError, "Failed to set advectionMacCormack kernel arg 0: ")) return false;
        clError = clSetKernelArg(clAdvectionMacCormackKernel, 1, sizeof(cl_mem), (void *)&clVelocity[CL_VELOCITY_BUFFERS - 2]);
        if(!checkCLError(clError, "Failed to set advectionMacCormack kernel arg 1: ")) return false;
        clError = clSetKernelArg(clAdvectionMacCormackKernel, 2, sizeof(cl_mem), (void *)&clVelocity[CL_VELOCITY_BUFFERS - 1]);
        if(!checkCLError(clError, "Failed to set advectionMacCormack kernel arg 2: ")) return false;
        clError = clSetKernelArg(clAdvectionMacCormackKernel, 3, sizeof(cl_mem), (void *)&clVelocity[velocityWriteTex]);
        if(!checkCLError(clError, "Failed to set advectionMacCormack kernel arg 3: ")) return false;
        clError = clSetKernelArg(clAdvectionMacCormackKernel, 4, sizeof(cl_float), (void *)&dT);
        if(!checkCLError(clError, "Failed to set advectionMacCormack kernel arg 4: ")) return false;


        clError = clEnqueueNDRangeKernel(clCommandQueue, clAdvectionMacCormackKernel, 3, NULL, simsize, localWorkSize, 0, NULL, NULL);
        if(!checkCLError(clError, "Failed to run advectionMacCormack kernel: ")) return false;
    }

    std::swap(velocityReadTex, velocityWriteTex);
    return true;
}

bool CLFluidSolver::divergence()
{
    cl_int clError;

    size_t localWorkSize[3] = {16, 4, 4};
    size_t globalWorkSize[3];
    for(int i = 0; i < 3; i++) globalWorkSize[i] = getGlobalWorkSize(i ? simsize[i] : (simsize[i] / 1), localWorkSize[i]);

    clError = clSetKernelArg(clDivergenceKernel, 0, sizeof(cl_mem), (void *)&clVelocity[velocityReadTex]);
    if(!checkCLError(clError, "Failed to set divergence kernel arg 0: ")) return false;
    clError = clSetKernelArg(clDivergenceKernel, 1, sizeof(cl_mem), (void *)&clDivergence);
    if(!checkCLError(clError, "Failed to set divergence kernel arg 1: ")) return false;

    clError = clEnqueueNDRangeKernel(clCommandQueue, clDivergenceKernel, 3, NULL, globalWorkSize, localWorkSize, 0, NULL, NULL);
    if(!checkCLError(clError, "Failed to run divergence kernel: ")) return false;
    return true;
}

bool CLFluidSolver::jacobi()
{
    cl_int clError;
    uint argIdx = 0;

    size_t localWorkSize[3] = {16, 4, 4};
    size_t globalWorkSize[3];
    for(int i = 0; i < 3; i++) globalWorkSize[i] = getGlobalWorkSize(i ? simsize[i] : (simsize[i] / 4), localWorkSize[i]);

    clError = clSetKernelArg(clJacobiKernel, argIdx, sizeof(cl_mem), (void *)&clDivergence);
    if(!checkCLError(clError, tr("Failed to set jacobi kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;
    clError = clSetKernelArg(clJacobiKernel, argIdx, sizeof(cl_mem), (void *)&clPressure[pressureReadTex]);
    if(!checkCLError(clError, tr("Failed to set jacobi kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;
    clError = clSetKernelArg(clJacobiKernel, argIdx, sizeof(cl_mem), (void *)&clPressure[pressureWriteTex]);
    if(!checkCLError(clError, tr("Failed to set jacobi kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;

    clError = clEnqueueNDRangeKernel(clCommandQueue, clJacobiKernel, 3, NULL, globalWorkSize, localWorkSize, 0, NULL, NULL);
    if(!checkCLError(clError, "Failed to run jacobi kernel: ")) return false;

    std::swap(pressureReadTex, pressureWriteTex);
    return true;
}

bool CLFluidSolver::project()
{
    cl_int clError;
    uint argIdx = 0;

    size_t localWorkSize[3] = {16, 4, 4};
    size_t globalWorkSize[3];
    for(int i = 0; i < 3; i++) globalWorkSize[i] = getGlobalWorkSize(i ? simsize[i] : (simsize[i] / 1), localWorkSize[i]);

    clError = clSetKernelArg(clProjectionKernel, argIdx, sizeof(cl_mem), (void *)&clVelocity[velocityReadTex]);
    if(!checkCLError(clError, tr("Failed to set projection kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;
    clError = clSetKernelArg(clProjectionKernel, argIdx, sizeof(cl_mem), (void *)&clDensity);
    if(!checkCLError(clError, tr("Failed to set projection kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;
    clError = clSetKernelArg(clProjectionKernel, argIdx, sizeof(cl_mem), (void *)&clPressure[pressureReadTex]);
    if(!checkCLError(clError, tr("Failed to set projection kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;
    clError = clSetKernelArg(clProjectionKernel, argIdx, sizeof(cl_float), (void *)&damping);
    if(!checkCLError(clError, tr("Failed to set projection kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;

    clError = clEnqueueNDRangeKernel(clCommandQueue, clProjectionKernel, 3, NULL, globalWorkSize, localWorkSize, 0, NULL, NULL);
    if(!checkCLError(clError, "Failed to run projection kernel: ")) return false;
    return true;
}


bool CLFluidSolver::conserveMass()
{
    if(!divergence()) return false;
    for(int i = 0; i < jacobiSteps; i++)
        if(!jacobi()) return false;

    if(!project()) return false;
    return true;
}

bool CLFluidSolver::draw()
{
    glFinish();
//    clFinish(clCommandQueue);
//    QElapsedTimer t;
//    t.start();
//    for(int i = 0; i < 100; i++)
//    {
    cl_int clError;
    uint argIdx = 0;

    clError = clEnqueueAcquireGLObjects(clCommandQueue, 1, &glTexture, 0, NULL, NULL);
    if(!checkCLError(clError, "Failed to acquire gl texture: ")) return false;

    size_t localWorkSize[3] = {64, 4, 1};
    size_t globalWorkSize[3];
    globalWorkSize[0] = getGlobalWorkSize(displaywidth, localWorkSize[0]);
    globalWorkSize[1] = getGlobalWorkSize(displayheight, localWorkSize[1]);
    globalWorkSize[2] = 1;

    mat4 mat;
    QMatrix4x4 viewMatrix = QMatrix4x4();
    viewMatrix.rotate(camera->getRotation().conjugate());
    viewMatrix.translate(-camera->getPosition());

    for(int i = 0; i < 4; i++) {
        mat.r0.s[i] = viewMatrix.row(i).x();
        mat.r1.s[i] = viewMatrix.row(i).y();
        mat.r2.s[i] = viewMatrix.row(i).z();
        mat.r3.s[i] = viewMatrix.row(i).w();
    }

    cl_float rxyscale = camera->getPosition().length() / (float)min(displaywidth, displayheight);

    float c0[4] = {color0.x(), color0.y(), color0.z(), color0.w()};
    float c1[4] = {color1.x(), color1.y(), color1.z(), color1.w()};
    float bg[4] = {bgcolor.x(), bgcolor.y(), bgcolor.z(), bgcolor.w()};

    clError = clSetKernelArg(clDrawKernel, argIdx, sizeof(cl_mem),    (void *)&clDensity);
//    clError = clSetKernelArg(clDrawKernel, argIdx, sizeof(cl_mem),    (void *)&clVelocity[velocityReadTex]);
    if(!checkCLError(clError, tr("Failed to set draw kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;
    clError = clSetKernelArg(clDrawKernel, argIdx, sizeof(cl_mem),    (void *)&glTexture);
    if(!checkCLError(clError, tr("Failed to set draw kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;
    clError = clSetKernelArg(clDrawKernel, argIdx, sizeof(mat4),      (void *)&mat);
    if(!checkCLError(clError, tr("Failed to set draw kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;
    clError = clSetKernelArg(clDrawKernel, argIdx, sizeof(cl_float),  (void *)&rxyscale);
    if(!checkCLError(clError, tr("Failed to set draw kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;
    clError = clSetKernelArg(clDrawKernel, argIdx, sizeof(cl_uint),   (void *)&mip);
    if(!checkCLError(clError, tr("Failed to set draw kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;
    clError = clSetKernelArg(clDrawKernel, argIdx, sizeof(cl_float4), (void *)&c0);
    if(!checkCLError(clError, tr("Failed to set draw kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;
    clError = clSetKernelArg(clDrawKernel, argIdx, sizeof(cl_float4), (void *)&c1);
    if(!checkCLError(clError, tr("Failed to set draw kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;
    clError = clSetKernelArg(clDrawKernel, argIdx, sizeof(cl_float4), (void *)&bg);
    if(!checkCLError(clError, tr("Failed to set draw kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;

    clError = clEnqueueNDRangeKernel(clCommandQueue, clDrawKernel, 2, NULL, globalWorkSize, localWorkSize, 0, NULL, NULL);
    if(!checkCLError(clError, "Failed to run draw kernel: ")) return false;

    clError = clEnqueueReleaseGLObjects(clCommandQueue, 1, &glTexture, 0, NULL, NULL);
    if(!checkCLError(clError, "Failed to release gl texture: ")) return false;

//        }
//        clFinish(clCommandQueue);
//        int ms = t.elapsed();
//        qDebug() << (float)ms;
    clFinish(clCommandQueue);
    return true;
}

bool CLFluidSolver::rotateData(RotationDir dir, QQuaternion r)
{
    cl_int clError;
    uint argIdx = 0;

    size_t localWorkSize[3] = {16, 16, 1};

    QVector3D halfsize = .5f * QVector3D(simsize[0], simsize[1], simsize[2]);
    mousePosition -= halfsize;
    mousePosition = r.conjugate().rotatedVector(mousePosition);
    mousePosition += halfsize;
    forceDir = r.conjugate().rotatedVector(forceDir);
    upVec = r.conjugate().rotatedVector(upVec);

    clError = clSetKernelArg(clRotateKernel[dir], argIdx, sizeof(cl_mem), (void *)&clVelocity[velocityReadTex]);
    if(!checkCLError(clError, tr("Failed to set rotation kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;
    clError = clSetKernelArg(clRotateKernel[dir], argIdx, sizeof(cl_mem), (void *)&clVelocity[velocityWriteTex]);
    if(!checkCLError(clError, tr("Failed to set rotation kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;
    clError = clSetKernelArg(clRotateKernel[dir], argIdx, sizeof(cl_mem), (void *)&clDensity);
    if(!checkCLError(clError, tr("Failed to set rotation kernel arg %1: ").arg(argIdx))) return false;
    argIdx++;

    clError = clEnqueueNDRangeKernel(clCommandQueue, clRotateKernel[dir], 3, NULL, simsize, localWorkSize, 0, NULL, NULL);
    if(!checkCLError(clError, "Failed to run rotation kernel: ")) return false;


    std::swap(velocityReadTex, velocityWriteTex);
    return true;
}

void CLFluidSolver::setStaticForce(bool val)
{
    staticForce = val;
}

void CLFluidSolver::setMacCormack(bool val)
{
    macCormackAdvection = val;
}

void CLFluidSolver::setMip(bool val)
{
    mip = val;
}

void CLFluidSolver::setSimulate(bool val)
{
    simulate = val;
}

void CLFluidSolver::setClear()
{
    clear = true;
}

void CLFluidSolver::setJacobi(int val)
{
    jacobiSteps = val;
}

void CLFluidSolver::setDamping(double val)
{
    damping = 1.0f - (float)val * 0.01f;
}

void CLFluidSolver::setBouyancy(double val)
{
    bouyancy = val;
}

void CLFluidSolver::setStaticUpvec(bool val)
{
    staticUpvec = val;
}


void CLFluidSolver::setColor(QVector4D c0, QVector4D c1, QVector4D bg)
{
    color0 = c0;
    color1 = c1;
    bgcolor = bg;
}

bool CLFluidSolver::checkCLError(cl_int err, QString msg)
{
    if(err == CL_SUCCESS) return true;

    QString errString;

    switch(err)
    {
#define CL_ERROR(x) case (x): errString = tr("%1 %2 (%3)").arg(msg).arg(#x).arg(err); break;// qDebug() << msg << #x; break;
        //CL_ERROR(CL_SUCCESS);
        CL_ERROR(CL_DEVICE_NOT_FOUND);
        CL_ERROR(CL_DEVICE_NOT_AVAILABLE);
        CL_ERROR(CL_COMPILER_NOT_AVAILABLE);
        CL_ERROR(CL_MEM_OBJECT_ALLOCATION_FAILURE);
        CL_ERROR(CL_OUT_OF_RESOURCES);
        CL_ERROR(CL_OUT_OF_HOST_MEMORY);
        CL_ERROR(CL_PROFILING_INFO_NOT_AVAILABLE);
        CL_ERROR(CL_MEM_COPY_OVERLAP);
        CL_ERROR(CL_IMAGE_FORMAT_MISMATCH);
        CL_ERROR(CL_IMAGE_FORMAT_NOT_SUPPORTED);
        CL_ERROR(CL_BUILD_PROGRAM_FAILURE);
        CL_ERROR(CL_MAP_FAILURE);
        CL_ERROR(CL_INVALID_VALUE);
        CL_ERROR(CL_INVALID_DEVICE_TYPE);
        CL_ERROR(CL_INVALID_PLATFORM);
        CL_ERROR(CL_INVALID_DEVICE);
        CL_ERROR(CL_INVALID_CONTEXT);
        CL_ERROR(CL_INVALID_QUEUE_PROPERTIES);
        CL_ERROR(CL_INVALID_COMMAND_QUEUE);
        CL_ERROR(CL_INVALID_HOST_PTR);
        CL_ERROR(CL_INVALID_MEM_OBJECT);
        CL_ERROR(CL_INVALID_IMAGE_FORMAT_DESCRIPTOR);
        CL_ERROR(CL_INVALID_IMAGE_SIZE);
        CL_ERROR(CL_INVALID_SAMPLER);
        CL_ERROR(CL_INVALID_BINARY);
        CL_ERROR(CL_INVALID_BUILD_OPTIONS);
        CL_ERROR(CL_INVALID_PROGRAM);
        CL_ERROR(CL_INVALID_PROGRAM_EXECUTABLE);
        CL_ERROR(CL_INVALID_KERNEL_NAME);
        CL_ERROR(CL_INVALID_KERNEL_DEFINITION);
        CL_ERROR(CL_INVALID_KERNEL);
        CL_ERROR(CL_INVALID_ARG_INDEX);
        CL_ERROR(CL_INVALID_ARG_VALUE);
        CL_ERROR(CL_INVALID_ARG_SIZE);
        CL_ERROR(CL_INVALID_KERNEL_ARGS);
        CL_ERROR(CL_INVALID_WORK_DIMENSION);
        CL_ERROR(CL_INVALID_WORK_GROUP_SIZE);
        CL_ERROR(CL_INVALID_WORK_ITEM_SIZE);
        CL_ERROR(CL_INVALID_GLOBAL_OFFSET);
        CL_ERROR(CL_INVALID_EVENT_WAIT_LIST);
        CL_ERROR(CL_INVALID_EVENT);
        CL_ERROR(CL_INVALID_OPERATION);
        CL_ERROR(CL_INVALID_GL_OBJECT);
        CL_ERROR(CL_INVALID_BUFFER_SIZE);
        CL_ERROR(CL_INVALID_MIP_LEVEL);
#undef CL_ERROR
    default:
            errString = tr("%1 Unknown error code").arg(msg); break;//qDebug() << msg << "Unknown error code";
    }

    emit clErrorSignal(errString);

    return false;
}

bool CLFluidSolver::printBuildLog(cl_program Program, cl_device_id Device)
{
    cl_build_status buildStatus;
    clGetProgramBuildInfo(Program, Device, CL_PROGRAM_BUILD_STATUS, sizeof(cl_build_status), &buildStatus, NULL);
    if(buildStatus == CL_SUCCESS)
        return true;

    //there were some errors.
    char* buildLog;
    size_t logSize;
    clGetProgramBuildInfo(Program, Device, CL_PROGRAM_BUILD_LOG, 0, NULL, &logSize);
    buildLog = new char[logSize + 1];

    clGetProgramBuildInfo(Program, Device, CL_PROGRAM_BUILD_LOG, logSize, buildLog, NULL);
    buildLog[logSize] = '\0';

    qDebug() << tr("There were build errors:");
    qDebug() << buildLog;
    emit clErrorSignal(tr("There were build errors: %1").arg(buildLog));

    delete [] buildLog;

    return false;
}

bool CLFluidSolver::loadProgram(const char* Path, char** pSource, size_t* SourceSize)
{
    FILE* pFileStream = NULL;

    // open the OpenCL source code file
    if(fopen_s(&pFileStream, Path, "rb") != 0)
    {
//        qDebug() << "File not found: " << Path;
        emit clErrorSignal(tr("File not found: %1").arg(Path));
        return false;
    }

    //get the length of the source code
    fseek(pFileStream, 0, SEEK_END);
    *SourceSize = ftell(pFileStream);
    fseek(pFileStream, 0, SEEK_SET);

    *pSource = new char[*SourceSize + 1];
    fread(*pSource, *SourceSize, 1, pFileStream);
    fclose(pFileStream);
    (*pSource)[*SourceSize] = '\0';

    return true;
}

size_t CLFluidSolver::getGlobalWorkSize(size_t DataSize, size_t LocalWorkSize)
{
    size_t r = DataSize % LocalWorkSize;
//    return r ? DataSize + LocalWorkSize - r : DataSize;
    if(r == 0)
    {
        return DataSize;
    }
    else
    {
        return DataSize + LocalWorkSize - r;
    }
}

void CLFluidSolver::setSimSize(int val)
{
//    destroyCLBuffers();
    destroyCLKernels();
    destroyCLBuffers();
    for(int i = 0; i < 3; i++) simsize[i] = 64 * (val + 1);
//    createCLBuffers();
    createCLKernels();
    createCLBuffers();
}
