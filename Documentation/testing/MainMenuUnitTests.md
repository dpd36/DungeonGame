Sprint Assignment 14 — Test Execution & Results
Project Technology
Language: C++
Testing Framework: Google Test (gTest)
Build System: CMake
Test Runner: CTest

Command for running tests:
cd /Users/jaydencastruita/Desktop/dungeongame/build/debug && ctest --output-on-failure

Output:
jaydencastruita@MacBookPro debug % cd /Users/jaydencastruita/Desktop/dungeongame/build/debug && ctest --output-on-failure
Test project /Users/jaydencastruita/Desktop/dungeongame/build/debug
      Start  1: MainMenuScreenRenderingTest.InitializedFlagStartsFalse
 1/18 Test  #1: MainMenuScreenRenderingTest.InitializedFlagStartsFalse .....................   Passed    0.09 sec
      Start  2: MainMenuScreenRenderingTest.NoButtonsBeforeInit
 2/18 Test  #2: MainMenuScreenRenderingTest.NoButtonsBeforeInit ............................   Passed    0.05 sec
      Start  3: MainMenuScreenRenderingTest.ExactlyFourButtonsAfterInit
 3/18 Test  #3: MainMenuScreenRenderingTest.ExactlyFourButtonsAfterInit ....................   Passed    0.05 sec
      Start  4: MainMenuScreenRenderingTest.InitializedFlagSetAfterInit
 4/18 Test  #4: MainMenuScreenRenderingTest.InitializedFlagSetAfterInit ....................   Passed    0.05 sec
      Start  5: MainMenuScreenRenderingTest.ButtonLabelsAreCorrect
 5/18 Test  #5: MainMenuScreenRenderingTest.ButtonLabelsAreCorrect .........................   Passed    0.05 sec
      Start  6: MainMenuScreenRenderingTest.ButtonBoundsAreCorrect
 6/18 Test  #6: MainMenuScreenRenderingTest.ButtonBoundsAreCorrect .........................   Passed    0.05 sec
      Start  7: MainMenuScreenRenderingTest.IsModal
 7/18 Test  #7: MainMenuScreenRenderingTest.IsModal ........................................   Passed    0.05 sec
      Start  8: MainMenuScreenRenderingTest.IsNotEscDismissible
 8/18 Test  #8: MainMenuScreenRenderingTest.IsNotEscDismissible ............................   Passed    0.05 sec
      Start  9: MainMenuScreenNavigationTest.StartGameCallbackFires
 9/18 Test  #9: MainMenuScreenNavigationTest.StartGameCallbackFires ........................   Passed    0.06 sec
      Start 10: MainMenuScreenNavigationTest.SettingsCallbackFires
10/18 Test #10: MainMenuScreenNavigationTest.SettingsCallbackFires .........................   Passed    0.05 sec
      Start 11: MainMenuScreenNavigationTest.CreditsCallbackFires
11/18 Test #11: MainMenuScreenNavigationTest.CreditsCallbackFires ..........................   Passed    0.05 sec
      Start 12: MainMenuScreenNavigationTest.ExitCallbackFires
12/18 Test #12: MainMenuScreenNavigationTest.ExitCallbackFires .............................   Passed    0.05 sec
      Start 13: MainMenuScreenNavigationTest.NullCallbacksDoNotCrash
13/18 Test #13: MainMenuScreenNavigationTest.NullCallbacksDoNotCrash .......................   Passed    0.05 sec
      Start 14: MainMenuScreenInteractionTest.CallbackFiredTwiceOnDoubleActivation
14/18 Test #14: MainMenuScreenInteractionTest.CallbackFiredTwiceOnDoubleActivation .........   Passed    0.05 sec
      Start 15: MainMenuScreenInteractionTest.SelectionRemainsValidAfterDoubleActivation
15/18 Test #15: MainMenuScreenInteractionTest.SelectionRemainsValidAfterDoubleActivation ...   Passed    0.05 sec
      Start 16: MainMenuScreenInteractionTest.OtherCallbacksNotFiredOnActivation
16/18 Test #16: MainMenuScreenInteractionTest.OtherCallbacksNotFiredOnActivation ...........   Passed    0.05 sec
      Start 17: MainMenuScreenInteractionTest.NavigationWrapsFromLastToFirst
17/18 Test #17: MainMenuScreenInteractionTest.NavigationWrapsFromLastToFirst ...............   Passed    0.05 sec
      Start 18: MainMenuScreenInteractionTest.NavigationWrapsFromFirstToLast
18/18 Test #18: MainMenuScreenInteractionTest.NavigationWrapsFromFirstToLast ...............   Passed    0.05 sec

100% tests passed, 0 tests failed out of 18

Total Test time (real) =   0.96 sec