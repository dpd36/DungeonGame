// ============================================================================
// MainMenuScreenTest.cpp
// ----------------------------------------------------------------------------
// Unit tests for MainMenuScreen.
//
// Suite A – Rendering / Visibility
//   Verifies button count, labels, bounds, modal state, and ESC behaviour
//   before and after initialization.
//
// Suite B – Navigation / Transitions
//   Verifies that each callback fires exactly once when the corresponding
//   button is activated, and that unset callbacks do not crash.
//
// Suite C – Button Interactions
//   Verifies double-activation, selection validity, wrap-around navigation,
//   and that activating one button never triggers another's callback.
// ============================================================================

#include <gtest/gtest.h>

#include "Game/UI/MainMenuScreen.h"
#include "Game/UI/MenuUIButton.h"

#include <SDL2/SDL.h>

// ============================================================================
// TestableMainMenuScreen
// ----------------------------------------------------------------------------
// Thin subclass that exposes protected members and navigation helpers so tests
// can drive the menu without requiring SDL rendering.
// ============================================================================
class TestableMainMenuScreen : public MainMenuScreen
{
public:
    using MainMenuScreen::MainMenuScreen;

    // Invoke the production BuildButtons() with a synthetic screen size.
    // Mirrors the logic path taken by OnRender() on first frame.
    void ManualInit(int screenW = 800, int screenH = 600)
    {
        if (!m_initialized)
            BuildButtons(screenW, screenH);
    }

    // Navigation
    void SelectNext() { SelectNextButton(); }
    void SelectPrev() { SelectPreviousButton(); }
    void Confirm()    { ActivateSelectedButton(); }

    // State accessors
    int    Selection()   const { return m_selectedButton; }
    size_t ButtonCount() const { return m_buttons.size(); }

    // Returns the button at index i as a MenuUIButton*, or nullptr if out of range.
    MenuUIButton* ButtonAt(size_t i) const
    {
        if (i >= m_buttons.size())
            return nullptr;
        return dynamic_cast<MenuUIButton*>(m_buttons[i].get());
    }
};

// ============================================================================
// Suite A – Rendering / Visibility
// ============================================================================
class MainMenuScreenRenderingTest : public ::testing::Test
{
protected:
    TestableMainMenuScreen screen{"MainMenu"};
};

// Before the first render, the initialized flag must be false.
TEST_F(MainMenuScreenRenderingTest, InitializedFlagStartsFalse)
{
    EXPECT_FALSE(screen.m_initialized);
}

// No buttons must exist before initialization.
TEST_F(MainMenuScreenRenderingTest, NoButtonsBeforeInit)
{
    EXPECT_EQ(screen.ButtonCount(), 0u);
}

// After initialization exactly four buttons must be present.
TEST_F(MainMenuScreenRenderingTest, ExactlyFourButtonsAfterInit)
{
    screen.ManualInit();
    EXPECT_EQ(screen.ButtonCount(), 4u);
}

// The initialized flag must be set after BuildButtons() runs.
TEST_F(MainMenuScreenRenderingTest, InitializedFlagSetAfterInit)
{
    screen.ManualInit();
    EXPECT_TRUE(screen.m_initialized);
}

// Button labels must match the spec in order.
TEST_F(MainMenuScreenRenderingTest, ButtonLabelsAreCorrect)
{
    screen.ManualInit();
    ASSERT_EQ(screen.ButtonCount(), 4u);
    EXPECT_EQ(screen.ButtonAt(0)->GetLabel(), "Start Game");
    EXPECT_EQ(screen.ButtonAt(1)->GetLabel(), "Settings");
    EXPECT_EQ(screen.ButtonAt(2)->GetLabel(), "Credits");
    EXPECT_EQ(screen.ButtonAt(3)->GetLabel(), "Exit");
}

// Button bounds must be correct for an 800x600 logical screen.
// Layout: width=300 height=60, centred at x=250, top at y=250.
TEST_F(MainMenuScreenRenderingTest, ButtonBoundsAreCorrect)
{
    screen.ManualInit(800, 600);
    ASSERT_EQ(screen.ButtonCount(), 4u);

    // Button 0 – "Start Game"
    EXPECT_EQ(screen.ButtonAt(0)->GetBounds().x, 250);
    EXPECT_EQ(screen.ButtonAt(0)->GetBounds().y, 250);
    EXPECT_EQ(screen.ButtonAt(0)->GetBounds().w, 300);
    EXPECT_EQ(screen.ButtonAt(0)->GetBounds().h,  60);

    // Button 1 – "Settings"
    EXPECT_EQ(screen.ButtonAt(1)->GetBounds().x, 250);
    EXPECT_EQ(screen.ButtonAt(1)->GetBounds().y, 320);
    EXPECT_EQ(screen.ButtonAt(1)->GetBounds().w, 300);
    EXPECT_EQ(screen.ButtonAt(1)->GetBounds().h,  60);

    // Button 2 – "Credits"
    EXPECT_EQ(screen.ButtonAt(2)->GetBounds().x, 250);
    EXPECT_EQ(screen.ButtonAt(2)->GetBounds().y, 390);
    EXPECT_EQ(screen.ButtonAt(2)->GetBounds().w, 300);
    EXPECT_EQ(screen.ButtonAt(2)->GetBounds().h,  60);

    // Button 3 – "Exit"
    EXPECT_EQ(screen.ButtonAt(3)->GetBounds().x, 250);
    EXPECT_EQ(screen.ButtonAt(3)->GetBounds().y, 460);
    EXPECT_EQ(screen.ButtonAt(3)->GetBounds().w, 300);
    EXPECT_EQ(screen.ButtonAt(3)->GetBounds().h,  60);
}

// The main menu must block screens beneath it (modal).
TEST_F(MainMenuScreenRenderingTest, IsModal)
{
    EXPECT_TRUE(screen.IsModal());
}

// ESC must NOT dismiss the main menu.
TEST_F(MainMenuScreenRenderingTest, IsNotEscDismissible)
{
    EXPECT_FALSE(screen.IsEscDismissible());
}

// ============================================================================
// Suite B – Navigation / Transitions
// ============================================================================
class MainMenuScreenNavigationTest : public ::testing::Test
{
protected:
    void SetUp() override { screen.ManualInit(); }
    TestableMainMenuScreen screen{"MainMenu"};
};

// Activating button 0 (default selection) must fire m_onStartGame.
TEST_F(MainMenuScreenNavigationTest, StartGameCallbackFires)
{
    bool fired = false;
    screen.m_onStartGame = [&]{ fired = true; };

    screen.Confirm();

    EXPECT_TRUE(fired);
}

// Selecting button 1 and confirming must fire m_onSettings.
TEST_F(MainMenuScreenNavigationTest, SettingsCallbackFires)
{
    bool fired = false;
    screen.m_onSettings = [&]{ fired = true; };

    screen.SelectNext(); // index 1
    screen.Confirm();

    EXPECT_TRUE(fired);
}

// Selecting button 2 and confirming must fire m_onCredits.
TEST_F(MainMenuScreenNavigationTest, CreditsCallbackFires)
{
    bool fired = false;
    screen.m_onCredits = [&]{ fired = true; };

    screen.SelectNext(); // index 1
    screen.SelectNext(); // index 2
    screen.Confirm();

    EXPECT_TRUE(fired);
}

// Selecting button 3 and confirming must fire m_onExit.
TEST_F(MainMenuScreenNavigationTest, ExitCallbackFires)
{
    bool fired = false;
    screen.m_onExit = [&]{ fired = true; };

    screen.SelectNext(); // 1
    screen.SelectNext(); // 2
    screen.SelectNext(); // 3
    screen.Confirm();

    EXPECT_TRUE(fired);
}

// Confirming any button with an unset callback must not throw or crash.
TEST_F(MainMenuScreenNavigationTest, NullCallbacksDoNotCrash)
{
    // All callbacks are default-constructed empty std::function<void()>.
    EXPECT_NO_THROW({
        screen.Confirm();       // Start Game – no callback

        screen.SelectNext();
        screen.Confirm();       // Settings – no callback

        screen.SelectNext();
        screen.Confirm();       // Credits – no callback

        screen.SelectNext();
        screen.Confirm();       // Exit – no callback
    });
}

// ============================================================================
// Suite C – Button Interactions
// ============================================================================
class MainMenuScreenInteractionTest : public ::testing::Test
{
protected:
    void SetUp() override { screen.ManualInit(); }
    TestableMainMenuScreen screen{"MainMenu"};
};

// Activating the same button twice must fire its callback exactly twice.
TEST_F(MainMenuScreenInteractionTest, CallbackFiredTwiceOnDoubleActivation)
{
    int count = 0;
    screen.m_onStartGame = [&]{ count++; };

    screen.Confirm();
    screen.Confirm();

    EXPECT_EQ(count, 2);
}

// After double activation, m_selectedButton must still be in range.
TEST_F(MainMenuScreenInteractionTest, SelectionRemainsValidAfterDoubleActivation)
{
    screen.m_onStartGame = []{};

    screen.Confirm();
    screen.Confirm();

    EXPECT_GE(screen.Selection(), 0);
    EXPECT_LT(screen.Selection(), static_cast<int>(screen.ButtonCount()));
}

// Activating button 0 must NOT fire any other button's callback.
TEST_F(MainMenuScreenInteractionTest, OtherCallbacksNotFiredOnActivation)
{
    bool settings = false;
    bool credits  = false;
    bool exit     = false;

    screen.m_onStartGame = []{};
    screen.m_onSettings  = [&]{ settings = true; };
    screen.m_onCredits   = [&]{ credits  = true; };
    screen.m_onExit      = [&]{ exit     = true; };

    screen.Confirm(); // activates Start Game only

    EXPECT_FALSE(settings);
    EXPECT_FALSE(credits);
    EXPECT_FALSE(exit);
}

// SelectNext must wrap from the last button back to index 0.
TEST_F(MainMenuScreenInteractionTest, NavigationWrapsFromLastToFirst)
{
    screen.SelectNext(); // 1
    screen.SelectNext(); // 2
    screen.SelectNext(); // 3
    screen.SelectNext(); // should wrap to 0

    EXPECT_EQ(screen.Selection(), 0);
}

// SelectPrev from index 0 must wrap to the last button.
TEST_F(MainMenuScreenInteractionTest, NavigationWrapsFromFirstToLast)
{
    ASSERT_EQ(screen.Selection(), 0);

    screen.SelectPrev();

    EXPECT_EQ(screen.Selection(), static_cast<int>(screen.ButtonCount()) - 1);
}
