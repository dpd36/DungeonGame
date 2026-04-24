# Sprint Assignment 14 — Unit Testing Plan

## Project Technology

The project is written in **C++**.

Testing framework selected: **Google Test (gTest)**.

---

## Test Set Overview

This assignment includes three unit tests focused on the **layered parallax backdrop system**:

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

## Notes on Test Design (Important)

Tests intentionally use **isolated synthetic data** rather than full production assets.

This ensures:

* Deterministic behavior
* No dependency on SDL or rendering systems
* No dependency on file I/O or JSON parsing
* True unit-level validation (not integration testing)
* Fast and reliable execution

---

## Summary

These tests collectively validate:

* Correct storage and retrieval of layered backdrop stacks
* Proper validation of input data before registration
* Stability of the system when handling invalid inputs

Together, they confirm that the **core data model for the layered parallax backdrop system** is functioning correctly and safely.

---
