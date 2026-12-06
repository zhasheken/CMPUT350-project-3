#ifndef PLAYERANIMATIONSYSTEM_H
#define PLAYERANIMATIONSYSTEM_H

#include <string>
#include <vector>

#include "CollisionComponent.h"
#include "InputComponent.h"
#include "MovementComponent.h"
#include "Scenes.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

const int kWalkTicksPerFrame = 8;
const float kWalkSpeed = 0.5f;

class PlayerAnimationSystem : public ECSEngine::System<COMPONENTS> {
private:
    std::vector<ECSEngine::SpriteID> mIdleFrames;
    std::vector<ECSEngine::SpriteID> mWalkFrames;
    std::vector<ECSEngine::SpriteID> mJumpFrames;

public:
    PlayerAnimationSystem(const std::vector<ECSEngine::SpriteID>& idleFrames,
                          const std::vector<ECSEngine::SpriteID>& walkFrames,
                          const std::vector<ECSEngine::SpriteID>& jumpFrames)
        : mIdleFrames(idleFrames), mWalkFrames(walkFrames), mJumpFrames(jumpFrames) {}

    // returns this system's name
    const std::string& GetName() const override {
        static std::string name("PlayerAnimationSystem");
        return name;
    }

    // picks player frames from its movement
    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<COMPONENTS>*, Scene* scene) override {
        ECSEngine::EntityManager<COMPONENTS>& entities = scene->GetEntityManager();
        ECSEngine::ComponentStorage<ECSEngine::InputComponent>& inputs =
            entities.GetComponentStorage<ECSEngine::InputComponent>();

        for (size_t i = 0; i < inputs.Size(); i++) {
            if (!inputs.IsValid(i)) {
                continue;
            }

            ECSEngine::EntityID player = inputs.GetOwner(i);
            if (!entities.HasComponent<ECSEngine::SpriteComponent>(player) ||
                !entities.HasComponent<ECSEngine::MovementComponent>(player) ||
                !entities.HasComponent<ECSEngine::CollisionComponent>(player)) {
                continue;
            }

            ECSEngine::SpriteComponent& sprite =
                entities.GetComponent<ECSEngine::SpriteComponent>(player);
            const float speedX =
                entities.GetComponent<ECSEngine::MovementComponent>(player).velocity.x;
            const bool onGround =
                entities.GetComponent<ECSEngine::CollisionComponent>(player).onGround == 1;

            // face the way it moves
            if (speedX < -kWalkSpeed) {
                sprite.flipX = true;
            }
            if (speedX > kWalkSpeed) {
                sprite.flipX = false;
            }

            if (!onGround) {
                ECSEngine::SetAnimation(sprite, mJumpFrames, 1);
            } else if (speedX > kWalkSpeed || speedX < -kWalkSpeed) {
                ECSEngine::SetAnimation(sprite, mWalkFrames, kWalkTicksPerFrame);
            } else {
                ECSEngine::SetAnimation(sprite, mIdleFrames, 1);
            }
        }
        return ECSEngine::kContinue;
    }
};

#endif
