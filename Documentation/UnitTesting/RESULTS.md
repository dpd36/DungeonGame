# Sprint Assignment 14 — Test Execution & Results

## Project Technology

* Language: **C++**
* Testing Framework: **Google Test (gTest)**
* Build System: **CMake**
* Test Runner: **CTest**

---

## Test Execution Environment

Tests were built and executed using the project’s CMake configuration.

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
