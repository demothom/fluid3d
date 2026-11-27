# fluid3d

Legacy 3D fluid simulation application, recovered from the supplied source and binary archives. The code combines a Qt desktop UI, OpenGL rendering, and an OpenCL fluid solver. This project has not been built or run as part of its setup.

## Contents

- `src/` — C++ sources, Qt Creator qmake project (`3DFluid.pro`), OpenCL kernel (`fluid.cl`), GLSL shaders, and Qt resources.
- `bin/` — original executable and runtime DLLs are preserved locally but intentionally excluded from Git (`.gitignore`).

## Legacy technology

- The UI uses Qt Widgets APIs, including `QMainWindow` and `QGLWidget`.
- The renderer uses OpenGL and GLSL; the solver uses OpenCL and includes OpenCL/OpenGL sharing support.
- The qmake project was created in 2013. It references GLEW and hard-coded NVIDIA CUDA 5.0 Win32 OpenCL include/library paths, so its build settings are not portable as-is.
- The source expects Qt development tools and libraries. `qmake` was not found on `PATH` when this project was prepared; Qt may still be installed elsewhere.