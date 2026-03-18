/**
 * @file Entity.h
 * @brief Defines the core Entity type used by the ECS architecture.
 *
 * The Entity type is a lightweight, strongly‑typed identifier that represents
 * a unique object within the game world. Entities contain **no gameplay logic**
 * and **no component data**. They exist solely as stable IDs that can be used
 * to attach, query, and remove components within the Entity Registry.
 *
 * Design Goals:
 *  - Minimal and dependency‑free (only <cstdint>)
 *  - No virtual functions, inheritance, or behavior
 *  - Fast to copy, compare, and store in containers
 *  - Safe to validate via IsValid() (ID 0 is reserved as invalid)
 *
 * This file is intentionally small and should remain stable for the lifetime
 * of the engine. All gameplay data and behavior belongs in Components and
 * Systems, not in the Entity type itself.
 *
 * @see EntityRegistry
 * @see ComponentStorage
 * @see System
 */

 #pragma once
#include <cstdint>

/**
 * @file Entity.h
 * @brief Defines the core Entity type used by the ECS architecture.
 *
 * The Entity type is a lightweight, strongly‑typed identifier that represents
 * a unique object within the game world. Entities contain **no gameplay logic**
 * and **no component data**. They exist solely as stable IDs that can be used
 * to attach, query, and remove components within the Entity Registry.
 *
 * Design Goals:
 *  - Minimal and dependency‑free (only <cstdint>)
 *  - No virtual functions, inheritance, or behavior
 *  - Fast to copy, compare, and store in containers
 *  - Safe to validate via IsValid() (ID 0 is reserved as invalid)
 *
 * This file is intentionally small and should remain stable for the lifetime
 * of the engine. All gameplay data and behavior belongs in Components and
 * Systems, not in the Entity type itself.
 *
 * @see EntityRegistry
 * @see ComponentStorage
 * @see System
 */
namespace ECS
{
    struct Entity
    {
        using ID = std::uint32_t;

        ID id;

        Entity() : id(0) {}
        explicit Entity(ID value) : id(value) {}

        bool operator==(const Entity& other) const { return id == other.id; }
        bool operator!=(const Entity& other) const { return id != other.id; }

        bool IsValid() const { return id != 0; }
    };
}