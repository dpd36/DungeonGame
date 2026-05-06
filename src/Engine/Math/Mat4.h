#pragma once

#include <array>
#include <cmath>

#include "Engine/Math/Vec3.h"

namespace Engine
{
    struct Mat4
    {
        std::array<float, 16> m {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        };

        const float* Data() const { return m.data(); }
        float* Data() { return m.data(); }

        static Mat4 Identity()
        {
            return Mat4();
        }

        static Mat4 Translation(const Vec3& translation)
        {
            Mat4 result = Identity();
            result.m[12] = translation.x;
            result.m[13] = translation.y;
            result.m[14] = translation.z;
            return result;
        }

        static Mat4 Scale(const Vec3& scale)
        {
            Mat4 result = Identity();
            result.m[0] = scale.x;
            result.m[5] = scale.y;
            result.m[10] = scale.z;
            return result;
        }

        static Mat4 RotationX(float radians)
        {
            Mat4 result = Identity();
            const float cosine = std::cos(radians);
            const float sine = std::sin(radians);

            result.m[5] = cosine;
            result.m[6] = sine;
            result.m[9] = -sine;
            result.m[10] = cosine;
            return result;
        }

        static Mat4 RotationY(float radians)
        {
            Mat4 result = Identity();
            const float cosine = std::cos(radians);
            const float sine = std::sin(radians);

            result.m[0] = cosine;
            result.m[2] = -sine;
            result.m[8] = sine;
            result.m[10] = cosine;
            return result;
        }

        static Mat4 RotationZ(float radians)
        {
            Mat4 result = Identity();
            const float cosine = std::cos(radians);
            const float sine = std::sin(radians);

            result.m[0] = cosine;
            result.m[1] = sine;
            result.m[4] = -sine;
            result.m[5] = cosine;
            return result;
        }

        static Mat4 RotationXYZ(const Vec3& radians)
        {
            return RotationZ(radians.z) * RotationY(radians.y) * RotationX(radians.x);
        }

        static Mat4 Perspective(float verticalFovRadians,
                                float aspectRatio,
                                float nearPlane,
                                float farPlane)
        {
            Mat4 result{};
            result.m.fill(0.0f);

            const float tanHalfFov = std::tan(verticalFovRadians * 0.5f);
            result.m[0] = 1.0f / (aspectRatio * tanHalfFov);
            result.m[5] = 1.0f / tanHalfFov;
            result.m[10] = -(farPlane + nearPlane) / (farPlane - nearPlane);
            result.m[11] = -1.0f;
            result.m[14] = -(2.0f * farPlane * nearPlane) / (farPlane - nearPlane);
            return result;
        }

        static Mat4 LookAt(const Vec3& eye,
                           const Vec3& target,
                           const Vec3& up)
        {
            const Vec3 forward = Vec3::Normalize(target - eye);
            const Vec3 side = Vec3::Normalize(Vec3::Cross(forward, up));
            const Vec3 correctedUp = Vec3::Cross(side, forward);

            Mat4 result = Identity();
            result.m[0] = side.x;
            result.m[4] = side.y;
            result.m[8] = side.z;

            result.m[1] = correctedUp.x;
            result.m[5] = correctedUp.y;
            result.m[9] = correctedUp.z;

            result.m[2] = -forward.x;
            result.m[6] = -forward.y;
            result.m[10] = -forward.z;

            result.m[12] = -Vec3::Dot(side, eye);
            result.m[13] = -Vec3::Dot(correctedUp, eye);
            result.m[14] = Vec3::Dot(forward, eye);
            return result;
        }

        Mat4 operator*(const Mat4& other) const
        {
            Mat4 result{};
            result.m.fill(0.0f);

            for (int column = 0; column < 4; ++column)
            {
                for (int row = 0; row < 4; ++row)
                {
                    for (int k = 0; k < 4; ++k)
                    {
                        result.m[(column * 4) + row] +=
                            m[(k * 4) + row] * other.m[(column * 4) + k];
                    }
                }
            }

            return result;
        }
    };
}