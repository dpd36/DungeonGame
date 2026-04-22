#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file AIJumpComponent.h
 * @brief Stores gap-jump behavior data for AI-controlled entities.
 *
 * Purpose:
 *   - Allows certain monsters to jump gaps or platforms.
 *   - Tracks authored jump thresholds and deterministic cooldown timing.
 */
namespace ECS
{
    struct AIJumpComponent
    {
        bool canJump = false;

        float jumpCooldown = 0.75f;
        float minGapWidth = 24.0f;
        float maxGapWidth = 96.0f;

        // Upward platform-jump tuning
        float minJumpUpHeight = 16.0f;
        float maxJumpUpHeight = 128.0f;

        // Downward landing-jump tuning
        float minJumpDownHeight = 16.0f;
        float maxJumpDownHeight = 160.0f;

        // Runtime state
        float cooldownTimer = 0.0f;
    };
}

ECS_REQUIRE_NAMESPACE(AIJumpComponent);