#pragma once
#include <GLES3/gl3.h>

namespace fps {

// Compiles and links; returns 0 and logs the driver message on failure.
GLuint buildProgram(const char* vertexSource, const char* fragmentSource);

}  // namespace fps
