# Sprint Assignment 14 — Test Execution & Results

## Project Technology

* Language: **C++**
* Testing Framework: **Google Test (gTest)**
* Build System: **CMake**
* Test Runner: **CTest**

---

## Team Members

1. [Conan — Audio Subsystem](#conan--audio-subsystem)
2. [Dayton — Backdrop Registry System](#dayton--backdrop-registry-system)
3. [Eli — TBD](#eli--tbd)
4. [Jayden — TBD](#jayden--tbd)
5. [Kory — TBD](#kory--tbd)

---

# Conan — Audio Subsystem

> **Status:** Awaiting test execution.

## Test Execution Environment

### Build Command

```bash
cmake --build <build-dir> --target dungeon_game_tests
```

### Test Execution Command

```bash
ctest --test-dir <build-dir> --output-on-failure
```

---

## Test Results Summary

```
_Pending — paste CTest output here after execution._
```

---

## Individual Test Results

### Test 1 — AudioRegistry Valid SFX Loading

**Test Name:**
`AudioRegistryTests.LoadsAndRetrievesValidSFX`

**Purpose:**
Verify that a valid sound effect can be registered and retrieved correctly by key.

**Result:**
⏳ Pending

**Verification:**

* _To be completed after test execution._

---

### Test 2 — AudioRegistry Invalid Path Rejection

**Test Name:**
`AudioRegistryTests.RejectsInvalidPath`

**Purpose:**
Ensure that invalid or nonexistent file paths are rejected and do not corrupt registry state.

**Result:**
⏳ Pending

**Verification:**

* _To be completed after test execution._

---

### Test 3 — AudioManager Duplicate Registration Handling

**Test Name:**
`AudioManagerTests.HandlesDuplicateRegistration`

**Purpose:**
Ensure that registering two different audio clips under the same key produces a predictable, well-defined outcome.

**Result:**
⏳ Pending

**Verification:**

* _To be completed after test execution._

---

## Observations

_To be completed after test execution._

---

## Test Design Notes

Tests intentionally use **isolated synthetic data** instead of full production assets.

This approach ensures:

* Deterministic and repeatable results
* Independence from audio hardware (SDL_mixer)
* No reliance on file I/O
* True unit-level validation of core data structures

---

## Conclusion

_To be completed after test execution._

---

# Dayton — Backdrop Registry System

## Test Execution Environment

### Build Command

```bash
cmake --build /Users/dpd36/Projects/dungeongame/build/debug --target dungeon_game_tests
```

### Test Execution Command

```bash
ctest --test-dir /Users/dpd36/Projects/dungeongame/build/debug --output-on-failure
```

---

## Test Results Summary

```
Test project /Users/dpd36/Projects/dungeongame/build/debug
    Start 1: BackdropRegistryTests.RegistersAndReturnsLayeredStack
1/3 Test #1: BackdropRegistryTests.RegistersAndReturnsLayeredStack ...   Passed    0.01 sec
    Start 2: BackdropRegistryTests.RejectsEmptyStack
2/3 Test #2: BackdropRegistryTests.RejectsEmptyStack .................   Passed    0.00 sec
    Start 3: BackdropRegistryTests.RejectsInvalidId
3/3 Test #3: BackdropRegistryTests.RejectsInvalidId ..................   Passed    0.00 sec

100% tests passed, 0 tests failed out of 3

Total Test time (real) =   0.02 sec
```

---

## Individual Test Results

### Test 1 — BackdropRegistry Stack Storage & Retrieval

**Test Name:**
`BackdropRegistryTests.RegistersAndReturnsLayeredStack`

**Purpose:**
Verify that a valid layered backdrop stack can be registered and retrieved with all data intact.

**Result:**
✅ Passed

**Verification:**

* `Register()` returned `true`
* `Get(id)` returned a valid stack
* Layer count matched expected value
* All layer fields (textureId, mode, parallax, overscan) matched inserted data

---

### Test 2 — BackdropRegistry Rejects Empty Stack

**Test Name:**
`BackdropRegistryTests.RejectsEmptyStack`

**Purpose:**
Ensure that backdrop stacks with no layers are rejected.

**Result:**
✅ Passed

**Verification:**

* `Register()` returned `false`
* Stack was not added to the registry
* No crash or instability occurred

---

### Test 3 — BackdropRegistry Rejects Invalid ID

**Test Name:**
`BackdropRegistryTests.RejectsInvalidId`

**Purpose:**
Ensure that invalid stack identifiers (e.g., `id = 0`) are rejected.

**Result:**
✅ Passed

**Verification:**

* `Register()` returned `false`
* Stack was not stored in the registry
* Registry integrity remained intact

---

## Observations

* All tests executed successfully with **0 failures**
* Execution time was extremely fast (**0.02 seconds total**), confirming:

  * No heavy dependencies (e.g., rendering, file I/O)
  * Proper isolation of unit-level logic

---

## Test Design Notes

Tests intentionally use **isolated synthetic data** instead of full production assets.

This approach ensures:

* Deterministic and repeatable results
* Independence from rendering systems (SDL, textures)
* No reliance on file I/O or external JSON data
* True unit-level validation of core data structures

---

## Conclusion

The implemented unit tests successfully validate the **core data model and validation logic** of the layered parallax backdrop system.

Specifically, they confirm:

* Correct storage and retrieval of layered backdrop stacks
* Proper rejection of invalid data inputs
* Stability of the registry under invalid conditions

All tests passed, demonstrating that the system behaves correctly under both valid and invalid scenarios.

---

# Eli — TBD

> **Status:** Awaiting test execution. Fill in the sections below following the format above.

## Test Execution Environment

### Build Command

```bash
cmake --build <build-dir> --target dungeon_game_tests
```

### Test Execution Command

```bash
ctest --test-dir <build-dir> --output-on-failure
```

---

## Test Results Summary

```
_Pending — paste CTest output here after execution._
```

---

## Individual Test Results

### Test 1 — _[TBD]_

**Test Name:** _To be determined._

**Purpose:** _To be determined._

**Result:** ⏳ Pending

**Verification:**

* _To be completed after test execution._

---

### Test 2 — _[TBD]_

**Test Name:** _To be determined._

**Purpose:** _To be determined._

**Result:** ⏳ Pending

**Verification:**

* _To be completed after test execution._

---

### Test 3 — _[TBD]_

**Test Name:** _To be determined._

**Purpose:** _To be determined._

**Result:** ⏳ Pending

**Verification:**

* _To be completed after test execution._

---

## Observations

_To be completed after test execution._

---

## Conclusion

_To be completed after test execution._

---

# Jayden — TBD

> **Status:** Awaiting test execution. Fill in the sections below following the format above.

## Test Execution Environment

### Build Command

```bash
cmake --build <build-dir> --target dungeon_game_tests
```

### Test Execution Command

```bash
ctest --test-dir <build-dir> --output-on-failure
```

---

## Test Results Summary

```
_Pending — paste CTest output here after execution._
```

---

## Individual Test Results

### Test 1 — _[TBD]_

**Test Name:** _To be determined._

**Purpose:** _To be determined._

**Result:** ⏳ Pending

**Verification:**

* _To be completed after test execution._

---

### Test 2 — _[TBD]_

**Test Name:** _To be determined._

**Purpose:** _To be determined._

**Result:** ⏳ Pending

**Verification:**

* _To be completed after test execution._

---

### Test 3 — _[TBD]_

**Test Name:** _To be determined._

**Purpose:** _To be determined._

**Result:** ⏳ Pending

**Verification:**

* _To be completed after test execution._

---

## Observations

_To be completed after test execution._

---

## Conclusion

_To be completed after test execution._

---

# Kory — TBD

> **Status:** Awaiting test execution. Fill in the sections below following the format above.

## Test Execution Environment

### Build Command

```bash
cmake --build <build-dir> --target dungeon_game_tests
```

### Test Execution Command

```bash
ctest --test-dir <build-dir> --output-on-failure
```

---

## Test Results Summary

```
_Pending — paste CTest output here after execution._
```

---

## Individual Test Results

### Test 1 — _[TBD]_

**Test Name:** _To be determined._

**Purpose:** _To be determined._

**Result:** ⏳ Pending

**Verification:**

* _To be completed after test execution._

---

### Test 2 — _[TBD]_

**Test Name:** _To be determined._

**Purpose:** _To be determined._

**Result:** ⏳ Pending

**Verification:**

* _To be completed after test execution._

---

### Test 3 — _[TBD]_

**Test Name:** _To be determined._

**Purpose:** _To be determined._

**Result:** ⏳ Pending

**Verification:**

* _To be completed after test execution._

---

## Observations

_To be completed after test execution._

---

## Conclusion

_To be completed after test execution._

---

## Team Summary

| Team Member | Test 1 | Test 2 | Test 3 | Status |
|---|---|---|---|---|
| **Conan** | AudioRegistry — Valid SFX Loading | AudioRegistry — Invalid Path Rejection | AudioManager — Duplicate Registration | ⏳ Pending |
| **Dayton** | BackdropRegistry — Stack Storage & Retrieval | BackdropRegistry — Rejects Empty Stack | BackdropRegistry — Rejects Invalid ID | ✅ 3/3 Passed |
| **Eli** | _TBD_ | _TBD_ | _TBD_ | ⏳ Pending |
| **Jayden** | _TBD_ | _TBD_ | _TBD_ | ⏳ Pending |
| **Kory** | _TBD_ | _TBD_ | _TBD_ | ⏳ Pending |

---

*End of Test Execution & Results Document*
