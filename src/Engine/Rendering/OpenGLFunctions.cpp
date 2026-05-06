#include "Engine/Rendering/OpenGLFunctions.h"

namespace Engine
{
    namespace
    {
        template <typename T>
        bool LoadProc(T& destination, const char* name)
        {
            destination = reinterpret_cast<T>(SDL_GL_GetProcAddress(name));
            return destination != nullptr;
        }
    }

    bool OpenGLFunctions::Load()
    {
        return LoadProc(CreateShader, "glCreateShader") &&
               LoadProc(ShaderSource, "glShaderSource") &&
               LoadProc(CompileShader, "glCompileShader") &&
               LoadProc(GetShaderiv, "glGetShaderiv") &&
               LoadProc(GetShaderInfoLog, "glGetShaderInfoLog") &&
               LoadProc(DeleteShader, "glDeleteShader") &&
               LoadProc(CreateProgram, "glCreateProgram") &&
               LoadProc(AttachShader, "glAttachShader") &&
               LoadProc(LinkProgram, "glLinkProgram") &&
               LoadProc(GetProgramiv, "glGetProgramiv") &&
               LoadProc(GetProgramInfoLog, "glGetProgramInfoLog") &&
               LoadProc(DeleteProgram, "glDeleteProgram") &&
               LoadProc(UseProgram, "glUseProgram") &&
               LoadProc(GetUniformLocation, "glGetUniformLocation") &&
               LoadProc(UniformMatrix4fv, "glUniformMatrix4fv");
    }
}