# Sprint Assignment 14 — Unit Testing Plan

## Project Technology
The project is written in **C++**, using **Google Test (gTest)** for unit testing.  
All tests are **true unit tests** using isolated, in‑memory data with **no SDL, no rendering, no file I/O, and no integration systems**.

---

# Test Set Overview
This sprint implements **three unit tests** validating core deterministic subsystems of the DungeonGame engine:

1. **EntityLoader** loads a `HealthComponent` from JSON correctly.  
2. **EntityRegistry** allocates entity IDs sequentially.  
3. **WorldGrid** initializes chunk counts and world dimensions correctly.

These tests ensure predictable, stable behavior in foundational engine systems.

---

# Test 1 — EntityLoader Loads HealthComponent Deterministically

### Feature  
ECS component population from JSON templates.

### Code Under Test  
- `Game::EntityLoader`  
- `ECS::HealthComponent`  
- `ECS::EntityRegistry`  
- `ECS::ComponentManager`

### Purpose  
Verify that JSON component data is loaded consistently across multiple entities.

### Fields Tested  
- `maxHP`  
- `current`  
- `alive`

### Strategy  
Two entities are created.  
A JSON prefab containing a `Health` component is loaded into both using `EntityLoader::LoadInto()`.

### Expected Result  
- Both entities receive identical component values.  
- Values match the JSON input exactly.  
- Entity IDs differ.

### Test Code
```cpp
TEST(EntityLoaderTests, LoadsHealthComponentDeterministically)
{
    ECS::EntityRegistry registry;
    ECS::ComponentManager components;
    Game::TextureManager textureManager;

    Game::EntityLoader loader(registry, components, textureManager);

    nlohmann::json prefab = {
        {"components", {
            {"Health", {
                {"maxHP", 10},
                {"current", 10},
                {"alive", true}
            }}
        }}
    };

    ECS::Entity e1 = registry.Create();
    ECS::Entity e2 = registry.Create();

    loader.LoadInto(e1, prefab);
    loader.LoadInto(e2, prefab);

    auto& h1 = components.Get<ECS::HealthComponent>(e1);
    auto& h2 = components.Get<ECS::HealthComponent>(e2);

    EXPECT_EQ(h1.maxHP, 10);
    EXPECT_EQ(h1.current, 10);
    EXPECT_TRUE(h1.alive);

    EXPECT_EQ(h2.maxHP, 10);
    EXPECT_EQ(h2.current, 10);
    EXPECT_TRUE(h2.alive);

    EXPECT_NE(e1.id, e2.id);
}
```

---

# Test 2 — EntityRegistry Allocates Entity IDs Sequentially

### Feature  
Entity ID allocation.

### Code Under Test  
- `ECS::EntityRegistry`

### Purpose  
Ensure entity IDs start at 1 and increment deterministically.

### Fields Tested  
- `Entity::id`

### Strategy  
Call `Create()` three times and verify sequential IDs.

### Expected Result  
IDs = 1, 2, 3.

### Test Code
```cpp
TEST(EntityRegistryTests, AllocatesEntityIdsSequentially)
{
    ECS::EntityRegistry registry;

    ECS::Entity e1 = registry.Create();
    ECS::Entity e2 = registry.Create();
    ECS::Entity e3 = registry.Create();

    EXPECT_EQ(e1.id, 1);
    EXPECT_EQ(e2.id, 2);
    EXPECT_EQ(e3.id, 3);
}
```

---

# Test 3 — WorldGrid Initializes Chunk Counts and Dimensions

### Feature  
World grid initialization and world‑space dimension calculation.

### Code Under Test  
- `Game::WorldGrid`

### Purpose  
Verify that chunk counts and world dimensions are computed correctly.

### Fields Tested  
- `m_chunksX`  
- `m_chunksY`  
- `m_worldWidthPx`  
- `m_worldHeightPx`

### Strategy  
Initialize a grid with known chunk counts and chunk sizes.

### Expected Result  
- Chunk counts match input.  
- World width = chunksX × chunkWidthPx  
- World height = chunksY × chunkHeightPx  

### Test Code
```cpp
TEST(WorldGridTests, InitializesChunkCountsAndWorldDimensions)
{
    Game::WorldGrid grid;

    grid.Initialize(2, 3, 64, 32);

    EXPECT_EQ(grid.GetChunkCountX(), 2);
    EXPECT_EQ(grid.GetChunkCountY(), 3);

    EXPECT_EQ(grid.GetWorldWidthPx(),  2 * 64);
    EXPECT_EQ(grid.GetWorldHeightPx(), 3 * 32);
}
```

---

# Summary
These three tests validate:

- **EntityLoader** correctly populates ECS components from JSON.  
- **EntityRegistry** allocates entity IDs deterministically.  
- **WorldGrid** initializes world dimensions and chunk counts correctly.  

Together, they confirm stable, predictable behavior in core engine subsystems and satisfy the requirements of Sprint Assignment 14.
