// Keep GLEW macros away from Qt's OpenGL headers and function wrappers.
#include <GL/glew.h>

namespace Milk {
const char *initializeGlew()
{
    glewExperimental = GL_TRUE;
    const GLenum status = glewInit();
    if (status != GLEW_OK)
        return reinterpret_cast<const char *>(glewGetErrorString(status));
    if (!GLEW_VERSION_3_3 || !glGenSamplers || !glBindSampler || !glSamplerParameteri)
        return "OpenGL 3.3 sampler functions are unavailable.";
    return nullptr;
}
}
