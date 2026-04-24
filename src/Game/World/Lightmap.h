#pragma once

#include <vector>

namespace Game
{
    /**
     * @brief Runtime tile-based light intensity grid.
     *
     * Lightmap stores normalized lighting values in the range [0.0f, 1.0f].
     *
     * This class is world/runtime data only:
     *   - No SDL dependency
     *   - No renderer dependency
     *   - No ECS dependency
     *   - No tile texture dependency
     */
    class Lightmap
    {
    public:
        Lightmap() = default;

        void Resize(int width, int height);
        void Clear(float ambientValue);

        void Set(int x, int y, float value);
        void Add(int x, int y, float value);

        float Get(int x, int y) const;

        int GetWidth() const;
        int GetHeight() const;

        bool InBounds(int x, int y) const;
        bool IsEmpty() const;

    private:
        static float Clamp01(float value);

        int Index(int x, int y) const;

    private:
        int m_width = 0;
        int m_height = 0;
        std::vector<float> m_values;
    };
}