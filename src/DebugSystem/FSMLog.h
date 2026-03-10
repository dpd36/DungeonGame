#pragma once

#include <iostream>
#include "DebugOverlay.h"   // same folder, so no path prefix needed

#define FSM_LOG(x) \
    do { \
        if (DebugOverlay::Get().GetConfig().logging.fsm) { \
            std::cout << x << std::endl; \
        } \
    } while (0)

