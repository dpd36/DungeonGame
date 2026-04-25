/**
 * ============================================================================
 * @file Lightmap.cpp
 * @brief Runtime storage for normalized tile lighting intensity values.
 *
 * IMPLEMENTATION NOTES
 * --------------------
 * Lightmap is a simple row-major 2D grid backed by a contiguous std::vector.
 *
 * Storage layout:
 *
 *   index = y * width + x
 *
 * Each cell stores one scalar light intensity value in the normalized range:
 *
 *   0.0f = fully dark
 *   1.0f = fully lit
 *
 * This class performs no lighting calculation beyond clamped Set/Add writes.
 * Light generation is handled by LightingSystem, and rendering is handled by
 * RendererSystem / TileRenderer.
 *
 * BOUNDS SAFETY
 * -------------
 * - Out-of-bounds Set/Add calls are ignored.
 * - Out-of-bounds Get calls return 0.0f.
 * - Resize clamps negative dimensions to 0.
 *
 * DESIGN CONSTRAINTS
 * ------------------
 * - No SDL dependency
 * - No renderer dependency
 * - No ECS dependency
 * - No tile texture dependency
 *
 * FUTURE EXTENSIONS
 * -----------------
 * - RGB lighting values
 * - Lower-resolution lightmap scaling
 * - Dirty-region tracking
 * - Static light caching
 *
 * ============================================================================
 */

#include "Lightmap.h"

#include <algorithm>

namespace Game
{
    void Lightmap::Resize(int width, int height)
    {
        m_width = std::max(0, width);
        m_height = std::max(0, height);

        m_values.assign(
            static_cast<std::size_t>(m_width * m_height),
            0.0f
        );
    }

    void Lightmap::Clear(float ambientValue)
    {
        const float clampedValue = Clamp01(ambientValue);
        std::fill(m_values.begin(), m_values.end(), clampedValue);
    }

    void Lightmap::Set(int x, int y, float value)
    {
        if (!InBounds(x, y))
            return;

        m_values[static_cast<std::size_t>(Index(x, y))] = Clamp01(value);
    }

    void Lightmap::Add(int x, int y, float value)
    {
        if (!InBounds(x, y))
            return;

        const int index = Index(x, y);
        m_values[static_cast<std::size_t>(index)] =
            Clamp01(m_values[static_cast<std::size_t>(index)] + value);
    }

    float Lightmap::Get(int x, int y) const
    {
        if (!InBounds(x, y))
            return 0.0f;

        return m_values[static_cast<std::size_t>(Index(x, y))];
    }

    int Lightmap::GetWidth() const
    {
        return m_width;
    }

    int Lightmap::GetHeight() const
    {
        return m_height;
    }

    bool Lightmap::InBounds(int x, int y) const
    {
        return x >= 0 &&
               y >= 0 &&
               x < m_width &&
               y < m_height;
    }

    bool Lightmap::IsEmpty() const
    {
        return m_width <= 0 || m_height <= 0 || m_values.empty();
    }

    float Lightmap::Clamp01(float value)
    {
        if (value < 0.0f) return 0.0f;
        if (value > 1.0f) return 1.0f;
        return value;
    }

    int Lightmap::Index(int x, int y) const
    {
        return y * m_width + x;
    }
}