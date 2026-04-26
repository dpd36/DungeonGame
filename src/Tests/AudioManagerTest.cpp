// ============================================================================
// AudioManagerTest.cpp
// ----------------------------------------------------------------------------
// Unit tests for AudioManager handle registration and retrieval.
//
// Suite A – SFX Registration
//   Verifies that RegisterSFX stores a handle and GetSFX retrieves it,
//   and that an unknown ID returns nullptr.
//
// Suite B – Music Registration
//   Verifies that RegisterMusic stores a handle and GetMusic retrieves it.
// ============================================================================

#include <gtest/gtest.h>
#include "Engine/Audio/AudioManager.h"

// ============================================================================
// Suite A – SFX Registration
// ============================================================================
class AudioManagerSfxTest : public ::testing::Test
{
protected:
    Game::AudioManager manager;
};

TEST_F(AudioManagerSfxTest, RegisterAndRetrieveSfxHandle)
{
    int dummy = 42;
    void* handle = static_cast<void*>(&dummy);

    manager.RegisterSFX(1, handle);

    EXPECT_EQ(manager.GetSFX(1), handle);
}

TEST_F(AudioManagerSfxTest, UnknownSfxIdReturnsNullptr)
{
    EXPECT_EQ(manager.GetSFX(999), nullptr);
}

// ============================================================================
// Suite B – Music Registration
// ============================================================================
class AudioManagerMusicTest : public ::testing::Test
{
protected:
    Game::AudioManager manager;
};

TEST_F(AudioManagerMusicTest, RegisterAndRetrieveMusicHandle)
{
    int dummy = 99;
    void* handle = static_cast<void*>(&dummy);

    manager.RegisterMusic(100, handle);

    EXPECT_EQ(manager.GetMusic(100), handle);
}