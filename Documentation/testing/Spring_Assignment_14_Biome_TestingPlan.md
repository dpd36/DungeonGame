# Spring Assignment 14 - Biome Assignment Testing Plan

## Feature Tested
Biome Assignment System

## Tests Planned

1. Biome assignment is deterministic for the same seed and chunk position.
Expected: Same input returns the same biome ID.

2. Biome ID stays inside valid range.
Expected: Returned biome ID is between 0 and 99.

3. Different seeds still return valid biome IDs.
Expected: Every returned biome ID is between 0 and 99.