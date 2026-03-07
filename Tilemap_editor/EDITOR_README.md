# Tilemap Editor — Architecture Overview

A compact overview of how the Tilemap Editor is structured and how to safely extend it.

---

## Core Architecture

### 1. EditorApp
The application shell.

- Loads persistent settings (JSON)
- Configures ImGui layout persistence
- Creates and manages editor panels
- Runs per‑frame UI updates
- Saves settings on shutdown

Principle: EditorApp orchestrates; it does not render or store game data.

---

### 2. EditorSettings
Persistent configuration system.

Stores:

- Grid rendering settings
- Theme colors
- Viewport zoom
- Performance toggles
- (Future) ImGui layout merging

Settings file:

    Tilemap_editor/config/editor_settings.json

Principle: Pure data + JSON serialization. No UI logic.

---

### 3. Panels
Self‑contained UI modules.

Examples:

- MenuBarPanel
- ToolsPanel
- TilemapViewportPanel
- TileRegistryPanel

Panels:

- Draw their own ImGui UI
- Access settings via EditorApp::getSettings()
- Never load/save files
- Never manage lifecycle

Principle: Panels depend on EditorApp; EditorApp does not depend on panels.

---

### 4. Rendering Helpers
Utility subsystems (e.g., GridRenderer).

- Perform drawing or calculations
- Do not own persistent state
- Are used by panels or the viewport

Principle: Stateless helpers, not managers.

---

## Data Flow Summary

    EditorApp
       ├── loads EditorSettings
       ├── creates Panels
       ├── provides settings to Panels
       └── saves EditorSettings on shutdown

Panels → read/write → EditorSettings  
EditorSettings → persists → JSON  
EditorApp → orchestrates → everything

---

## Adding New Features

### Add a new panel

1. Create YourPanel.h/.cpp
2. Inherit from EditorPanel
3. Implement draw()
4. Register it in EditorApp::createPanels()
5. Access settings via:

        auto& settings = app.getSettings();

---

### Add new settings

1. Add fields to EditorSettings.h
2. Update:
       applyDefaults()
       fromJson()
       toJson()
3. Panels can now use the new setting

---

### Add rendering helpers

1. Create a subsystem class (e.g., ChunkRenderer)
2. Panels call it directly
3. It should not store persistent state
4. It should not depend on EditorApp

---

### Add new tools or modes

- Add a new panel
- Or extend ToolsPanel
- Persistent tool state → EditorSettings
- Temporary tool state → panel local variables

---

## Architectural Principles

- No circular includes  
  Use forward declarations in headers; include full headers only in .cpp.

- EditorApp owns the lifecycle  
  Nothing else loads/saves settings or configures ImGui.

- EditorSettings owns persistence  
  JSON in, JSON out.

- Panels own UI  
  They draw themselves and nothing else.

- Renderers own drawing helpers  
  They never store persistent state.
