#pragma once

#include <SDL2/SDL.h>

#include "Engine/Rendering/OpenGLFunctions.h"

namespace Engine
{
    class Render3DBackend
    {
    public:
        Render3DBackend() = default;
        ~Render3DBackend();

        bool Initialize();
        void Shutdown();

        bool IsReady() const { return m_ready; }
        bool MakeCurrent() const;

        const OpenGLFunctions& GetFunctions() const { return m_gl; }

    private:
        bool RunShaderSmokeTest();
        bool CompileShader(GLenum shaderType,
                           const char* source,
                           GLuint& outShader) const;

    private:
        SDL_Window* m_hiddenWindow = nullptr;
        SDL_GLContext m_context = nullptr;
        OpenGLFunctions m_gl;
        bool m_ready = false;
    };
}