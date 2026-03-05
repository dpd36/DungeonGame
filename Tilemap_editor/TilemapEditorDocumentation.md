# Tilemap Editor Documentation

## Table of Contents
1. [Overview](#overview)
2. [Architecture](#architecture)
   - [EditorMain](#editormain)
   - [EditorApp](#editorapp)
   - [EditorPanel](#editorpanel)
3. [Panels](#panels)
   - [TileRegistryPanel](#tileregistrypanel)
   - [Future Panels](#future-panels)
4. [Shared Editor State](#shared-editor-state)
5. [File Structure](#file-structure)
6. [External Dependencies](#external-dependencies)
   - [ImGui Backends](#imgui-backends)
7. [Conventions](#conventions)
8. [Update Log](#update-log)
   - [SCRUM‑92](#scrum-92--initial-tileregistry-ui-prototype)
   - [SCRUM‑95](#scrum-95--editor-architecture-scaffolding)
   - [SCRUM‑96](#scrum-96--tilepalettepanel-in-progress)

---

## Overview
The Tilemap Editor is a modular ImGui‑based tool designed to support tilemap creation, editing, and visualization for the game engine. The editor follows a layered architecture that separates low‑level engine bootstrap code from high‑level editor logic and UI modules. This ensures maintainability, scalability, and clarity as the editor grows.

---

## Architecture

### EditorMain
EditorMain is responsible for the application bootstrap:

- Creating the SDL window and OpenGL context  
- Initializing ImGui and its SDL/OpenGL backends  
- Running the main event loop  
- Delegating all editor logic to `EditorApp`  
- Handling shutdown and cleanup  

**EditorMain contains no editor logic.**  
It is strictly the engine/UI bootstrap layer.

---

### EditorApp
EditorApp is the central coordinator of the editor. It:

- Owns and manages all editor panels  
- Updates and draws each panel once per frame  
- Will store shared editor state, including:  
  - Selected tile  
  - Active tool  
  - Camera position  
  - Loaded tilemap  
  - Undo/redo stack  
  - Editor settings  

EditorApp is the “brain” of the editor and the single point of truth for editor‑wide state.

---

### EditorPanel
EditorPanel defines the contract for all UI modules. Each panel:

- Provides a name for its ImGui window  
- Implements a `draw()` method  
- Is self‑contained and does not know about other panels  
- Is registered and updated by EditorApp  

Panels are modular, isolated, and easy to extend.

---

## Panels

### TileRegistryPanel
The TileRegistryPanel displays all tile definitions from the TileRegistry. It is intentionally simple and serves as the first example of a panel module.

Responsibilities:

- Read tile metadata from TileRegistry  
- Display ID, name, sprite index, collision flag, and animation flag  
- Demonstrate the panel architecture  
- Contain no internal state  

This panel validates that editor UI can correctly read engine data.

---

### Future Panels
Additional panels will expand the editor’s capabilities:

- **TilePalettePanel** — displays tileset thumbnails and allows tile selection  
- **TilemapViewportPanel** — renders the tilemap and supports painting  
- **TilePropertiesPanel** — shows editable metadata for selected tiles  
- **ToolsPanel** — brush, fill, erase, and selection tools  

Each panel will follow the same structure established in SCRUM‑95.

---

## Shared Editor State
Shared editor state will be introduced in SCRUM‑96 and stored inside EditorApp. Panels that need to read or modify this state will interact with EditorApp rather than storing global state themselves.

Examples include:

- `selectedTileId`  
- `activeTool`  
- `cameraPosition`  
- `currentTilemap`  
- `hoveredTile`  
- `brushSize`  

This ensures consistency and prevents state duplication across panels.

---

## File Structure

```text
Tilemap_editor/ 
    src/ 
        CollisionType.h
        EditorMain.cpp 
        EditorApp.h 
        EditorApp.cpp 
        EditorPanel.h 
        TileDefinition.h
        TileRegistry.cpp
        TileRegistry.h

        Panels/ 
            TileRegistryPanel.h 
            TileRegistryPanel.cpp 
            (future panels) 

    TilemapEditorDocumentation.md (This Document)
    CMakeLists.json (Local to the Editor)

External/ 
    imgui/ 
        imgui.h 
        imgui.cpp 
        imgui_draw.cpp 
        imgui_tables.cpp 
        imgui_widgets.cpp 
        backends/ 
            imgui_impl_sdl2.h 
            imgui_impl_sdl2.cpp 
            imgui_impl_opengl3.h 
            imgui_impl_opengl3.cpp
```

---

## External Dependencies

### ImGui Backends
The editor uses ImGui for all UI rendering. The following backend files are required and must be present under `external/imgui/backends/`:

- `imgui_impl_sdl2.h` / `.cpp` — integrates ImGui with SDL2 event handling  
- `imgui_impl_opengl3.h` / `.cpp` — integrates ImGui with OpenGL 3 rendering  

These files are used exclusively by `EditorMain.cpp` during initialization and rendering:

- `ImGui_ImplSDL2_InitForOpenGL(...)`  
- `ImGui_ImplOpenGL3_Init(...)`  
- `ImGui_ImplSDL2_ProcessEvent(...)`  
- `ImGui_ImplOpenGL3_NewFrame()`  
- `ImGui_ImplOpenGL3_RenderDrawData(...)`  

Panels and EditorApp **never** include or reference these backend files directly.

---

## Conventions

- Panels must inherit from `EditorPanel`.  
- Panels must be registered in `EditorApp`’s constructor.  
- EditorMain must not contain editor logic.  
- All ImGui code lives inside panel `draw()` methods.  
- Shared state belongs in EditorApp, not in individual panels.  
- Panels should remain self‑contained and not depend on each other.  

---

## Update Log

---

### SCRUM‑92 — Initial TileRegistry UI Prototype
- Added minimal ImGui window inside `EditorMain.cpp` to display tile metadata.  
- Verified that `TileRegistry::all()` correctly exposes tile definitions.  
- Confirmed SDL + OpenGL + ImGui integration works end‑to‑end.  
- Established the first functional proof that editor UI can read engine data.  

---

### SCRUM‑95 — Editor Architecture Scaffolding

#### EditorMain Refactor
- Removed inline TileRegistry UI from `EditorMain.cpp`.  
- Restricted EditorMain to SDL/OpenGL/ImGui initialization and frame lifecycle.  
- Added clear documentation explaining responsibilities and flow.  

#### EditorApp Introduction
- Created `EditorApp.h/.cpp` as the central coordinator for editor logic.  
- Added panel registration system using `std::unique_ptr<EditorPanel>`.  
- Implemented per‑frame update loop calling `panel->draw()`.  

#### EditorPanel Interface
- Added `EditorPanel.h` defining the base interface for all editor panels.  
- Standardized panel behavior with `name()` and `draw()` virtual methods.  
- Established a clean contract for future UI modules.  

#### TileRegistryPanel Migration
- Created `TileRegistryPanel.h/.cpp` as the first real panel module.  
- Moved TileRegistry UI out of EditorMain into a dedicated panel.  
- Implemented read‑only metadata display using ImGui.  
- Verified correct field usage (`isAnimated`).  

#### Architecture Outcome
- Editor now follows a clean separation of concerns:  
  - **EditorMain** → bootstrap  
  - **EditorApp** → logic + state  
  - **Panels** → modular UI  
- System is ready for shared editor state and additional panels.  

---

### SCRUM‑96 — TilePalettePanel (In Progress)
Planned goals:

- Introduce TilePalettePanel for tileset thumbnail display.  
- Add shared editor state (`selectedTileId`) to EditorApp.  
- Begin texture loading pipeline for tileset atlas.  
- Establish selection behavior and UI interaction patterns.  

This story will expand the editor from a metadata viewer into an interactive tool.

---
---

### SCRUM‑96 — TilePalettePanel (In Progress)
Planned goals:

- Introduce TilePalettePanel for tileset thumbnail display.  
- Add shared editor state (`selectedTileId`) to EditorApp.  
- Begin texture loading pipeline for tileset atlas.  
- Establish selection behavior and UI interaction patterns.  

This story will expand the editor from a metadata viewer into an interactive tool.

---
