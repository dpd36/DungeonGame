#pragma once

#include <cmath>

namespace Engine
{
    struct Vec3
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;

        Vec3() = default;
        Vec3(float xValue, float yValue, float zValue)
            : x(xValue), y(yValue), z(zValue)
        {
        }

        Vec3 operator+(const Vec3& other) const
        {
            return Vec3(x + other.x, y + other.y, z + other.z);
        }

        Vec3 operator-(const Vec3& other) const
        {
            return Vec3(x - other.x, y - other.y, z - other.z);
        }

        Vec3 operator*(float scalar) const
        {
            return Vec3(x * scalar, y * scalar, z * scalar);
        }

        static float Dot(const Vec3& left, const Vec3& right)
        {
            return (left.x * right.x) + (left.y * right.y) + (left.z * right.z);
        }

        static Vec3 Cross(const Vec3& left, const Vec3& right)
        {
            return Vec3(
                (left.y * right.z) - (left.z * right.y),
                (left.z * right.x) - (left.x * right.z),
                (left.x * right.y) - (left.y * right.x)
            );
        }

        static Vec3 Normalize(const Vec3& value)
        {
            const float lengthSquared = Dot(value, value);
            if (lengthSquared <= 0.0f)
            {
                return Vec3();
            }

            const float inverseLength = 1.0f / std::sqrt(lengthSquared);
            return value * inverseLength;
        }
    };
}