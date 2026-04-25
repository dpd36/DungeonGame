# Spring Assignment 14 - Biome Assignment Test Results

## Feature Tested
Biome Assignment System

## Tests Run

1. Biome assignment is deterministic for the same seed and chunk position.
Result: Passed

2. Biome ID stays inside valid range.
Result: Passed

3. Different seeds still return valid biome IDs.
Result: Passed

## Command Used

cmake --build build/debug
./build/debug/unit_tests

## Evidence

[3/3] Linking CXX executable unit_tests
All Biome Assignment tests passed.

## Final Result
All 3 unit tests passed.