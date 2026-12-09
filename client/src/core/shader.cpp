#include "shader.h"

#include "glinit.h"

#include <stdexcept>
#include <string>
#include <vector>

namespace {
GLint uniformLocation(GLuint program, const char* name) {
    return glGetUniformLocation(program, name);
}

std::string shaderLog(GLuint shader) {
    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);

    if (length <= 1) {
        return {};
    }

    std::vector<GLchar> buffer(static_cast<std::size_t>(length), '\0');
    GLsizei written = 0;
    glGetShaderInfoLog(shader, length, &written, buffer.data());
    return std::string(buffer.data(), static_cast<std::size_t>(written));
}

std::string programLog(GLuint program) {
    GLint length = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);

    if (length <= 1) {
        return {};
    }

    std::vector<GLchar> buffer(static_cast<std::size_t>(length), '\0');
    GLsizei written = 0;
    glGetProgramInfoLog(program, length, &written, buffer.data());
    return std::string(buffer.data(), static_cast<std::size_t>(written));
}

GLuint compileShader(GLenum type, const char* source, const char* name) {
    const GLuint shader = glCreateShader(type);
    if (shader == 0) {
        throw std::runtime_error(std::string("Could not create ") + name);
    }

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint compiled = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        const std::string log = shaderLog(shader);
        glDeleteShader(shader);
        throw std::runtime_error(std::string(name) + " compilation failed:\n" + log);
    }

    return shader;
}
}

Shader::Shader(const char* vertexSource, const char* fragmentSource) {
    GLuint vertexShader = 0;
    GLuint fragmentShader = 0;

    try {
        vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource, "Vertex shader");
        fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource, "Fragment shader");

        programId_ = glCreateProgram();
        if (programId_ == 0) {
            throw std::runtime_error("Could not create shader program");
        }

        glAttachShader(programId_, vertexShader);
        glAttachShader(programId_, fragmentShader);
        glLinkProgram(programId_);

        GLint linked = 0;
        glGetProgramiv(programId_, GL_LINK_STATUS, &linked);
        if (!linked) {
            throw std::runtime_error("Shader program linking failed:\n" + programLog(programId_));
        }
    } catch (...) {
        if (vertexShader != 0) {
            glDeleteShader(vertexShader);
        }
        if (fragmentShader != 0) {
            glDeleteShader(fragmentShader);
        }
        if (programId_ != 0) {
            glDeleteProgram(programId_);
            programId_ = 0;
        }
        throw;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

Shader::~Shader() {
    if (programId_ != 0) {
        glDeleteProgram(programId_);
    }
}

void Shader::use() const {
    glUseProgram(programId_);
}

void Shader::setFloat(const char* name, float value) const {
    const GLint location = uniformLocation(programId_, name);
    if (location != -1) {
        glUniform1f(location, value);
    }
}

void Shader::setInt(const char* name, int value) const {
    const GLint location = uniformLocation(programId_, name);
    if (location != -1) {
        glUniform1i(location, value);
    }
}

void Shader::setVec2(const char* name, float x, float y) const {
    const GLint location = uniformLocation(programId_, name);
    if (location != -1) {
        glUniform2f(location, x, y);
    }
}

void Shader::setVec3(const char* name, float x, float y, float z) const {
    const GLint location = uniformLocation(programId_, name);
    if (location != -1) {
        glUniform3f(location, x, y, z);
    }
}

void Shader::setVec4(const char* name, float x, float y, float z, float w) const {
    const GLint location = uniformLocation(programId_, name);
    if (location != -1) {
        glUniform4f(location, x, y, z, w);
    }
}

void Shader::setMat4(const char* name, const float* values) const {
    const GLint location = uniformLocation(programId_, name);
    if (location != -1) {
        glUniformMatrix4fv(location, 1, GL_FALSE, values);
    }
}

unsigned int Shader::id() const noexcept {
    return programId_;
}
