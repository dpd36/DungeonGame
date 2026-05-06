#include "Engine/Rendering/Camera3D.h"

namespace Engine
{
    void Camera3D::SetPerspective(float verticalFovRadians,
                                  float aspectRatio,
                                  float nearPlane,
                                  float farPlane)
    {
        m_verticalFovRadians = verticalFovRadians;
        m_aspectRatio = aspectRatio;
        m_nearPlane = nearPlane;
        m_farPlane = farPlane;
    }

    Mat4 Camera3D::GetViewMatrix() const
    {
        const Mat4 rotation = Mat4::RotationXYZ(m_rotation);
        const Vec3 forward(
            -rotation.m[8],
            -rotation.m[9],
            -rotation.m[10]
        );
        return Mat4::LookAt(m_position, m_position + forward, Vec3(0.0f, 1.0f, 0.0f));
    }

    Mat4 Camera3D::GetProjectionMatrix() const
    {
        return Mat4::Perspective(m_verticalFovRadians,
                                 m_aspectRatio,
                                 m_nearPlane,
                                 m_farPlane);
    }
}