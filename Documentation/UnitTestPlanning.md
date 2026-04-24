# DungeonGame — Unit Test Planning Document

**Project:** DungeonGame  
**Repository Path:** `dungeongame/Documentation/UnitTestPlanning.md`  
**Date:** April 24, 2026  
**Team Members:** Conan, Dayton, Eli, Jayden, Kory

---

## Table of Contents

1. [Conan — Audio Subsystem](#conan--audio-subsystem)
2. [Dayton — Backdrop Registry System](#dayton--backdrop-registry-system)
3. [Eli — TBD](#eli--tbd)
4. [Jayden — TBD](#jayden--tbd)
5. [Kory — TBD](#kory--tbd)

---

## Conan — Audio Subsystem

### Test 1: AudioRegistry — Valid SFX Loading

**Feature Under Test**  
The `AudioRegistry` class's ability to load and store a sound effect (SFX) from a valid file path, making it available for playback by other subsystems.

**Target Method(s)**  
- `AudioRegistry.loadSFX(String key, String path)`  
- `AudioRegistry.getSFX(String key)`

**Test Description**  
Register a sound effect using a known-good file path (e.g., `"sfx/sword_hit.wav"`). After registration, retrieve the sound by its key and verify that a non-null audio resource is returned and correctly associated with the provided key.

**Expected Behavior**  
- `loadSFX` completes without throwing an exception.  
- `getSFX` returns a valid, non-null audio clip matching the registered key.  
- The registry's internal collection size increases by exactly one.

**Rationale**  
Valid SFX loading is the foundational happy-path operation of the audio system. If the registry cannot reliably store and retrieve a sound from a correct path, no downstream playback, mixing, or event-driven audio can function. This test confirms the core contract of the registry before any edge cases are explored.

---

### Test 2: AudioRegistry — Invalid Path Rejection

**Feature Under Test**  
The `AudioRegistry` class's error-handling behavior when a caller attempts to load a sound effect from a file path that does not exist or is malformed.

**Target Method(s)**  
- `AudioRegistry.loadSFX(String key, String path)`

**Test Description**  
Attempt to register a sound effect using an invalid file path (e.g., `"sfx/nonexistent_file.wav"` or an empty string `""`). Observe whether the registry correctly rejects the operation and maintains a consistent internal state.

**Expected Behavior**  
- `loadSFX` throws an appropriate exception (e.g., `IllegalArgumentException`, `FileNotFoundException`, or a custom `AudioLoadException`) **or** returns a clearly defined failure indicator, depending on the implementation contract.  
- The registry does **not** store a null or corrupted entry under the given key.  
- The registry's internal collection size remains unchanged.  
- No silent failure occurs — the caller receives an unambiguous signal that loading failed.

**Rationale**  
Invalid paths are one of the most common runtime errors in asset-heavy games — typos in filenames, missing files after a build, or paths that work on one OS but not another. If the registry silently swallows a bad path and stores a null clip, the failure surfaces much later as a `NullPointerException` during gameplay, far from the actual root cause. This test ensures fail-fast behavior at the point of registration.

---

### Test 3: AudioManager — Duplicate Registration Handling

**Feature Under Test**  
The `AudioManager` class's behavior when the same audio key is registered more than once, ensuring the system enforces uniqueness or handles overwrites predictably.

**Target Method(s)**  
- `AudioManager.register(String key, AudioClip clip)`  
- `AudioManager.get(String key)`

**Test Description**  
Register an audio clip under a key (e.g., `"bgm_dungeon"`), then attempt to register a **different** clip under the **same** key. Verify the system's response — whether it rejects the duplicate, overwrites the original, or logs a warning — and confirm the registry remains in a valid, predictable state afterward.

**Expected Behavior**  

| Strategy | Expected Outcome |
|---|---|
| **Reject duplicate** | Second `register` call throws an exception or returns `false`; `get("bgm_dungeon")` still returns the original clip; collection size unchanged. |
| **Overwrite** | Second `register` call succeeds; `get("bgm_dungeon")` returns the new clip; collection size unchanged; a warning is logged. |

- Regardless of strategy, the registry never contains two entries for the same key.  
- The system does not silently discard the first clip without any feedback to the caller.

**Rationale**  
Duplicate keys are a subtle, high-impact bug vector. In a game with dozens of audio assets loaded across multiple modules, two systems independently registering under the same key can silently clobber each other's audio. Testing duplicate handling explicitly locks in the design contract and prevents regressions when new contributors add audio assets.

---

## Dayton — Backdrop Registry System

### Test 1: BackdropRegistry — Valid Stack Registration and Retrieval

**Feature Under Test**  
The `BackdropRegistry` class's ability to register a fully defined `BackdropStackDefinition` and retrieve it by ID, returning correct layer data including texture references and parallax parameters.

**Target Method(s)**  
- `BackdropRegistry.Register(BackdropStackDefinition stack)` → returns `bool`  
- `BackdropRegistry.Get(string id)` → returns `BackdropStackDefinition`

**Data Structures Under Test**  
- `BackdropStackDefinition` — fields: `id`, `layers`  
- `BackdropLayerDefinition` — fields: `textureId`, `mode`, `parallaxX`, `parallaxY`, `overscan`

**Test Description**  
Construct a `BackdropStackDefinition` with a valid `id` and one or more `BackdropLayerDefinition` entries populated with known field values. Call `Register` and assert it returns `true`. Then call `Get` with the same ID and verify the returned definition matches all original field values — `id`, layer count, and each layer's `textureId`, `mode`, `parallaxX`, `parallaxY`, and `overscan`.

**Expected Behavior**  
- `Register` returns `true`.  
- `Get` returns a non-null `BackdropStackDefinition` whose fields exactly match the registered data.  
- All `BackdropLayerDefinition` field values (`textureId`, `mode`, `parallaxX`, `parallaxY`, `overscan`) round-trip without loss or mutation.

**Rationale**  
The backdrop registry is the single source of truth for layered parallax configurations. If registration or retrieval corrupts or drops any field — especially floating-point parallax values or overscan flags — the visual output of every backdrop in the game is compromised. This happy-path test validates the full round-trip contract using isolated in-memory data with no external dependencies.

---

### Test 2: BackdropRegistry — Rejection of Empty Stack

**Feature Under Test**  
The `BackdropRegistry` class's input validation when a caller attempts to register a `BackdropStackDefinition` that contains zero layers.

**Target Method(s)**  
- `BackdropRegistry.Register(BackdropStackDefinition stack)` → returns `bool`

**Test Description**  
Construct a `BackdropStackDefinition` with a valid `id` but an empty `layers` list (zero `BackdropLayerDefinition` entries). Call `Register` and assert it returns `false`. Then call `Get` with the same ID and verify it returns `null` or a sentinel indicating the stack was not stored.

**Expected Behavior**  
- `Register` returns `false`.  
- The registry does **not** store the empty stack.  
- `Get` for the same ID returns `null` / not-found.  
- No exception is thrown — the method uses its return value to signal rejection.

**Rationale**  
An empty backdrop stack is semantically invalid — it would render nothing and waste draw calls or, worse, cause index-out-of-bounds errors in the rendering loop. Validating at registration time prevents these malformed definitions from entering the system and surfacing as hard-to-trace runtime errors downstream.

---

### Test 3: BackdropRegistry — Rejection of Invalid ID

**Feature Under Test**  
The `BackdropRegistry` class's behavior when `Get` is called with an ID that was never registered.

**Target Method(s)**  
- `BackdropRegistry.Get(string id)` → returns `BackdropStackDefinition`

**Test Description**  
Without registering any stacks, call `Get` with a non-existent ID string (e.g., `"no_such_backdrop"`). Verify the method returns `null` or a clearly defined not-found indicator rather than throwing an unhandled exception or returning a default-constructed object with garbage field values.

**Expected Behavior**  
- `Get` returns `null` or an equivalent not-found sentinel.  
- No exception is thrown.  
- The registry's internal state is unmodified by the failed lookup.

**Rationale**  
Invalid ID lookups are inevitable during development — renamed assets, typos in map files, or race conditions during level loading. The registry must handle these gracefully so that callers can implement fallback logic (e.g., a default sky backdrop) rather than crashing. This test locks in the not-found contract.

---

## Eli — TBD

> **Status:** Awaiting test selection.

### Test 1: _[Placeholder — Feature/Class TBD]_

**Feature Under Test** — _To be determined._  
**Target Method(s)** — _To be determined._  
**Test Description** — _To be determined._  
**Expected Behavior** — _To be determined._  
**Rationale** — _To be determined._

---

### Test 2: _[Placeholder — Feature/Class TBD]_

**Feature Under Test** — _To be determined._  
**Target Method(s)** — _To be determined._  
**Test Description** — _To be determined._  
**Expected Behavior** — _To be determined._  
**Rationale** — _To be determined._

---

### Test 3: _[Placeholder — Feature/Class TBD]_

**Feature Under Test** — _To be determined._  
**Target Method(s)** — _To be determined._  
**Test Description** — _To be determined._  
**Expected Behavior** — _To be determined._  
**Rationale** — _To be determined._

---

## Jayden — TBD

> **Status:** Awaiting test selection.

### Test 1: _[Placeholder — Feature/Class TBD]_

**Feature Under Test** — _To be determined._  
**Target Method(s)** — _To be determined._  
**Test Description** — _To be determined._  
**Expected Behavior** — _To be determined._  
**Rationale** — _To be determined._

---

### Test 2: _[Placeholder — Feature/Class TBD]_

**Feature Under Test** — _To be determined._  
**Target Method(s)** — _To be determined._  
**Test Description** — _To be determined._  
**Expected Behavior** — _To be determined._  
**Rationale** — _To be determined._

---

### Test 3: _[Placeholder — Feature/Class TBD]_

**Feature Under Test** — _To be determined._  
**Target Method(s)** — _To be determined._  
**Test Description** — _To be determined._  
**Expected Behavior** — _To be determined._  
**Rationale** — _To be determined._

---

## Kory — TBD

> **Status:** Awaiting test selection.

### Test 1: _[Placeholder — Feature/Class TBD]_

**Feature Under Test** — _To be determined._  
**Target Method(s)** — _To be determined._  
**Test Description** — _To be determined._  
**Expected Behavior** — _To be determined._  
**Rationale** — _To be determined._

---

### Test 2: _[Placeholder — Feature/Class TBD]_

**Feature Under Test** — _To be determined._  
**Target Method(s)** — _To be determined._  
**Test Description** — _To be determined._  
**Expected Behavior** — _To be determined._  
**Rationale** — _To be determined._

---

### Test 3: _[Placeholder — Feature/Class TBD]_

**Feature Under Test** — _To be determined._  
**Target Method(s)** — _To be determined._  
**Test Description** — _To be determined._  
**Expected Behavior** — _To be determined._  
**Rationale** — _To be determined._

---

## Summary Table

| Team Member | Test 1 | Test 2 | Test 3 |
|---|---|---|---|
| **Conan** | AudioRegistry — Valid SFX Loading | AudioRegistry — Invalid Path Rejection | AudioManager — Duplicate Registration |
| **Dayton** | BackdropRegistry — Valid Stack Registration/Retrieval | BackdropRegistry — Rejection of Empty Stack | BackdropRegistry — Rejection of Invalid ID |
| **Eli** | _TBD_ | _TBD_ | _TBD_ |
| **Jayden** | _TBD_ | _TBD_ | _TBD_ |
| **Kory** | _TBD_ | _TBD_ | _TBD_ |

---

*End of Unit Test Planning Document*
