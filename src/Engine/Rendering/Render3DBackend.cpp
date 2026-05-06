#include "Engine/Rendering/Render3DBackend.h"

#include "Engine/Core/Logging/Log.h"

#include <string>

namespace Engine
{
    namespace
    {
        constexpr const char* kLogCategory = "Render3DBackend";

        std::string ReadShaderLog(const OpenGLFunctions& gl,
                                  GLuint shader)
        {
            GLint logLength = 0;
            gl.GetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
            if (logLength <= 1)
            {
                return {};
            }

            std::string log(static_cast<std::size_t>(logLength), '\0');
            gl.GetShaderInfoLog(shader, logLength, nullptr, log.data());
            return log;
        }

        std::string ReadProgramLog(const OpenGLFunctions& gl,
                                   GLuint program)
        {
            GLint logLength = 0;
            gl.GetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
            if (logLength <= 1)
            {
                return {};
            }

            std::string log(static_cast<std::size_t>(logLength), '\0');
            gl.GetProgramInfoLog(program, logLength, nullptr, log.data());
            return log;
        }
    }

    Render3DBackend::~Render3DBackend()
    {
        Shutdown();
    }

    bool Render3DBackend::Initialize()
    {
        Shutdown();

        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

        m_hiddenWindow = SDL_CreateWindow(
            "dungeongame_render3d_backend",
            SDL_WINDOWPOS_UNDEFINED,
            SDL_WINDOWPOS_UNDEFINED,
            1,
            1,
            SDL_WINDOW_HIDDEN | SDL_WINDOW_OPENGL
        );

        if (!m_hiddenWindow)
        {
            Log::Error(kLogCategory,
                       "Failed to create hidden OpenGL window: %s",
                       SDL_GetError());
            Shutdown();
            return false;
        }

        m_context = SDL_GL_CreateContext(m_hiddenWindow);
        if (!m_context)
        {
            Log::Error(kLogCategory,
                       "Failed to create OpenGL context: %s",
                       SDL_GetError());
            Shutdown();
            return false;
        }

        if (SDL_GL_MakeCurrent(m_hiddenWindow, m_context) != 0)
        {
            Log::Error(kLogCategory,
                       "Failed to activate OpenGL context: %s",
                       SDL_GetError());
            Shutdown();
            return false;
        }

        if (!m_gl.Load())
        {
            Log::Error(kLogCategory,
                       "Failed to load required OpenGL shader entry points.");
            Shutdown();
            return false;
        }

        const GLubyte* version = glGetString(GL_VERSION);
        const GLubyte* glslVersion = glGetString(GL_SHADING_LANGUAGE_VERSION);
        if (!version || !glslVersion)
        {
            Log::Error(kLogCategory,
                       "OpenGL context did not report valid version strings.");
            Shutdown();
            return false;
        }

        if (!RunShaderSmokeTest())
        {
            Shutdown();
            return false;
        }

        m_ready = true;
        Log::Info(kLogCategory,
                  "OpenGL backend ready. GL=%s GLSL=%s",
                  reinterpret_cast<const char*>(version),
                  reinterpret_cast<const char*>(glslVersion));
        return true;
    }

    void Render3DBackend::Shutdown()
    {
        m_ready = false;

        if (m_context)
        {
            SDL_GL_DeleteContext(m_context);
            m_context = nullptr;
        }

        if (m_hiddenWindow)
        {
            SDL_DestroyWindow(m_hiddenWindow);
            m_hiddenWindow = nullptr;
        }
    }

    bool Render3DBackend::MakeCurrent() const
    {
        if (!m_hiddenWindow || !m_context)
        {
            return false;
        }

        return SDL_GL_MakeCurrent(m_hiddenWindow, m_context) == 0;
    }

    bool Render3DBackend::RunShaderSmokeTest()
    {
        static constexpr const char* kVertexShader =
            "#version 330 core\n"
            "layout(location = 0) in vec3 aPosition;\n"
            "void main()\n"
            "{\n"
            "    gl_Position = vec4(aPosition, 1.0);\n"
            "}\n";

        static constexpr const char* kFragmentShader =
            "#version 330 core\n"
            "out vec4 FragColor;\n"
            "void main()\n"
            "{\n"
            "    FragColor = vec4(1.0, 1.0, 1.0, 1.0);\n"
            "}\n";

        GLuint vertexShader = 0;
        GLuint fragmentShader = 0;

        if (!CompileShader(GL_VERTEX_SHADER, kVertexShader, vertexShader) ||
            !CompileShader(GL_FRAGMENT_SHADER, kFragmentShader, fragmentShader))
        {
            if (vertexShader != 0)
            {
                m_gl.DeleteShader(vertexShader);
            }
            if (fragmentShader != 0)
            {
                m_gl.DeleteShader(fragmentShader);
            }
            return false;
        }

        GLuint program = m_gl.CreateProgram();
        m_gl.AttachShader(program, vertexShader);
        m_gl.AttachShader(program, fragmentShader);
        m_gl.LinkProgram(program);

        GLint linkStatus = GL_FALSE;
        m_gl.GetProgramiv(program, GL_LINK_STATUS, &linkStatus);

        m_gl.DeleteShader(vertexShader);
        m_gl.DeleteShader(fragmentShader);

        if (linkStatus != GL_TRUE)
        {
            const std::string log = ReadProgramLog(m_gl, program);
            Log::Error(kLogCategory,
                       "3D backend shader link test failed: %s",
                       log.c_str());
            m_gl.DeleteProgram(program);
            return false;
        }

        m_gl.DeleteProgram(program);
        Log::Info(kLogCategory, "3D backend shader smoke test passed.");
        return true;
    }

    bool Render3DBackend::CompileShader(GLenum shaderType,
                                        const char* source,
                                        GLuint& outShader) const
    {
        outShader = m_gl.CreateShader(shaderType);
        m_gl.ShaderSource(outShader, 1, &source, nullptr);
        m_gl.CompileShader(outShader);

        GLint compileStatus = GL_FALSE;
        m_gl.GetShaderiv(outShader, GL_COMPILE_STATUS, &compileStatus);
        if (compileStatus == GL_TRUE)
        {
            return true;
        }

        const std::string log = ReadShaderLog(m_gl, outShader);
        Log::Error(kLogCategory,
                   "3D backend shader compile failed: %s",
                   log.c_str());
        m_gl.DeleteShader(outShader);
        outShader = 0;
        return false;
    }
}