#ifndef PARTICLE_SYSTEM_H
#define PARTICLE_SYSTEM_H

#include <cstdint>
#include <string>
#include <vector>

#include "EntityManager.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "ParticleComponent.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

// spray particles up and outward
template <typename... Components>
void EmitParticles(EntityManager<Components...>& entities, Point2D position, int count,
                   const SpriteComponent& sprite, float upSpeed, int lifetimeFrames) {
    // middle particle goes straight up
    float middle = static_cast<float>(count - 1) / 2.0f;

    for (int i = 0; i < count; i++) {
        EntityID particle = entities.CreateEntity("particle");

        LocationComponent location;
        location.loc = position;
        entities.AddComponent(particle, location);

        // left ones go left, right ones right
        float sideSpeed = static_cast<float>(i) - middle;
        MovementComponent movement;
        movement.velocity.x = sideSpeed;
        movement.velocity.y = -upSpeed;
        entities.AddComponent(particle, movement);

        entities.AddComponent(particle, sprite);

        ParticleComponent timer;
        timer.framesLeft = lifetimeFrames;
        timer.totalFrames = lifetimeFrames;
        entities.AddComponent(particle, timer);
    }
}

template <typename... Components>
class ParticleSystem : public System<Components...> {
public:
    // stable name for this system
    const std::string& GetName() const override {
        static std::string name("ParticleSystem");
        return name;
    }

    // ages and fades every particle
    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        EntityManager<Components...>& entities = scene->GetEntityManager();
        ComponentStorage<ParticleComponent>& timers =
            entities.template GetComponentStorage<ParticleComponent>();
        std::vector<EntityID> finishedParticles;

        for (size_t i = 0; i < timers.Size(); i++) {
            if (!timers.IsValid(i)) {
                continue;
            }

            EntityID particle = timers.GetOwner(i);
            ParticleComponent& timer = timers.Get(i);
            timer.framesLeft--;

            // remove after the loop
            if (timer.framesLeft <= 0) {
                finishedParticles.push_back(particle);
                continue;
            }

            if (!entities.template HasComponent<SpriteComponent>(particle)) {
                continue;
            }

            // fade out as time runs down
            float fractionLeft =
                static_cast<float>(timer.framesLeft) / static_cast<float>(timer.totalFrames);
            float alpha = 255.0f * fractionLeft;
            SpriteComponent& sprite = entities.template GetComponent<SpriteComponent>(particle);
            sprite.tint.a = static_cast<std::uint8_t>(alpha);
        }

        for (EntityID particle : finishedParticles) {
            entities.RemoveEntity(particle);
        }
        return kContinue;
    }
};

}  // namespace ECSEngine

#endif  // PARTICLE_SYSTEM_H
