// ECS/ComponentNamespaceGuard.h
#pragma once

#include <type_traits>

// Compile time error if someone tries to use a component type without the ECS:: namespace
#define ECS_REQUIRE_NAMESPACE(T) \
    static_assert( \
        std::is_same_v<::ECS::T, ::ECS::T>, \
        "Component type must be fully qualified: use ECS::" #T \
    )
