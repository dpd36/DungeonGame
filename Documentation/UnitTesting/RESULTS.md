# Unit Test Results — Sprint Assignment 14

All tests were executed using **Google Test (gTest)** on the `SCRUM-335-run-tests-provide-evidence` branch.

Below is the **exact output** from running the compiled test binary:

```
Running main() from gtest_main.cc
[==========] Running 3 tests from 3 test suites.
[----------] Global test environment set-up.

[----------] 1 test from EntityLoaderTests
[ RUN      ] EntityLoaderTests.LoadsHealthComponentDeterministically
[       OK ] EntityLoaderTests.LoadsHealthComponentDeterministically (0 ms)

[----------] 1 test from EntityRegistryTests
[ RUN      ] EntityRegistryTests.AllocatesEntityIdsSequentially
[       OK ] EntityRegistryTests.AllocatesEntityIdsSequentially (0 ms)

[----------] 1 test from WorldGridTests
[ RUN      ] WorldGridTests.InitializesChunkCountsAndWorldDimensions
[       OK ] WorldGridTests.InitializesChunkCountsAndWorldDimensions (0 ms)

[----------] Global test environment tear-down
[==========] 3 tests from 3 test suites ran. (4 ms total)
[  PASSED  ] 3 tests.
```

## Summary

All three required unit tests:

1. **EntityLoader loads HealthComponent deterministically**  
2. **EntityRegistry allocates IDs sequentially**  
3. **WorldGrid initializes chunk counts and world dimensions correctly**

…executed successfully with **zero failures**.

This confirms that the implemented unit tests behave deterministically and validate the intended engine subsystems correctly.
