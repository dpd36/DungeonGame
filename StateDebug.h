#pragma once

// Set to 1 to enable FSM debug logs, 0 to disable
#define DEBUG_FSM 1

#if DEBUG_FSM
    #include <iostream>
    #define FSM_LOG(x) std::cout << x << std::endl
#else
    #define FSM_LOG(x) do {} while (0)
#endif
