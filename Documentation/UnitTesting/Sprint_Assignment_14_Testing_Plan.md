# Sprint Assignment 14 — Unit Testing Plan

## Project Technology

The project is written in **C++**.

Testing framework selected: **Google Test (gTest)**.

---

## Team Members

1. [Conan — Audio Subsystem](#conan--audio-subsystem)
2. [Dayton — Backdrop Registry System](#dayton--backdrop-registry-system)
3. [Eli — TBD](#eli--tbd)
4. [Jayden — TBD](#jayden--tbd)
5. [Kory — TBD](#kory--tbd)

---

# Conan — Audio Subsystem

## Test Set Overview

This section includes three unit tests focused on the **audio registration and management system**:

1. AudioRegistry loads and retrieves a valid SFX clip.
2. AudioRegistry rejects an invalid file path.
3. AudioManager handles duplicate key registration.

All tests are designed as **true unit tests** using controlled, in-memory data structures.
No rendering, file I/O, or external systems (e.g., SDL, audio hardware) are involved.

---

## Test 1 — AudioRegistry Valid SFX Loading

### Feature

Audio asset registration and retrieval system.

### Code Under Test

* `AudioRegistry`
* `AudioRegistry::loadSFX`
* `AudioRegistry::getSFX`

### Purpose

Verify that a valid sound effect can be registered with a known-good file path and retrieved correctly by key.

### Fields Tested

* `key` (string identifier)
* returned audio clip (non-null)
* registry collection size

### Test Strategy

A sound effect is registered using `AudioRegistry::loadSFX(key, path)` with a valid path (e.g., `"sfx/sword_hit.wav"`).

The clip is then retrieved using `AudioRegistry::getSFX(key)`.

### Expected Result

* `loadSFX()` completes without throwing an exception
* `getSFX(key)` returns a valid, non-null audio clip
* Registry internal collection size increases by exactly one

---

## Test 2 — AudioRegistry Invalid Path Rejection

### Feature

Input validation for audio asset registration.

### Code Under Test

* `AudioRegistry::loadSFX`

### Purpose

Ensure that invalid or nonexistent file paths are rejected and do not corrupt registry state.

### Fields Tested

* `path` (invalid/empty condition)
* exception or failure return value
* registry collection size (unchanged)

### Test Strategy

A sound effect is registered using `AudioRegistry::loadSFX(key, path)` with an invalid path (e.g., `"sfx/nonexistent_file.wav"` or `""`).

### Expected Result

* `loadSFX()` throws an appropriate exception (`IllegalArgumentException`, `FileNotFoundException`, or custom `AudioLoadException`) **or** returns a clearly defined failure indicator
* Registry does **not** store a null or corrupted entry under the given key
* Registry collection size remains unchanged
* No silent failure — caller receives an unambiguous signal that loading failed

---

## Test 3 — AudioManager Duplicate Registration Handling

### Feature

Key uniqueness enforcement in the audio management layer.

### Code Under Test

* `AudioManager::register`
* `AudioManager::get`

### Purpose

Ensure that registering two different audio clips under the same key produces a predictable, well-defined outcome rather than silent data loss.

### Fields Tested

* `key` (duplicate condition)
* returned audio clip identity
* registry collection size
* boolean return value or exception

### Test Strategy

An audio clip is registered under a key (e.g., `"bgm_dungeon"`) using `AudioManager::register(key, clip)`.

A **different** clip is then registered under the **same** key.

The system response is observed — reject, overwrite, or warning.

### Expected Result

| Strategy | Outcome |
|---|---|
| **Reject duplicate** | Second `register()` throws exception or returns `false`; `get()` returns original clip; size unchanged |
| **Overwrite** | Second `register()` succeeds; `get()` returns new clip; size unchanged; warning logged |

* Registry never contains two entries for the same key
* System does not silently discard the first clip without feedback

---

## Notes on Test Design

Tests intentionally use **isolated synthetic data** rather than full production assets.

This ensures:

* Deterministic behavior
* No dependency on SDL or audio hardware
* No dependency on file I/O
* True unit-level validation (not integration testing)
* Fast and reliable execution

---

# Dayton — Backdrop Registry System

## Test Set Overview

This section includes three unit tests focused on the **layered parallax backdrop system**:

1. BackdropRegistry registers and returns layered backdrop stack data.
2. BackdropRegistry rejects invalid stacks with no layers.
3. BackdropRegistry rejects invalid stacks with improper IDs.

All tests are designed as **true unit tests** using controlled, in-memory data structures.
No rendering, file I/O, or external systems (e.g., SDL, textures) are involved.

---

## Test 1 — BackdropRegistry Stack Storage & Retrieval

### Feature

Layered parallax backdrop system.

### Code Under Test

* `BackdropRegistry`
* `BackdropStackDefinition`
* `BackdropLayerDefinition`

### Purpose

Verify that a valid backdrop stack can be registered and retrieved correctly, and that all layer data is preserved.

### Fields Tested

* `id`
* `name`
* `layers`
* `textureId`
* `mode`
* `parallaxX`
* `parallaxY`
* `overscan`

### Test Strategy

A fully constructed `BackdropStackDefinition` is created in memory with multiple layers and registered using `BackdropRegistry::Register()`.

The stack is then retrieved using `BackdropRegistry::Get(id)`.

### Expected Result

* `Register()` returns `true`
* `Get(id)` returns a valid stack
* Retrieved stack contains:

  * correct number of layers
  * identical field values for each layer

---

## Test 2 — BackdropRegistry Rejects Empty Stack

### Feature

Input validation for backdrop stack registration.

### Code Under Test

* `BackdropRegistry::Register`

### Purpose

Ensure that invalid backdrop stacks (with no layers) are rejected and not stored in the registry.

### Fields Tested

* `layers` (empty condition)
* boolean return value

### Test Strategy

A `BackdropStackDefinition` is created with:

* valid `id`
* valid `name`
* **no layers**

The stack is passed to `Register()`.

### Expected Result

* `Register()` returns `false`
* Stack is NOT added to the registry
* System remains stable (no crash, no undefined behavior)

---

## Test 3 — BackdropRegistry Rejects Invalid ID

### Feature

Validation of backdrop stack identifiers.

### Code Under Test

* `BackdropRegistry::Register`

### Purpose

Ensure that invalid IDs (e.g., `0`) are rejected and do not corrupt registry state.

### Fields Tested

* `id`
* boolean return value

### Test Strategy

A `BackdropStackDefinition` is created with:

* `id = 0` (invalid)
* at least one valid layer

The stack is passed to `Register()`.

### Expected Result

* `Register()` returns `false`
* Stack is NOT stored in the registry
* No side effects occur in existing registry data

---

## Notes on Test Design

Tests intentionally use **isolated synthetic data** rather than full production assets.

This ensures:

* Deterministic behavior
* No dependency on SDL or rendering systems
* No dependency on file I/O or JSON parsing
* True unit-level validation (not integration testing)
* Fast and reliable execution

---

# Eli — TBD

> **Status:** Awaiting test selection. Fill in the sections below following the format above.

## Test Set Overview

_To be determined._

## Test 1 — _[TBD]_

### Feature
_To be determined._

### Code Under Test
_To be determined._

### Purpose
_To be determined._

### Fields Tested
_To be determined._

### Test Strategy
_To be determined._

### Expected Result
_To be determined._

---

## Test 2 — _[TBD]_

### Feature
_To be determined._

### Code Under Test
_To be determined._

### Purpose
_To be determined._

### Fields Tested
_To be determined._

### Test Strategy
_To be determined._

### Expected Result
_To be determined._

---

## Test 3 — _[TBD]_

### Feature
_To be determined._

### Code Under Test
_To be determined._

### Purpose
_To be determined._

### Fields Tested
_To be determined._

### Test Strategy
_To be determined._

### Expected Result
_To be determined._

---

# Jayden — TBD

> **Status:** Awaiting test selection. Fill in the sections below following the format above.

## Test Set Overview

_To be determined._

## Test 1 — _[TBD]_

### Feature
_To be determined._

### Code Under Test
_To be determined._

### Purpose
_To be determined._

### Fields Tested
_To be determined._

### Test Strategy
_To be determined._

### Expected Result
_To be determined._

---

## Test 2 — _[TBD]_

### Feature
_To be determined._

### Code Under Test
_To be determined._

### Purpose
_To be determined._

### Fields Tested
_To be determined._

### Test Strategy
_To be determined._

### Expected Result
_To be determined._

---

## Test 3 — _[TBD]_

### Feature
_To be determined._

### Code Under Test
_To be determined._

### Purpose
_To be determined._

### Fields Tested
_To be determined._

### Test Strategy
_To be determined._

### Expected Result
_To be determined._

---

# Kory — TBD

> **Status:** Awaiting test selection. Fill in the sections below following the format above.

## Test Set Overview

_To be determined._

## Test 1 — _[TBD]_

### Feature
_To be determined._

### Code Under Test
_To be determined._

### Purpose
_To be determined._

### Fields Tested
_To be determined._

### Test Strategy
_To be determined._

### Expected Result
_To be determined._

---

## Test 2 — _[TBD]_

### Feature
_To be determined._

### Code Under Test
_To be determined._

### Purpose
_To be determined._

### Fields Tested
_To be determined._

### Test Strategy
_To be determined._

### Expected Result
_To be determined._

---

## Test 3 — _[TBD]_

### Feature
_To be determined._

### Code Under Test
_To be determined._

### Purpose
_To be determined._

### Fields Tested
_To be determined._

### Test Strategy
_To be determined._

### Expected Result
_To be determined._

---

## Summary

| Team Member | Test 1 | Test 2 | Test 3 |
|---|---|---|---|
| **Conan** | AudioRegistry — Valid SFX Loading | AudioRegistry — Invalid Path Rejection | AudioManager — Duplicate Registration |
| **Dayton** | BackdropRegistry — Stack Storage & Retrieval | BackdropRegistry — Rejects Empty Stack | BackdropRegistry — Rejects Invalid ID |
| **Eli** | _TBD_ | _TBD_ | _TBD_ |
| **Jayden** | _TBD_ | _TBD_ | _TBD_ |
| **Kory** | _TBD_ | _TBD_ | _TBD_ |

---

*End of Unit Test Planning Document*
