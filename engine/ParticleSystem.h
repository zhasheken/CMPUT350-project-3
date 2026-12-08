#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "CollisionComponent.h"
#include "EntityManager.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "ParticleComponent.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

// AI-assisted gameplay particle implementation for issue #18; see ABOUT.TXT.
struct ParticleSprites {
    SpriteComponent dust{};
    SpriteComponent spark{};
    SpriteComponent starBurst{};
    bool configured{};
};

struct ParticleRequest {
    Point2D position{};
    int count{};
    SpriteComponent sprite{};
    float directionRadians{};
    float spreadRadians{};
    float speed{};
    int lifetimeFrames{};
};

namespace ParticleSystemDetail {

inline constexpr float kPi = 3.14159265358979323846f;

inline std::uint8_t FadeAlpha(int framesLeft, int totalFrames) {
    if (framesLeft <= 0 || totalFrames <= 0) {
        return 0;
    }
    const int clampedFrames = std::min(framesLeft, totalFrames);
    return static_cast<std::uint8_t>(
        255.0f * static_cast<float>(clampedFrames) / static_cast<float>(totalFrames));
}

inline ParticleRequest MakeRequest(Point2D position, int count, const SpriteComponent& sprite,
                                   float directionRadians, float spreadRadians, float speed,
                                   int lifetimeFrames) {
    return {position, count, sprite, directionRadians, spreadRadians, speed, lifetimeFrames};
}

inline Point2D FeetPosition(const LocationComponent& location,
                            const CollisionComponent& collision) {
    return Point2D(location.loc.x + collision.collisionBox.topLeft.x +
                       collision.collisionBox.width / 2.0f,
                   location.loc.y + collision.collisionBox.topLeft.y +
                       collision.collisionBox.height);
}

}  // namespace ParticleSystemDetail

template <typename... Components>
void EmitParticles(EntityManager<Components...>& entities, const ParticleRequest& request) {
    if (request.count <= 0 || request.lifetimeFrames <= 0) {
        return;
    }

    for (int i = 0; i < request.count; ++i) {
        const float fraction = request.count == 1
                                   ? 0.5f
                                   : static_cast<float>(i) /
                                         static_cast<float>(request.count - 1);
        const float angle =
            request.directionRadians + (fraction - 0.5f) * request.spreadRadians;
        const EntityID particle = entities.CreateEntity("particle");
        entities.AddComponent(particle, LocationComponent{request.position});

        MovementComponent movement{};
        movement.velocity = Point2D(std::cos(angle) * request.speed,
                                    std::sin(angle) * request.speed);
        entities.AddComponent(particle, movement);
        entities.AddComponent(particle, request.sprite);
        entities.AddComponent(
            particle, ParticleComponent{request.lifetimeFrames, request.lifetimeFrames});
    }
}

template <typename... Components>
void EmitParticleRequests(EntityManager<Components...>& entities,
                          const std::vector<ParticleRequest>& requests) {
    for (const ParticleRequest& request : requests) {
        EmitParticles(entities, request);
    }
}

template <typename... Components>
void EmitStompParticles(EntityManager<Components...>& entities, Point2D position,
                        const ParticleSprites& sprites) {
    if (!sprites.configured) {
        return;
    }
    const ParticleRequest request = ParticleSystemDetail::MakeRequest(
        position, 16, sprites.spark, -ParticleSystemDetail::kPi / 2.0f,
        ParticleSystemDetail::kPi, 3.0f, 20);
    EmitParticles(entities, request);
}

template <typename... Components>
class ParticleSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("ParticleSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        EntityManager<Components...>& entities = scene->GetEntityManager();
        ComponentStorage<ParticleComponent>& particles =
            entities.template GetComponentStorage<ParticleComponent>();
        std::vector<EntityID> finishedParticles;

        for (size_t i = 0; i < particles.Size(); ++i) {
            if (!particles.IsValid(i)) {
                continue;
            }

            const EntityID particle = particles.GetOwner(i);
            ParticleComponent& timer = particles.Get(i);
            --timer.framesLeft;
            if (timer.framesLeft <= 0) {
                finishedParticles.push_back(particle);
                continue;
            }

            if (entities.template HasComponent<SpriteComponent>(particle)) {
                SpriteComponent& sprite =
                    entities.template GetComponent<SpriteComponent>(particle);
                sprite.tint.a = ParticleSystemDetail::FadeAlpha(timer.framesLeft,
                                                                timer.totalFrames);
            }
        }

        for (const EntityID particle : finishedParticles) {
            if (entities.IsEntityIDValid(particle)) {
                entities.RemoveEntity(particle);
            }
        }
        return kContinue;
    }
};

}  // namespace ECSEngine