# DEBUG System Documentation  
### Unified Debug Pipeline — SCRUM‑104 / SCRUM‑105 / SCRUM‑106

---

# 📑 Table of Contents
1. [Overview](#overview)
2. [Directory Structure (Current)](#directory-structure-current)
3. [How to Add a New Debug Feature](#how-to-add-a-new-debug-feature)
   - [Step 1 — Add flag to DebugConfig.json](#step-1--add-flag-to-debugconfigjson)
   - [Step 2 — Add fields to DebugConfig.h](#step-2--add-fields-to-debugconfigh)
   - [Step 3 — Load values in DebugConfigLoader](#step-3--load-values-in-debugconfigloader)
   - [Step 4 — Use flags in subsystem code](#step-4--use-flags-in-subsystem-code)
   - [Step 5 — Render debug output through DebugOverlay](#step-5--render-debug-output-through-debugoverlay)
4. [What NOT to Do](#what-not-to-do)
5. [Why This System Exists](#why-this-system-exists)
6. [Example: Adding Tilemap Debugging](#example-adding-tilemap-debugging)
7. [Summary](#summary)

---

# Overview

The Debug System provides a **centralized, configurable, and consistent** way to enable or disable debugging features across the DungeonGame project.

This system replaces all ad‑hoc debugging such as:

- `std::cout`
- `printf`
- `PrintToConsole()` inside gameplay/data classes
- random debug flags scattered across subsystems

All debugging must now flow through:

1. **DebugConfig.json**  
2. **DebugConfig (C++ struct)**  
3. **DebugConfigLoader**  
4. **DebugOverlay / DebugConsole**

This ensures:

- consistent debugging behavior  
- toggleable debug features  
- no architecture drift  
- no console spam  
- no debug logic inside gameplay/data classes  

---

# Directory Structure (Current)

```
dungeongame/
  src/
    DebugSystem/
      DebugConfig.json
      DebugConfig.h
      DebugConfig.cpp
      DebugConfigLoader.h
      DebugConfigLoader.cpp
      DebugOverlay.h
      DebugOverlay.cpp
      DEBUG_README.md   <-- this file
```

This directory will eventually move under `Engine/Debug/`, but for now this is the authoritative location.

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

Subsystems must **read** debug flags but never **own** them.

Example inside DebugOverlay:

```cpp
if (debugConfig.Tilemap.ShowTileBounds)
{
    DrawTileBounds(tilemap);
}
```

---

## Step 5 — Render debug output through DebugOverlay

DebugOverlay is the only place where debug visuals or text should be drawn.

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

### Use in DebugOverlay:

```cpp
if (config.Tilemap.ShowTileBounds)
{
    DrawTileBounds(tilemap);
}
```

---

# Summary

To add debugging to any subsystem:

1. Add a flag to DebugConfig.json  
2. Add matching fields to DebugConfig  
3. Load them in DebugConfigLoader  
4. Use them in DebugOverlay or subsystem rendering  
5. Never print directly from data structures  
6. Never bypass the debug pipeline  

This ensures the engine remains clean, scalable, and maintainable.
