# DEBUG System Documentation  
### Unified Debug Pipeline — SCRUM‑104 / SCRUM‑105 / SCRUM‑106 / SCRUM‑135

---

# Table of Contents
1. [Overview](#overview)
2. [Current Directory Structure](#current-directory-structure)
3. [Debug Pipeline Architecture](#debug-pipeline-architecture)
4. [How to Add a New Debug Feature](#how-to-add-a-new-debug-feature)
   - [Step 1 — Add flag to DebugConfig.json](#step-1--add-flag-to-debugconfigjson)
   - [Step 2 — Add fields to DebugConfig.h](#step-2--add-fields-to-debugconfigh)
   - [Step 3 — Load values in DebugConfigLoader](#step-3--load-values-in-debugconfigloader)
   - [Step 4 — Use flags in subsystem code](#step-4--use-flags-in-subsystem-code)
   - [Step 5 — Render debug output through DebugOverlay](#step-5--render-debug-output-through-debugoverlay)
5. [What NOT to Do](#what-not-to-do)
6. [Why This System Exists](#why-this-system-exists)
7. [Example: Adding Tilemap Debugging](#example-adding-tilemap-debugging)
8. [Summary](#summary)

---

# Overview

The Debug System provides a **centralized, configurable, and consistent** way to enable or disable debugging features across the DungeonGame engine.

This system replaces all ad‑hoc debugging such as:

- `std::cout`
- `printf`
- random debug booleans inside gameplay classes
- debug rendering scattered across subsystems

All debugging must now flow through:

1. **Config/DebugConfig.json**  
2. **Engine/Resources/DebugConfigLoader**  
3. **Engine/Resources/DebugConfig**  
4. **Engine/DebugSystem/DebugOverlay**

This ensures:

- consistent debugging behavior  
- toggleable debug features  
- zero console spam  
- no debug logic inside gameplay/data classes  
- clean separation between engine systems and debug visualization  

---

# Current Directory Structure

```
dungeongame/
  Config/
    DebugConfig.json

  src/Engine/
    DebugSystem/
      DebugOverlay.h
      DebugOverlay.cpp
      FSMLog.h

    Resources/
      DebugConfig.h
      DebugConfig.cpp
      DebugConfigLoader.h
      DebugConfigLoader.cpp
```

This is the **authoritative** location for all debug‑related engine code.

---

# Debug Pipeline Architecture

```
DebugConfig.json
        ↓
DebugConfigLoader (Engine/Resources)
        ↓
DebugConfig (in-memory struct)
        ↓
Subsystems read flags (read-only)
        ↓
DebugOverlay (Engine/DebugSystem)
        ↓
Renders all debug visuals/text
```

### **Important Rules**
- Subsystems **never** draw debug visuals directly.  
- Subsystems **never** own debug flags.  
- DebugOverlay is the **only** place where debug rendering happens.  
- DebugConfig.json is the **only** source of truth for debug settings.  

---

# How to Add a New Debug Feature

## Step 1 — Add flag to DebugConfig.json

Each subsystem gets its own section.

Example:

```json
"Tilemap": {
    "ShowTileBounds": false,
    "ShowTileIndices": false
}
```

---

## Step 2 — Add fields to DebugConfig.h

```cpp
struct TilemapDebugConfig
{
    bool ShowTileBounds = false;
    bool ShowTileIndices = false;
};

struct DebugConfig
{
    TilemapDebugConfig Tilemap;
    // ... other subsystems
};
```

---

## Step 3 — Load values in DebugConfigLoader

```cpp
config.Tilemap.ShowTileBounds =
    json["Tilemap"]["ShowTileBounds"].get<bool>();

config.Tilemap.ShowTileIndices =
    json["Tilemap"]["ShowTileIndices"].get<bool>();
```

---

## Step 4 — Use flags in subsystem code

Subsystems **read** debug flags but never **own** them.

Example inside TileRenderer or LevelSystem:

```cpp
if (debugConfig.Tilemap.ShowTileBounds)
{
    overlay->QueueTileBounds(tilemap);
}
```

---

## Step 5 — Render debug output through DebugOverlay

DebugOverlay is the **only** place where debug visuals or text should be drawn.

Example:

```cpp
void DebugOverlay::RenderTileBounds(const Tilemap& map)
{
    // draw rectangles around tiles
}
```

---

# What NOT to Do

### ❌ Do NOT add print functions inside data structures  
Example of what to avoid:

```cpp
void Tilemap::PrintToConsole() const;
```

This violates:

- separation of concerns  
- the unified debug pipeline  
- the Engine/Game architecture  

### ❌ Do NOT use std::cout or printf for debugging  
All debug output must be toggleable and centralized.

### ❌ Do NOT hardcode debug flags inside code  
Everything must come from DebugConfig.json.

### ❌ Do NOT bypass DebugOverlay  
All debug visuals must be drawn through the overlay.

### ❌ Do NOT store debug state inside gameplay classes  
Debug state belongs in DebugConfig only.

---

# Why This System Exists

- Prevents architecture drift  
- Ensures consistent debugging across all subsystems  
- Allows toggling debug features without recompiling  
- Keeps Game/World code clean and pure  
- Makes debugging visible in‑game, not in console spam  
- Supports future features like:
  - debug layers  
  - profiling  
  - runtime reload of debug config  
  - per‑subsystem debug toggles  

---

# Example: Adding Tilemap Debugging

### Add to DebugConfig.json:

```json
"Tilemap": {
    "ShowTileBounds": true
}
```

### Add to DebugConfig.h:

```cpp
struct TilemapDebugConfig
{
    bool ShowTileBounds = false;
};
```

### Use in subsystem:

```cpp
if (config.Tilemap.ShowTileBounds)
{
    overlay->QueueTileBounds(tilemap);
}
```

### Render in DebugOverlay:

```cpp
void DebugOverlay::RenderTileBounds(const Tilemap& map)
{
    // draw rectangles around each tile
}
```

---

# Summary

To add debugging to any subsystem:

1. Add a flag to DebugConfig.json  
2. Add matching fields to DebugConfig  
3. Load them in DebugConfigLoader  
4. Use them in subsystem logic (read-only)  
5. Render visuals/text through DebugOverlay  
6. Never print directly from data structures  
7. Never bypass the debug pipeline  

This ensures the engine remains clean, scalable, and maintainable.

