#include "ECS/Systems/Render3DSystem.h"

#include "ECS/Components\StaticModelComponent.h"
#include "ECS/Components\Transform3DComponent.h"

#include "Engine/Core/Logging/Log.h"
#include "Engine/Rendering/Camera3D.h"
#include "Engine/Rendering/Render3DBackend.h"
#include "Game/System/SystemLoader/SystemLoader.h"
#include "Engine/Resources/ModelAsset.h"

namespace ECS
{
    namespace
    {
        constexpr const char* kLogCategory = "Render3DSystem";
        constexpr const char* kVertexShader =
            "#version 330 core\n"
            "uniform mat4 uViewProjection;\n"
            "uniform mat4 uModel;\n"
            "layout(location = 0) in vec3 aPosition;\n"
            "void main()\n"
            "{\n"
            "    gl_Position = uViewProjection * uModel * vec4(aPosition, 1.0);\n"
            "}\n";

        constexpr const char* kFragmentShader =
            "#version 330 core\n"
            "out vec4 FragColor;\n"
            "void main()\n"
            "{\n"
            "    FragColor = vec4(0.85, 0.85, 0.9, 1.0);\n"
            "}\n";
    }

    Render3DSystem::Render3DSystem()
        : System(SystemPhase::Render)
    {
    }

    void Render3DSystem::Update(EntityRegistry& registry,
                                ComponentManager& components,
                                float)
    {
        if (!m_backend || !m_camera || !m_systemLoader || !m_backend->IsReady())
        {
            return;
        }

        if (!EnsureProgram())
        {
            return;
        }

        if (!m_backend->MakeCurrent())
        {
            Log::Error(kLogCategory, "Failed to activate 3D backend context.");
            return;
        }

        const auto& gl = m_backend->GetFunctions();
        gl.UseProgram(m_program);

        const Engine::Mat4 viewProjection =
            m_camera->GetProjectionMatrix() * m_camera->GetViewMatrix();
        gl.UniformMatrix4fv(m_viewProjectionLocation,
                            1,
                            GL_FALSE,
                            viewProjection.Data());

        std::size_t drawableCount = 0;
        components.ForEach<StaticModelComponent>(
            [&](Entity entity, StaticModelComponent& modelComponent)
            {
                if (!registry.IsAlive(entity) || !modelComponent.visible)
                {
                    return;
                }

                if (!components.Has<Transform3DComponent>(entity))
                {
                    return;
                }

                const Game::ModelAsset* modelAsset = GetOrLoadModel(modelComponent.modelPath);
                if (!modelAsset)
                {
                    return;
                }

                const Engine::Mat4 modelMatrix = BuildModelMatrix(entity, components);
                gl.UniformMatrix4fv(m_modelLocation,
                                    1,
                                    GL_FALSE,
                                    modelMatrix.Data());
                ++drawableCount;
            });

        if (drawableCount != m_lastDrawableCount)
        {
            Log::Info(kLogCategory,
                      "Prepared %zu 3D drawables for the render pass.",
                      drawableCount);
            m_lastDrawableCount = drawableCount;
        }

        gl.UseProgram(0);
    }

    bool Render3DSystem::EnsureProgram()
    {
        if (m_program != 0)
        {
            return true;
        }

        if (!m_backend->MakeCurrent())
        {
            Log::Error(kLogCategory, "Failed to activate 3D backend context for shader creation.");
            return false;
        }

        const auto& gl = m_backend->GetFunctions();

        const auto compileShader = [&](GLenum shaderType, const char* source, unsigned int& outShader) -> bool
        {
            outShader = gl.CreateShader(shaderType);
            gl.ShaderSource(outShader, 1, &source, nullptr);
            gl.CompileShader(outShader);

            GLint status = GL_FALSE;
            gl.GetShaderiv(outShader, GL_COMPILE_STATUS, &status);
            if (status == GL_TRUE)
            {
                return true;
            }

            GLint logLength = 0;
            gl.GetShaderiv(outShader, GL_INFO_LOG_LENGTH, &logLength);
            std::string log(static_cast<std::size_t>(logLength > 0 ? logLength : 1), '\0');
            gl.GetShaderInfoLog(outShader, logLength, nullptr, log.data());
            Log::Error(kLogCategory, "Failed to compile Render3D shader: %s", log.c_str());
            gl.DeleteShader(outShader);
            outShader = 0;
            return false;
        };

        unsigned int vertexShader = 0;
        unsigned int fragmentShader = 0;
        if (!compileShader(GL_VERTEX_SHADER, kVertexShader, vertexShader) ||
            !compileShader(GL_FRAGMENT_SHADER, kFragmentShader, fragmentShader))
        {
            return false;
        }

        m_program = gl.CreateProgram();
        gl.AttachShader(m_program, vertexShader);
        gl.AttachShader(m_program, fragmentShader);
        gl.LinkProgram(m_program);

        gl.DeleteShader(vertexShader);
        gl.DeleteShader(fragmentShader);

        GLint linkStatus = GL_FALSE;
        gl.GetProgramiv(m_program, GL_LINK_STATUS, &linkStatus);
        if (linkStatus != GL_TRUE)
        {
            GLint logLength = 0;
            gl.GetProgramiv(m_program, GL_INFO_LOG_LENGTH, &logLength);
            std::string log(static_cast<std::size_t>(logLength > 0 ? logLength : 1), '\0');
            gl.GetProgramInfoLog(m_program, logLength, nullptr, log.data());
            Log::Error(kLogCategory, "Failed to link Render3D shader program: %s", log.c_str());
            gl.DeleteProgram(m_program);
            m_program = 0;
            return false;
        }

        m_viewProjectionLocation = gl.GetUniformLocation(m_program, "uViewProjection");
        m_modelLocation = gl.GetUniformLocation(m_program, "uModel");

        if (m_viewProjectionLocation < 0 || m_modelLocation < 0)
        {
            Log::Error(kLogCategory, "Failed to resolve Render3D shader uniforms.");
            gl.DeleteProgram(m_program);
            m_program = 0;
            return false;
        }

        Log::Info(kLogCategory, "Render3D shader program initialized.");
        return true;
    }

    const Game::ModelAsset* Render3DSystem::GetOrLoadModel(const std::string& modelPath)
    {
        const auto existing = m_modelCache.find(modelPath);
        if (existing != m_modelCache.end())
        {
            return &existing->second;
        }

        Game::ModelAsset modelAsset;
        if (!m_systemLoader->LoadModelAsset(modelPath, modelAsset))
        {
            Log::Error(kLogCategory,
                       "Failed to load model asset '%s' for 3D render system.",
                       modelPath.c_str());
            return nullptr;
        }

        auto insertResult = m_modelCache.emplace(modelPath, std::move(modelAsset));
        return &insertResult.first->second;
    }

    Engine::Mat4 Render3DSystem::BuildModelMatrix(const ECS::Entity& entity,
                                                  ComponentManager& components) const
    {
        const Transform3DComponent& transform = components.Get<Transform3DComponent>(entity);
        return Engine::Mat4::Translation(transform.position) *
               Engine::Mat4::RotationXYZ(transform.rotationRadians) *
               Engine::Mat4::Scale(transform.scale);
    }
}