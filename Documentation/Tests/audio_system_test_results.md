# Audio System — Unit Test Results

**Sprint:** Sprint 3
**Developer:** Korye
**Date:** 2026-04-25
**Framework:** Google Test (gTest) v1.17.0
**Build System:** CMake
**Test Runner:** CTest

## Command

cd "/Users/korye/Desktop/Dungeon Game/dungeongame/build/debug" && ctest --output-on-failure

## Output

Test project /Users/korye/Desktop/Dungeon Game/dungeongame/build/debug
    Start 1: AudioManagerSfxTest.RegisterAndRetrieveSfxHandle
1/3 Test #1: AudioManagerSfxTest.RegisterAndRetrieveSfxHandle .......   Passed    0.03 sec
    Start 2: AudioManagerSfxTest.UnknownSfxIdReturnsNullptr
2/3 Test #2: AudioManagerSfxTest.UnknownSfxIdReturnsNullptr .........   Passed    0.03 sec
    Start 3: AudioManagerMusicTest.RegisterAndRetrieveMusicHandle
3/3 Test #3: AudioManagerMusicTest.RegisterAndRetrieveMusicHandle ...   Passed    0.03 sec

100% tests passed, 0 tests failed out of 3
Total Test time (real) =   0.43 sec

## Summary

| Test | Class | Result |
|------|-------|--------|
| AudioManagerSfxTest.RegisterAndRetrieveSfxHandle | AudioManagerSfxTest | PASSED |
| AudioManagerSfxTest.UnknownSfxIdReturnsNullptr | AudioManagerSfxTest | PASSED |
| AudioManagerMusicTest.RegisterAndRetrieveMusicHandle | AudioManagerMusicTest | PASSED |

## Notes

- AudioManager is a pure runtime container with no SDL or file I/O dependencies.
- Tests verify handle storage and retrieval via RegisterSFX/GetSFX and RegisterMusic/GetMusic.
- All 3 tests passed on first run with no failures.