#include "glinit.h"

#include <stdexcept>
#include <string>

PFNWGLCREATECONTEXTATTRIBSARBPROC wglCreateContextAttribsARB = nullptr;

PFNGLCREATESHADERPROC glCreateShader = nullptr;
PFNGLSHADERSOURCEPROC glShaderSource = nullptr;
PFNGLCOMPILESHADERPROC glCompileShader = nullptr;
PFNGLGETSHADERIVPROC glGetShaderiv = nullptr;
PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog = nullptr;
PFNGLDELETESHADERPROC glDeleteShader = nullptr;
PFNGLCREATEPROGRAMPROC glCreateProgram = nullptr;
PFNGLATTACHSHADERPROC glAttachShader = nullptr;
PFNGLLINKPROGRAMPROC glLinkProgram = nullptr;
PFNGLGETPROGRAMIVPROC glGetProgramiv = nullptr;
PFNGLGETPROGRAMINFOLOGPROC glGetProgramInfoLog = nullptr;
PFNGLDELETEPROGRAMPROC glDeleteProgram = nullptr;
PFNGLUSEPROGRAMPROC glUseProgram = nullptr;
PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation = nullptr;
PFNGLUNIFORM1FPROC glUniform1f = nullptr;
PFNGLUNIFORM2FPROC glUniform2f = nullptr;
PFNGLUNIFORM3FPROC glUniform3f = nullptr;
PFNGLUNIFORM4FPROC glUniform4f = nullptr;
PFNGLUNIFORM1IPROC glUniform1i = nullptr;
PFNGLUNIFORMMATRIX4FVPROC glUniformMatrix4fv = nullptr;

PFNGLGENBUFFERSPROC glGenBuffers = nullptr;
PFNGLBINDBUFFERPROC glBindBuffer = nullptr;
PFNGLBUFFERDATAPROC glBufferData = nullptr;
PFNGLDELETEBUFFERSPROC glDeleteBuffers = nullptr;
PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray = nullptr;
PFNGLVERTEXATTRIBPOINTERPROC glVertexAttribPointer = nullptr;
PFNGLGENVERTEXARRAYSPROC glGenVertexArrays = nullptr;
PFNGLBINDVERTEXARRAYPROC glBindVertexArray = nullptr;
PFNGLDELETEVERTEXARRAYSPROC glDeleteVertexArrays = nullptr;
PFNGLACTIVETEXTUREPROC glActiveTexture = nullptr;
PFNGLGENERATEMIPMAPPROC glGenerateMipmap = nullptr;

namespace {
template <typename Function>
Function loadFunction(const char* name) {
    const PROC address = wglGetProcAddress(name);
    if (address == nullptr) {
        throw std::runtime_error(std::string("OpenGL function is unavailable: ") + name);
    }

    return reinterpret_cast<Function>(address);
}
}

void initializeOpenGLFunctions() {
    wglCreateContextAttribsARB = loadFunction<PFNWGLCREATECONTEXTATTRIBSARBPROC>(
        "wglCreateContextAttribsARB");

    glCreateShader = loadFunction<PFNGLCREATESHADERPROC>("glCreateShader");
    glShaderSource = loadFunction<PFNGLSHADERSOURCEPROC>("glShaderSource");
    glCompileShader = loadFunction<PFNGLCOMPILESHADERPROC>("glCompileShader");
    glGetShaderiv = loadFunction<PFNGLGETSHADERIVPROC>("glGetShaderiv");
    glGetShaderInfoLog = loadFunction<PFNGLGETSHADERINFOLOGPROC>("glGetShaderInfoLog");
    glDeleteShader = loadFunction<PFNGLDELETESHADERPROC>("glDeleteShader");
    glCreateProgram = loadFunction<PFNGLCREATEPROGRAMPROC>("glCreateProgram");
    glAttachShader = loadFunction<PFNGLATTACHSHADERPROC>("glAttachShader");
    glLinkProgram = loadFunction<PFNGLLINKPROGRAMPROC>("glLinkProgram");
    glGetProgramiv = loadFunction<PFNGLGETPROGRAMIVPROC>("glGetProgramiv");
    glGetProgramInfoLog = loadFunction<PFNGLGETPROGRAMINFOLOGPROC>("glGetProgramInfoLog");
    glDeleteProgram = loadFunction<PFNGLDELETEPROGRAMPROC>("glDeleteProgram");
    glUseProgram = loadFunction<PFNGLUSEPROGRAMPROC>("glUseProgram");
    glGetUniformLocation = loadFunction<PFNGLGETUNIFORMLOCATIONPROC>("glGetUniformLocation");
    glUniform1f = loadFunction<PFNGLUNIFORM1FPROC>("glUniform1f");
    glUniform2f = loadFunction<PFNGLUNIFORM2FPROC>("glUniform2f");
    glUniform3f = loadFunction<PFNGLUNIFORM3FPROC>("glUniform3f");
    glUniform4f = loadFunction<PFNGLUNIFORM4FPROC>("glUniform4f");
    glUniform1i = loadFunction<PFNGLUNIFORM1IPROC>("glUniform1i");
    glUniformMatrix4fv = loadFunction<PFNGLUNIFORMMATRIX4FVPROC>("glUniformMatrix4fv");

    glGenBuffers = loadFunction<PFNGLGENBUFFERSPROC>("glGenBuffers");
    glBindBuffer = loadFunction<PFNGLBINDBUFFERPROC>("glBindBuffer");
    glBufferData = loadFunction<PFNGLBUFFERDATAPROC>("glBufferData");
    glDeleteBuffers = loadFunction<PFNGLDELETEBUFFERSPROC>("glDeleteBuffers");
    glEnableVertexAttribArray = loadFunction<PFNGLENABLEVERTEXATTRIBARRAYPROC>(
        "glEnableVertexAttribArray");
    glVertexAttribPointer = loadFunction<PFNGLVERTEXATTRIBPOINTERPROC>("glVertexAttribPointer");
    glGenVertexArrays = loadFunction<PFNGLGENVERTEXARRAYSPROC>("glGenVertexArrays");
    glBindVertexArray = loadFunction<PFNGLBINDVERTEXARRAYPROC>("glBindVertexArray");
    glDeleteVertexArrays = loadFunction<PFNGLDELETEVERTEXARRAYSPROC>("glDeleteVertexArrays");
    glActiveTexture = loadFunction<PFNGLACTIVETEXTUREPROC>("glActiveTexture");
    glGenerateMipmap = loadFunction<PFNGLGENERATEMIPMAPPROC>("glGenerateMipmap");
}
