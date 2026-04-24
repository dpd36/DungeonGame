# Sprint Assignment 14 — Unit Testing Plan

## Project Technology

The project is written in C++.

Testing framework selected: Google Test (gTest).

---

## Test Set Overview

This assignment includes three unit tests:

1. BackdropRegistry registers and returns layered backdrop stack data.
2. LoadBackdrops parses valid JSON into runtime backdrop stack definitions.
3. LoadBackdrops rejects invalid JSON input (invalid render mode).

All tests are designed as **true unit tests** using controlled test data rather than full project assets.

---

## Test 1 — BackdropRegistry Stack Storage & Retrieval

### Feature

Layered parallax backdrop system.

### Code Under Test

- `BackdropRegistry`
- `BackdropStackDefinition`
- `BackdropLayerDefinition`

### Purpose

Verify that a backdrop stack can be registered and retrieved correctly, and that all layer data is preserved.

### Fields Tested

- `id`
- `name`
- `description`
- `layers`
- `textureId`
- `mode`
- `parallaxX`
- `parallaxY`
- `overscan`

### Test Strategy

A manually constructed backdrop stack is registered in memory and then retrieved using its numeric ID.

### Expected Result

- `Register()` returns `true`
- `Get()` returns the correct stack
- All layer fields match exactly what was inserted

---

## Test 2 — LoadBackdrops Valid JSON Parsing

### Feature

Data-driven backdrop loading system.

### Code Under Test

- `LoadBackdrops::Load`
- `BackdropRegistry::Get`

### Purpose

Verify that valid JSON data is correctly parsed into a layered backdrop stack.

### Fields Tested

- numeric backdrop ID
- layer count
- texture path (`textureId`)
- render mode (`mode`)
- parallax values (`parallaxX`, `parallaxY`)
- overscan

### Test Strategy

A **small, controlled JSON file** is used (not production data).  
The loader reads this file and registers the resulting stack.

### Expected Result

- `Load()` returns `true`
- Stack exists in `BackdropRegistry`
- Layer count matches expected value
- All parsed fields match the JSON input

---

## Test 3 — LoadBackdrops Invalid Input Handling

### Feature

Input validation in backdrop loading system.

### Code Under Test

- `LoadBackdrops::Load`

### Purpose

Verify that invalid JSON data is safely rejected and does not corrupt the registry.

### Fields Tested

- invalid `mode` string
- boolean return value of loader

### Test Strategy

A JSON file is provided with an **invalid render mode string**.

### Expected Result

- `Load()` returns `false`
- No invalid stack is registered
- System does not crash or produce undefined behavior

---

## Notes on Test Data

All tests use **isolated, synthetic test data** rather than full project assets.

This ensures:

- Deterministic behavior
- Independence from asset pipeline
- True unit testing (not integration testing)
- Faster execution and easier debugging

---

## Summary

These tests collectively verify:

- Correct in-memory storage of layered backdrop data
- Accurate parsing of JSON into runtime structures
- Robust handling of invalid input

Together, they validate the core functionality of the layered parallax backdrop system introduced in this sprint.