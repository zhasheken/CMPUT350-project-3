#pragma once

#include <cmath>

#include "CollisionComponent.h"
#include "InputComponent.h"
#include "InputSystem.h"
#include "MovementComponent.h"

namespace ECSEngine {

// AI-assisted animation-state implementation for issue #14; see ABOUT.TXT.
enum class PlayerAnimationState {
    unknown,
    idle,
    walk,
    jump,
    fall,
    dash,
    wallSlide
};

namespace PlayerAnimationSystemDetail {

inline constexpr float kWalkSpeedThreshold = 0.5f;

inline PlayerAnimationState ChooseState(const MovementComponent& movement,
                                        const CollisionComponent& collision,
                                        const InputComponent& input) {
    if (std::abs(movement.velocity.x) > kMaxRunVelocity) {
        return PlayerAnimationState::dash;
    }
    if (input.wallSliding) {
        return PlayerAnimationState::wallSlide;
    }
    if (!collision.onGround && movement.velocity.y < 0.0f) {
        return PlayerAnimationState::jump;
    }
    if (!collision.onGround && movement.velocity.y > 0.0f) {
        return PlayerAnimationState::fall;
    }
    if (collision.onGround && std::abs(movement.velocity.x) > kWalkSpeedThreshold) {
        return PlayerAnimationState::walk;
    }
    return PlayerAnimationState::idle;
}

}  // namespace PlayerAnimationSystemDetail

struct PlayerAnimationComponent {
    PlayerAnimationState state{PlayerAnimationState::unknown};
};

}  // namespace ECSEngine