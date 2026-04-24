#  Audio Subsystem — Current Implementation + Future Roadmap

The audio subsystem is being built in phases.  
SCRUM‑273 implements the **foundation layer**, and future sprints will complete the full ECS‑driven audio pipeline described in `AUDIO_DESIGN.md`.

This document describes:

1. **The system that exists today (SCRUM‑273)**
2. **The long‑term architecture the engine is moving toward**
3. **How all pieces fit together**

---

# 1. Current Implementation (SCRUM‑273)

This is the audio system that exists in the engine *right now*.

It is deterministic, registry‑driven, and consistent with the architecture used by textures, sprites, and entity registries.

---

## 1.1 AudioRegistry.json (metadata only)

All audio metadata is defined in:

```
Data/AudioRegistry.json
```

Each entry uses **integer IDs**, **relative paths**, and may include a **human‑readable description**:

```json
{
  "id": 1,
  "path": "SFX/ui_click.wav",
  "volume": 100,
  "des": "UI click sound"
}
```

### Schema

```json
{
  "sfx": [ { ... } ],
  "music": [ { ... } ]
}
```

### Field Definitions

| Field | Type | Required | Description |
|-------|------|----------|-------------|
| `id` | int | yes | Unique integer ID used by AudioManager + AudioPlayback |
| `path` | string | yes | Relative path under the audio root directory |
| `volume` | int | no | Default volume (0–128). Defaults to 100 |
| `des` | string | no | Human‑readable description (ignored by engine) |

---

## 1.2 SystemLoader

SystemLoader is the only subsystem allowed to resolve absolute paths.

It:

- Locates `AudioRegistry.json`
- Resolves the audio root directory
- Calls `LoadAudioResources(registryPath, audioFilesBaseDir, audioManager)`

---

## 1.3 LoadAudioResources

This subsystem:

1. Parses AudioRegistry.json  
2. Iterates all SFX and music entries  
3. Builds full paths using `JoinPath`  
4. Loads SDL_mixer handles  
5. Registers them with AudioManager  

It performs **all backend loading**, but **no playback**.

---

## 1.4 AudioManager

AudioManager stores runtime handles only:

```cpp
unordered_map<int, SfxHandle>
unordered_map<int, MusicHandle>
```

It does **not**:

- load files  
- parse JSON  
- call SDL_mixer  

It is a pure runtime container.

---

## 1.5 AudioPlayback

AudioPlayback is the **only** subsystem allowed to call SDL_mixer.

It provides:

- `PlaySFX(int id)`
- `PlayMusic(int id)`
- `StopMusic()`
- `StopAllSFX()`
- Volume + mute controls

It retrieves handles from AudioManager and plays them.

---

# 2. Future Architecture (Roadmap)

These systems are **not implemented yet**, but remain part of the long‑term design.

The README preserves them so future contributors understand where the subsystem is heading.

---

## 2.1 SoundComponent (ECS)

Will store audio IDs for entity events:

- `onHit`
- `onDeath`
- `onSpawn`
- `onPickup`
- `footstep`

---

## 2.2 AudioSystem (ECS)

Will listen for gameplay events and trigger audio:

- Damage events → play hit sound  
- Death events → play death sound  
- Movement → play footsteps  
- Item pickup → play pickup sound  

This system will call:

```cpp
audioManager->PlaySFX(id);
```

---

## 2.3 GameControlLoop Integration

Future version will:

- Own AudioManager  
- Register AudioSystem at `SystemOrder::Audio`  
- Trigger background music on level load  
- Apply GameConfig audio settings  

---

## 2.4 GameConfig Integration

Future version will support:

- Master volume  
- SFX volume  
- Music volume  
- Muting  
- Per‑profile audio settings  

---

## 2.5 Deprecated: ResourceLoader

The old design used ResourceLoader for audio loading.

SCRUM‑273 replaces it with:

- `LoadAudioResources`
- `AudioRegistry`
- `AudioManager`

ResourceLoader is **removed permanently**.

---

# 3. Subsystem Responsibility Summary

| Subsystem | Current | Future |
|----------|---------|--------|
| **AudioRegistry** | Metadata only | Same |
| **LoadAudioResources** | Loads SDL handles | Same |
| **AudioManager** | Stores handles | Same |
| **AudioPlayback** | SDL_mixer playback | Same |
| **SoundComponent** | ❌ Not implemented | ✔ Planned |
| **AudioSystem (ECS)** | ❌ Not implemented | ✔ Planned |
| **GameControlLoop audio wiring** | Minimal | Full integration |

---

# 4. Summary

The audio subsystem is now:

- Deterministic  
- Registry‑driven  
- Integer‑ID based  
- SDL_mixer backed  
- Architecturally aligned with the engine  

And the README now reflects:

- The **current implementation**
- The **future ECS‑driven design**
- The **removal of ResourceLoader**
- The **new AudioRegistry.json schema**
- The **new AudioManager + AudioPlayback pipeline**
- The **optional `"des"` field for human readers**

This document serves both as a reference for the current system and a roadmap for completing the full audio architecture.
