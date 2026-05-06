#pragma once

#include "Engine/Math/Mat4.h"

namespace Engine
{
    class Camera3D
    {
    public:
        void SetPosition(const Vec3& position) { m_position = position; }
        void SetRotationRadians(const Vec3& rotationRadians) { m_rotation = rotationRadians; }
        void SetPerspective(float verticalFovRadians,
                            float aspectRatio,
                            float nearPlane,
                            float farPlane);

        const Vec3& GetPosition() const { return m_position; }
        const Vec3& GetRotationRadians() const { return m_rotation; }

        Mat4 GetViewMatrix() const;
        Mat4 GetProjectionMatrix() const;

    private:
        Vec3 m_position { 0.0f, 0.0f, 6.0f };
        Vec3 m_rotation { 0.0f, 0.0f, 0.0f };
        float m_verticalFovRadians = 60.0f * 3.1415926535f / 180.0f;
        float m_aspectRatio = 4.0f / 3.0f;
        float m_nearPlane = 0.1f;
        float m_farPlane = 100.0f;
    };
}