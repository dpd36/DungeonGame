/**
 * Random.h
 * --------
 * Provides a global, seeded, reproducible random number generator for all
 * procedural generation systems (chunk selection, hazard placement, variation,
 * loot tables, etc.).
 *
 * Purpose:
 *  - Enables deterministic generation for debugging, testing, and reproducibility
 *  - Wraps std::mt19937 (Mersenne Twister) with simple, safe convenience functions
 *  - Centralizes seed control so one call sets the RNG for the entire generation pass
 *
 * Responsibilities:
 *  - Initialize RNG with a user-provided seed
 *  - Provide type-safe random integers, floats, booleans, and shuffling
 *  - Maintain a single global RNG instance (thread-local if needed later)
 *
 * What Random is NOT responsible for:
 *  - Cryptographic randomness (use std::random_device for that)
 *  - Per-object RNG (use local instances if needed)
 *  - Saving/loading seeds (handled by higher-level systems)
 *
 * Thread Safety:
 *  - Not thread-safe in current form. Call SetSeed() only from main thread.
 *  - Future: can be made thread-local or locked if multi-threaded generation added.
 *
 * Related Tasks:
 *  - SCRUM-29 (Level Generator): seed ensures reproducible chunk selection
 *  - SCRUM-30 (Stitching): deterministic transitions
 *  - SCRUM-35 (Validation): reproducible failures for debugging
 *
 * Usage:
 *   Random::SetSeed(12345);               // fixed seed
 *   int r = Random::Int(1, 5);            // 1–5 inclusive
 *   bool coin = Random::Bool(0.7f);       // 70% true
 *   std::vector<int> vec = {1,2,3,4,5};
 *   Random::Shuffle(vec);                 // random order
 */

#pragma once

#include <random>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <ctime>  // for time(nullptr) fallback

namespace Random
{
    // Global RNG and seed state (internal)
    extern std::mt19937 rng;
    extern uint32_t currentSeed;

    /**
     * SetSeed(uint32_t seed)
     * ----------------------
     * Seeds the global RNG with the given 32-bit value.
     *
     * Behavior:
     *  - Resets the internal Mersenne Twister to a deterministic state
     *  - If seed == 0, uses time-based entropy as fallback
     *
     * @param seed 32-bit seed value (0 = non-deterministic)
     */
    inline void SetSeed(uint32_t seed)
    {
        currentSeed = seed;
        rng.seed(seed ? seed : static_cast<uint32_t>(time(nullptr)));
    }

    /**
     * GetSeed()
     * ---------
     * Returns the currently active seed value.
     *
     * @return The last seed set (or 0 if not explicitly set)
     */
    inline uint32_t GetSeed()
    {
        return currentSeed;
    }

    inline int Int(int min, int max)
    {
        std::uniform_int_distribution<int> dist(min, max);
        return dist(rng);
    }

    inline float Float()
    {
        std::uniform_real_distribution<float> dist(0.0f, 1.0f);
        return dist(rng);
    }

    inline float Float(float min, float max)
    {
        std::uniform_real_distribution<float> dist(min, max);
        return dist(rng);
    }

    inline bool Bool(float probability = 0.5f)
    {
        return Float() < probability;
    }

    /**
     * Shuffle(Container& container)
     * -----------------------------
     * Randomly shuffles the elements of the given container in place.
     *
     * @tparam Container Any container with begin()/end() (vector, array, etc.)
     * @param container Container to shuffle
     */
    template<typename Container>
    inline void Shuffle(Container& container)
    {
        std::shuffle(container.begin(), container.end(), rng);
    }

        /**
     * Range(float min, float max)
     * ---------------------------
     * Convenience alias for Float(min, max).
     *
     * Purpose:
     *  - Improves readability when used for stat scaling
     *    (e.g., Random::Range(0.9f, 1.1f))
     *  - Matches common terminology in procedural generation
     *
     * @param min Lower bound (inclusive)
     * @param max Upper bound (inclusive)
     * @return Random float in [min, max]
     */
    inline float Range(float min, float max)
    {
        return Float(min, max);
    }

    /**
     * Chance(probability)
     * -------------------
     * Semantic alias for Bool(probability).
     *
     * Improves readability when used for procedural generation:
     *   if (Random::Chance(0.25f)) { ... }
     *
     * @param probability Value in [0,1]
     * @return true with probability p
     */
    inline bool Chance(float probability)
    {
        return Bool(probability);
    }

} // namespace Random