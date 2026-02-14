# Dungeon Game

## Description
- We’re working with a team of 5 undergraduate computer science students (Elisee Bamba, Jayden Castruita, Dayton Deatherage, Conan Doyle, Kory Estrada) who will collaborate closely on design, coding, testing, and iteration.
- We’re creating a fast-paced 2D side-scrolling action-roguelite game featuring procedurally generated dungeons, real-time platforming, satisfying combat, random loot, permadeath, and meta-progression unlocks.
- We’re doing it for fellow students, indie game fans, roguelite enthusiasts, and anyone who enjoys challenging, replayable pixel-art platformers.
- We’re doing this to build a highly replayable, addictive game that showcases strong C++ skills while delivering pure fun through tight controls, procedural variety, and rewarding "one more run" gameplay. The impact we hope to make is inspiring more students to dive into game development, demonstrate professional software engineering practices in a team setting, and create something portfolio-worthy that brings joy and excitement to players facing the curse of endless dungeon runs.

## Table of Contents
* [General Info](#general-information)
* [Technologies Used](#technologies-used)
* [Features](#features)


## General Information
![Example screenshot](https://shared.fastly.steamstatic.com/store_item_assets/steam/apps/588650/ss_7bde51ea6c8f6289e85ea1d8c1c941e1f8bfee91.1920x1080.jpg?t=1761123066)
- What’s missing from our project:  
  We could use more pixel art expertise or pre-made assets for polish (since we're focusing on code), additional playtesters for balancing difficulty, and perhaps funding for better audio/music tracks.


## Technologies Used
- SDL2 — Core library for window creation, input handling, rendering, and events: [https://www.libsdl.org/](https://www.libsdl.org/)  
- SDL2_image — For loading PNG sprite sheets: [https://www.libsdl.org/projects/SDL_image/](https://www.libsdl.org/projects/SDL_image/)  
- SDL2_ttf — For rendering UI text and fonts: [https://www.libsdl.org/projects/SDL_ttf/](https://www.libsdl.org/projects/SDL_ttf/)  
- SDL2_mixer — For sound effects and background music: [https://www.libsdl.org/projects/SDL_mixer/](https://www.libsdl.org/projects/SDL_mixer/)  
- CMake — Build system for cross-platform compilation and asset management: [https://cmake.org/](https://cmake.org/)  
- Custom C++ (C++17/20 features) for game logic, physics (AABB collisions), procedural generation (cellular automata + chunk stitching), animations, and state machines.  
- Optional: Dear ImGui for debug tools, JSON (e.g., nlohmann/json) for data-driven weapon/monster configs.


## Features
- Procedural Chunk-Based Level Generation  
   - What it does: Generates connected side-scrolling level chunks using simple cellular automata or template stitching to create platforms, walls, vertical drops, and an exit door at the far right.  
   - Who or what uses it: The game world / player — provides fresh layouts every run; used by the rendering and camera systems.

- Player Real-Time Movement & Platforming  
   - What it does: Handles run, sprint, variable jump height, dash (with brief invulnerability), coyote time, and jump buffering for responsive controls.  
   - Who or what uses it: The player character — core input and physics system that makes the game feel good to control.

- Basic Melee Combat & Enemy AI  
   - What it does: Implements simple sword attacks (with combos), collision-based damage, and basic enemy behaviors (patrol + attack when in range).  
   - Who or what uses it: Player and enemies — enables core combat loop and risk/reward in exploration.

- Tile-Based Rendering & Scrolling Camera  
   - What it does: Renders a tile map from generated data with parallax background layers and a camera that follows the player smoothly.  
   - Who or what uses it: The visual engine — makes the dungeon feel alive and side-scrolling.

- Simple Permadeath & Score Tracking  
   - What it does: Tracks player depth, kills, and basic score; on death, reset to main menu with high-score display.  
   - Who or what uses it: Player and leaderboard — provides roguelite replay motivation and end-of-run feedback.