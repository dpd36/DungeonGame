#pragma once
#include <string>
#include "Game/Player/PlayerFSM/PlayerFSM.h"

inline std::string StateName(PlayerStateID id) {
    switch (id) {
        case PlayerStateID::Grounded:   return "Grounded";
        case PlayerStateID::Jumping:    return "Jumping";
        case PlayerStateID::Falling:    return "Falling";
        case PlayerStateID::Dashing:    return "Dashing";
        case PlayerStateID::Attacking:  return "Attacking";
        default:                        return "UnknownState";
    }
}
