#pragma once

#include <iostream>
#include "DebugConfig.h"

#define FSM_LOG(x) \
    do { \
        if (DebugSystem::Get().Config().fsmLogging) { \
            std::cout << x << std::endl; \
        } \
    } while (0)
