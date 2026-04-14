# AUDIO_DESIGN.md  
**Audio Subsystem Design Document**

---

## 1. Overview

The audio subsystem provides **deterministic, registry‑driven sound and music playback** integrated with the engine architecture.  
It follows the same rules as TextureManager, TilesetRegistry, and ChunkRegistry.

### Core principles:
- All audio metadata is defined in **AudioRegistry.json**.
- All audio files are loaded by **ResourceLoader**.
- **AudioManager** stores runtime handles only.
- **SoundSystem** triggers playback based on **ECS events**.
- **GameControlLoop** wires the subsystem into the engine lifecycle.
- **No subsystem performs file I/O**.

---

## 2. Dependency Diagram

```
          +------------------+
          |  AudioRegistry   |  (JSON metadata)
          +------------------+
                    ^
                    | parsed by
                    |
          +------------------+          +--------------------+
          |   SystemLoader   |--------->|   ResourceLoader   |
          +------------------+          +--------------------+
                    |                            |
                    | provides handles           | loads audio files
                    v                            v
          +------------------+          +--------------------+
          |   AudioManager   |<---------|  SDL_mixer backend |
          +------------------+          +--------------------+
                    ^
                    |
          +------------------+
          |   AudioSystem    |  (ECS System)
          +------------------+
                    ^
                    |
          +------------------+
          |  SoundComponent  |  (ECS Component)
          +------------------+

          +------------------+
          | GameControlLoop  |
          +------------------+
                 |
                 v
          registers AudioSystem,
          passes AudioManager reference
```

---

## 3. AudioRegistry.json Schema

### File location:
`Data/AudioRegistry.json`

### Schema:
```jsonc
{
  "sfx": {
    "goblin_hit": {
      "path": "audio/sfx/goblin_hit.wav",
      "volume": 96
    }
  },
  "music": {
    "dungeon_theme": {
      "path": "audio/music/dungeon_theme.ogg",
      "volume": 100
    }
  }
}
```

### Rules:
- Keys are **audio IDs** referenced by SoundComponent and AudioSystem.
- `path` is resolved by SystemLoader + ResourceLoader.
- `volume` is optional; final volume = registry volume × GameConfig volume.

---

## 4. Component Responsibilities

### 4.1 AudioManager
**Responsibilities**
- Store runtime handles for SFX/Music.
- Provide playback API: PlaySFX, PlayMusic, StopMusic.
- Manage volume/mute state.

**Non‑Responsibilities**
- No file I/O.
- No JSON parsing.
- No SDL_mixer loading.
- No ECS logic.

---

### 4.2 AudioRegistry
**Responsibilities**
- Parse AudioRegistry.json.
- Store metadata (path, default volume).
- Provide lookup for ResourceLoader.

**Non‑Responsibilities**
- No file loading.
- No playback.

---

### 4.3 SoundComponent
**Responsibilities**
- Store audio IDs for entity events:
  - onHit, onDeath, onSpawn, onPickup, footstep.

**Non‑Responsibilities**
- No playback logic.

---

### 4.4 AudioSystem
**Responsibilities**
- ECS system that:
  - Reads SoundComponent.
  - Reads event components (DamageEvent, DeathEvent, movement).
  - Calls AudioManager::PlaySFX().

**Non‑Responsibilities**
- No file I/O.
- No registry parsing.

---

### 4.5 LoadAudioData / SystemLoader
**Responsibilities**
- Parse AudioRegistry.json.
- Load audio files via ResourceLoader.
- Register handles with AudioManager.
- Apply GameConfig audio settings.

**Non‑Responsibilities**
- No playback.
- No ECS logic.

---

### 4.6 GameControlLoop Integration
**Responsibilities**
- Own AudioManager instance.
- Register AudioSystem at SystemOrder::Audio.
- Optionally trigger background music.

**Non‑Responsibilities**
- No JSON parsing.
- No file loading.

---

## 5. Initialization & Shutdown Order

### Initialization
1. SystemLoader loads AudioRegistry.json.
2. ResourceLoader loads audio files.
3. AudioManager receives handles.
4. GameControlLoop registers AudioSystem.
5. Optional: PlayMusic("dungeon_theme").

### Shutdown
1. GameControlLoop destroys systems.
2. AudioManager releases runtime handles.

---

## 6. Architectural Rules (Summary)

- All audio metadata is registry‑driven.
- All audio files are loaded by ResourceLoader.
- Subsystems must not load files.
- AudioManager holds runtime handles only.
- SoundSystem triggers playback based on ECS events.
- No SDL_mixer calls outside backend loader.

# Audio Subsystem — Code Skeletons  
*(Headers only, no SDL calls, no file I/O)*

---

## 1. AudioManager.h

```cpp
#pragma once
#include <string>
#include <unordered_map>

namespace Game
{
    class AudioManager
    {
    public:
        using SfxHandle   = void*; // backend-specific
        using MusicHandle = void*; // backend-specific

        AudioManager() = default;

        // Registration (called by ResourceLoader)
        void RegisterSFX(const std::string& id, SfxHandle handle);
        void RegisterMusic(const std::string& id, MusicHandle handle);

        // Playback API
        void PlaySFX(const std::string& id);
        void PlayMusic(const std::string& id);
        void StopMusic();

        // Volume / mute
        void SetSFXVolume(int volume);
        void SetMusicVolume(int volume);
        void Mute();
        void Unmute();
        bool IsMuted() const;

    private:
        std::unordered_map<std::string, SfxHandle>   m_sfx;
        std::unordered_map<std::string, MusicHandle> m_music;

        int  m_sfxVolume   = 100;
        int  m_musicVolume = 100;
        bool m_muted       = false;
    };
}
```

---

## 2. AudioRegistry.h

```cpp
#pragma once
#include <string>
#include <unordered_map>
#include <optional>

namespace Game
{
    struct AudioEntry
    {
        std::string path;
        int         defaultVolume = 100;
    };

    class AudioRegistry
    {
    public:
        static bool LoadFromJson(const std::string& fullPath);

        static std::optional<AudioEntry> GetSfx(const std::string& id);
        static std::optional<AudioEntry> GetMusic(const std::string& id);

        static const std::unordered_map<std::string, AudioEntry>& GetAllSfx();
        static const std::unordered_map<std::string, AudioEntry>& GetAllMusic();

    private:
        static std::unordered_map<std::string, AudioEntry> s_sfx;
        static std::unordered_map<std::string, AudioEntry> s_music;
    };
}
```

---

## 3. SoundComponent.h

```cpp
#pragma once
#include <string>

namespace ECS
{
    struct SoundComponent
    {
        std::string onHit;
        std::string onDeath;
        std::string onSpawn;
        std::string onPickup;
        std::string footstep;
    };
}
```

---

## 4. AudioSystem.h

```cpp
#pragma once
#include "ECS/System.h"

namespace Game { class AudioManager; }

namespace ECS
{
    class AudioSystem : public System
    {
    public:
        explicit AudioSystem(Game::AudioManager* audioManager);

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

    private:
        Game::AudioManager* m_audioManager = nullptr;
    };
}
```

---

## 5. LoadAudioData.h

```cpp
#pragma once
#include <string>

namespace Game
{
    class AudioManager;

    bool LoadAudioData(const std::string& dataRoot,
                       AudioManager& audioManager);
}
```
# 7. AudioRegistry.json Template (Full Example)

```json
{
  "sfx": {
    "goblin_hit": {
      "path": "audio/sfx/goblin_hit.wav",
      "volume": 90
    },
    "player_attack": {
      "path": "audio/sfx/player_attack.wav",
      "volume": 100
    },
    "footstep": {
      "path": "audio/sfx/footstep.wav",
      "volume": 70
    }
  },
  "music": {
    "dungeon_theme": {
      "path": "audio/music/dungeon_theme.ogg",
      "volume": 100
    },
    "boss_theme": {
      "path": "audio/music/boss_theme.ogg",
      "volume": 110
    }
  }
}
```

---

# 8. SystemLoader Modifications (Skeleton)

```cpp
// SystemLoader.cpp (excerpt)

#include "Engine/Audio/LoadAudioData.h"
#include "Engine/Audio/AudioManager.h"
#include "Engine/Resources/AudioRegistry.h"

bool SystemLoader::LoadAll(const std::string& dataRoot,
                           Game::AudioManager& audioManager)
{
    // Load AudioRegistry.json
    const std::string audioRegistryPath = dataRoot + "/AudioRegistry.json";
    if (!Game::AudioRegistry::LoadFromJson(audioRegistryPath))
        return false;

    // Load audio files via ResourceLoader
    if (!Game::LoadAudioData(dataRoot, audioManager))
        return false;

    return true;
}
```

---

# 9. ResourceLoader Audio Backend (Skeleton)

```cpp
// ResourceLoader_Audio.cpp (new file)

#include "Engine/Audio/AudioManager.h"
#include "Engine/Resources/AudioRegistry.h"
#include <SDL_mixer.h>

namespace Game
{
    bool ResourceLoader::LoadAllAudio(AudioManager& audioManager,
                                      const std::string& dataRoot)
    {
        // Load SFX
        for (auto& [id, entry] : AudioRegistry::GetAllSfx())
        {
            std::string fullPath = dataRoot + "/" + entry.path;
            Mix_Chunk* chunk = Mix_LoadWAV(fullPath.c_str());
            if (!chunk) return false;

            audioManager.RegisterSFX(id, chunk);
        }

        // Load Music
        for (auto& [id, entry] : AudioRegistry::GetAllMusic())
        {
            std::string fullPath = dataRoot + "/" + entry.path;
            Mix_Music* music = Mix_LoadMUS(fullPath.c_str());
            if (!music) return false;

            audioManager.RegisterMusic(id, music);
        }

        return true;
    }
}
```

---

# 10. AudioSystem.cpp Event‑Handling Skeleton

```cpp
// AudioSystem.cpp

#include "AudioSystem.h"
#include "Engine/Audio/AudioManager.h"
#include "ECS/Components/SoundComponent.h"
#include "ECS/Components/DamageEventComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/MovementComponent.h"

namespace ECS
{
    AudioSystem::AudioSystem(Game::AudioManager* audioManager)
        : m_audioManager(audioManager)
    {}

    void AudioSystem::Update(EntityRegistry& registry,
                             ComponentManager& components,
                             float dt)
    {
        components.ForEach<SoundComponent>(
            [&](Entity e, SoundComponent& sound)
            {
                // OnHit
                if (components.Has<DamageEventComponent>(e))
                {
                    if (!sound.onHit.empty())
                        m_audioManager->PlaySFX(sound.onHit);
                }

                // OnDeath
                if (components.Has<HealthComponent>(e))
                {
                    auto& health = components.Get<HealthComponent>(e);
                    if (health.justDied && !sound.onDeath.empty())
                        m_audioManager->PlaySFX(sound.onDeath);
                }

                // Footsteps
                if (components.Has<MovementComponent>(e))
                {
                    auto& move = components.Get<MovementComponent>(e);
                    if (move.isRunning && !sound.footstep.empty())
                        m_audioManager->PlaySFX(sound.footstep);
                }
            }
        );
    }
}
```
# 11. GameControlLoop Wiring (Skeleton)

```cpp
// GameControlLoop.h (excerpt)

#pragma once
#include "Engine/Audio/AudioManager.h"

namespace Game
{
    class GameControlLoop
    {
    public:
        bool Init(const std::string& dataRoot);

    private:
        AudioManager m_audioManager;   // Owned by GameControlLoop
    };
}
```

---

```cpp
// GameControlLoop.cpp (excerpt)

#include "GameControlLoop.h"
#include "Engine/System/SystemLoader.h"
#include "ECS/Systems/AudioSystem.h"
#include "ECS/SystemManager.h"
#include "Engine/System/SystemOrder.h"

namespace Game
{
    bool GameControlLoop::Init(const std::string& dataRoot)
    {
        // 1. Load all engine data (including audio registry + audio files)
        if (!SystemLoader::LoadAll(dataRoot, m_audioManager))
        {
            // Log failure through DebugOverlay or engine logger
            return false;
        }

        // 2. Register AudioSystem at SystemOrder::Audio
        ECS::SystemManager::Get().Register<ECS::AudioSystem>(
            SystemOrder::Audio,
            &m_audioManager
        );

        // 3. Optional: start background music
        m_audioManager.PlayMusic("dungeon_theme");

        return true;
    }
}
```

---

### Notes

- **GameControlLoop owns AudioManager** — no raw pointers passed around.
- **SystemLoader::LoadAll()** loads:
  - AudioRegistry.json
  - Audio files via ResourceLoader
  - Registers handles with AudioManager
- **AudioSystem** is registered at `SystemOrder::Audio` (505).
- **GameControlLoop** may trigger background music at level start.
- No file I/O, no SDL calls, no JSON parsing inside GameControlLoop.

