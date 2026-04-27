#pragma once

// ------------------------------------------------------------
// DebugContext
// ------------------------------------------------------------
// WHAT: Stores global debug flags (debug mode, godmode, noDamage)
// WHY: Central place so systems can safely query debug state
// HOW: Simple static struct (no dependencies, low coupling)
// ------------------------------------------------------------

struct DebugContext
{
    static bool debugEnabled;
    static bool godmode;
    static bool noDamage;
};

static bool IsDebugAllowed()
{
#ifndef NDEBUG
    return true;
#else
    return false;
#endif
}