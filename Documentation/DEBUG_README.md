#  DEBUG_README.md
### Unified Debug & Logging System — Authoritative Documentation

---

#  Overview

The DungeonGame engine uses **two complementary debugging systems**, each with a distinct purpose:

---

#  1. Engine Log System (`Log`)
### *For engine diagnostics, errors, warnings, and non-visual debug output.*

**Location:**  
```
Engine/Core/Logging/Log.h
Engine/Core/Logging/Log.cpp
```

**Characteristics:**

- Writes to console or log file  
- Always enabled  
- Used for:
  - SystemLoader errors
  - JSON parsing failures
  - TilesetCache registration issues
  - TextureManager failures
  - Runtime engine diagnostics  
- Never appears on screen  
- Not controlled by DebugConfig.json  

**Use Log when:**

- Something is wrong with engine state  
- A file failed to load  
- A tileset or chunk is invalid  
- A subsystem needs to report a non-visual diagnostic  
- You need persistent output for debugging  

**Example:**

```cpp
Log::Error("TilesetCache", "Invalid tileset ID: %d", id);
```

---

#  2. DebugOverlay System (`DebugOverlay`)
### *For on-screen debug visualization and runtime toggles.*

**Location:**  
```
Engine/DebugSystem/DebugOverlay.h
Engine/DebugSystem/DebugOverlay.cpp
```

**Characteristics:**

- Renders debug shapes, text, overlays  
- Controlled by `Config/DebugConfig.json`  
- Used for:
  - Tile bounds
  - Collision overlays
  - Spawn markers
  - FPS counters
  - Debug text  
- Never used for engine errors  
- Never used for persistent logs  

**Use DebugOverlay when:**

- You want to draw something on screen  
- You want a toggleable debug visualization  
- You want to inspect world state visually  
- You want to show per-frame debug info  

**Example:**

```cpp
if (config.Tilemap.ShowTileBounds)
    overlay.QueueTileBounds(tilemap);
```

---

#  When to Use Each System

| Situation | Use Log | Use DebugOverlay |
|----------|---------|------------------|
| JSON file failed to load | ✔ | ❌ |
| Tileset ID missing | ✔ | ❌ |
| Rendering tile bounds | ❌ | ✔ |
| Showing collision shapes | ❌ | ✔ |
| Reporting invalid chunk dimensions | ✔ | ❌ |
| Visualizing spawn points | ❌ | ✔ |
| Reporting missing texture | ✔ | ❌ |
| Showing FPS counter | ❌ | ✔ |
| Debugging world-space tile lookups | ✔ (diagnostic) | ✔ (visual) |

---

#  Directory Structure

```
Config/
  DebugConfig.json

src/Engine/
  DebugSystem/
    DebugOverlay.h
    DebugOverlay.cpp
    FSMLog.h

  Core/
    Logging/
      Log.h
      Log.cpp

  Resources/
    DebugConfig.h
    DebugConfig.cpp
    DebugConfigLoader.h
    DebugConfigLoader.cpp
```

---

#  Debug Pipeline Architecture

```
DebugConfig.json
        ↓
DebugConfigLoader
        ↓
DebugConfig (in-memory)
        ↓
Subsystems read flags (read-only)
        ↓
DebugOverlay (renders visuals)
```

**Important Rules:**

- Subsystems **never** draw debug visuals directly  
- Subsystems **never** own debug flags  
- DebugOverlay is the **only** place where debug visuals are drawn  
- Log is the **only** place where engine errors are reported  
- DebugConfig.json is the **only** source of truth for debug toggles  

---

#  Adding a New Debug Feature

## Step 1 — Add flag to DebugConfig.json

```json
"Tilemap": {
    "ShowTileBounds": false
}
```

## Step 2 — Add fields to DebugConfig.h

```cpp
struct TilemapDebugConfig
{
    bool ShowTileBounds = false;
};
```

## Step 3 — Load values in DebugConfigLoader

```cpp
config.Tilemap.ShowTileBounds =
    json["Tilemap"]["ShowTileBounds"].get<bool>();
```

## Step 4 — Use flags in subsystem code (read-only)

```cpp
if (config.Tilemap.ShowTileBounds)
    overlay.QueueTileBounds(tilemap);
```

## Step 5 — Render visuals in DebugOverlay

```cpp
void DebugOverlay::RenderTileBounds(const Tilemap& map)
{
    // draw rectangles around tiles
}
```

---

# ❌ What NOT to Do

### Do NOT use `std::cout` or `printf`
All debug output must go through **Log** or **DebugOverlay**.

### Do NOT draw debug visuals inside subsystems
Only DebugOverlay may render debug shapes/text.

### Do NOT store debug flags inside gameplay classes
All flags belong in DebugConfig.json.

### Do NOT bypass the debug pipeline
No ad-hoc debug booleans, no direct SDL drawing.

---

#  Why This System Exists

- Prevents architecture drift  
- Ensures consistent debugging across all subsystems  
- Allows toggling debug features without recompiling  
- Keeps gameplay and engine code clean  
- Supports future features:
  - runtime debug reload  
  - per-subsystem debug layers  
  - profiling overlays  

---

#  Example: Tilemap Debugging

### DebugConfig.json

```json
"Tilemap": {
    "ShowTileBounds": true
}
```

### Subsystem usage

```cpp
if (config.Tilemap.ShowTileBounds)
    overlay.QueueTileBounds(tilemap);
```

### DebugOverlay implementation

```cpp
void DebugOverlay::RenderTileBounds(const Tilemap& map)
{
    // draw rectangles around each tile
}
```

---

#  Summary

**Use Log when:**

- Reporting engine errors  
- Reporting invalid data  
- Logging diagnostics  
- Logging warnings  

**Use DebugOverlay when:**

- Drawing on-screen debug visuals  
- Showing tile bounds, collision, spawns, FPS  
- Visualizing world state  

**Never:**

- Print directly from gameplay/data classes  
- Draw debug visuals outside DebugOverlay  
- Store debug flags outside DebugConfig.json  

This unified system keeps the engine clean, scalable, and maintainable.

---
