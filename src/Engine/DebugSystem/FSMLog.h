#pragma once

#include <iostream>

#include "Engine/DebugSystem/DebugOverlay.h"


#define FSM_LOG(x) \
    do { \
        if (DebugOverlay::Get().GetConfig().logging.fsm) { \
            std::cout << x << std::endl; \
        } \
    } while (0)

