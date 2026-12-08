#ifndef PLAYERANIMATIONSYSTEM_H
#define PLAYERANIMATIONSYSTEM_H

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "InputSystem.h"
#include "PlayerAnimationComponent.h"
#include "Scenes.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

inline constexpr int kWalkTicksPerFrame = 8;

// AI-assisted animation and dash-cooldown effects for issues #14 and #17; see ABOUT.TXT.
class PlayerAnimationSystem : public ECSEngine::System<COMPONENTS> {
private:
    std::vector<ECSEngine::SpriteID> mIdleFrames;
    std::vector<ECSEngine::SpriteID> mWalkFrames;
    std::vector<ECSEngine::SpriteID> mJumpFrames;
    std::vector<ECSEngine::SpriteID> mFallFrames;
    std::vector<ECSEngine::SpriteID> mDashFrames;
    std::vector<ECSEngine::SpriteID> mWallSlideFrames;
    sf::Shader* mDashCooldownShader{};

    void SetStateAnimation(ECSEngine::SpriteComponent& sprite,
                           ECSEngine::PlayerAnimationState state) const {
        using ECSEngine::PlayerAnimationState;
        switch (state) {
            case PlayerAnimationState::idle:
                ECSEngine::SetAnimation(sprite, mIdleFrames, 1);
                break;
            case PlayerAnimationState::walk:
                ECSEngine::SetAnimation(sprite, mWalkFrames, kWalkTicksPerFrame);
                break;
            case PlayerAnimationState::jump:
                ECSEngine::SetAnimation(sprite, mJumpFrames, 1);
                break;
            case PlayerAnimationState::fall:
                ECSEngine::SetAnimation(sprite, mFallFrames, 1);
                break;
            case PlayerAnimationState::dash:
                ECSEngine::SetAnimation(sprite, mDashFrames, 1);
                break;
            case PlayerAnimationState::wallSlide:
                ECSEngine::SetAnimation(sprite, mWallSlideFrames, 1);
                break;
            case PlayerAnimationState::unknown:
                break;
        }
    }

public:
    PlayerAnimationSystem(const std::vector<ECSEngine::SpriteID>& idleFrames,
                          const std::vector<ECSEngine::SpriteID>& walkFrames,
                          const std::vector<ECSEngine::SpriteID>& jumpFrames,
                          const std::vector<ECSEngine::SpriteID>& fallFrames,
                          const std::vector<ECSEngine::SpriteID>& dashFrames,
                          const std::vector<ECSEngine::SpriteID>& wallSlideFrames,
                          sf::Shader* dashCooldownShader)
        : mIdleFrames(idleFrames),
          mWalkFrames(walkFrames),
          mJumpFrames(jumpFrames),
          mFallFrames(fallFrames),
          mDashFrames(dashFrames),
          mWallSlideFrames(wallSlideFrames),
          mDashCooldownShader(dashCooldownShader) {}

    const std::string& GetName() const override {
        static std::string name("PlayerAnimationSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<COMPONENTS>*,
                                 Scene* scene) override {
        ECSEngine::EntityManager<COMPONENTS>& entities = scene->GetEntityManager();
        ECSEngine::ComponentStorage<ECSEngine::InputComponent>& inputs =
            entities.GetComponentStorage<ECSEngine::InputComponent>();

        for (size_t i = 0; i < inputs.Size(); ++i) {
            if (!inputs.IsValid(i)) {
                continue;
            }

            const ECSEngine::EntityID player = inputs.GetOwner(i);
            if (!entities.HasComponent<ECSEngine::SpriteComponent>(player) ||
                !entities.HasComponent<ECSEngine::MovementComponent>(player) ||
                !entities.HasComponent<ECSEngine::CollisionComponent>(player) ||
                !entities.HasComponent<ECSEngine::PlayerAnimationComponent>(player)) {
                continue;
            }

            ECSEngine::InputComponent& input = inputs.Get(i);
            ECSEngine::SpriteComponent& sprite =
                entities.GetComponent<ECSEngine::SpriteComponent>(player);
            const ECSEngine::MovementComponent& movement =
                entities.GetComponent<ECSEngine::MovementComponent>(player);
            const ECSEngine::CollisionComponent& collision =
                entities.GetComponent<ECSEngine::CollisionComponent>(player);
            ECSEngine::PlayerAnimationComponent& animation =
                entities.GetComponent<ECSEngine::PlayerAnimationComponent>(player);

            const ECSEngine::PlayerAnimationState nextState =
                ECSEngine::PlayerAnimationSystemDetail::ChooseState(movement, collision, input);
            if (nextState != animation.state) {
                SetStateAnimation(sprite, nextState);
                animation.state = nextState;
            }

            if (nextState != ECSEngine::PlayerAnimationState::wallSlide) {
                if (movement.velocity.x < -ECSEngine::PlayerAnimationSystemDetail::kWalkSpeedThreshold) {
                    sprite.flipX = true;
                } else if (movement.velocity.x >
                           ECSEngine::PlayerAnimationSystemDetail::kWalkSpeedThreshold) {
                    sprite.flipX = false;
                }
            }

            if (input.lastDash > 0 && mDashCooldownShader != nullptr) {
                const float cooldown =
                    static_cast<float>(input.lastDash) /
                    static_cast<float>(ECSEngine::kDashInterval);
                const auto green = static_cast<std::uint8_t>(255.0f - 120.0f * cooldown);
                const auto blue = static_cast<std::uint8_t>(255.0f - 170.0f * cooldown);
                sprite.shader = mDashCooldownShader;
                sprite.tint = sf::Color(255, green, blue, 255);
            } else {
                sprite.shader = nullptr;
                sprite.tint = sf::Color::White;
            }
        }
        return ECSEngine::kContinue;
    }
};

#endif
