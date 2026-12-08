#pragma once

#include <algorithm>
#include <optional>
#include <random>
#include <utility>
#include <vector>

#include "CameraComponent.h"
#include "CameraShakeComponent.h"
#include "CollisionComponent.h"
#include "CollisionSystem.h"
#include "EnemyComponent.h"
#include "EnemySystem.h"
#include "Entity.h"
#include "EntityManager.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "ParticleSystem.h"
#include "RespawnComponent.h"
#include "SpawnSystem.h"
#include "SystemManager.h"

namespace ECSEngine {

namespace EnemyCollisionSystemDetail {

inline constexpr float kStompTolerance = 8.0f;
inline constexpr float kStompBounceVelocity = 15.0f;
inline constexpr int kDefeatFrames = 25;
inline constexpr int kShakeFrameLimit = 5;

inline bool IsStomp(const Rect& previousPlayer, const Rect& currentPlayer,
                    const Rect& currentEnemy, const Rect& previousEnemy,
                    float playerVelocityY, bool enemyDefeated,
                    float tolerance = kStompTolerance) {
    return !enemyDefeated && playerVelocityY > 0.0f &&
           previousPlayer.topLeft.y + previousPlayer.height <=
               previousEnemy.topLeft.y + tolerance &&
           CollisionSystemDetail::Overlaps(currentPlayer, currentEnemy);
}

inline bool AdvanceDefeatTimer(int& removeTimer) {
    if (removeTimer > 0) {
        --removeTimer;
    }
    return removeTimer <= 0;
}

}  // namespace EnemyCollisionSystemDetail

template <typename... Components>
class EnemyCollisionSystem : public System<Components...> {
private:
    ParticleSprites mParticleSprites;
    SpriteID mDropTextureID{};
    sf::Shader* mDropShader{};
    int mDropLayer{2};
    float mDropWidth{64.0f};
    float mDropHeight{64.0f};
    std::mt19937 mRandomGenerator{std::random_device{}()};
    EnemySpriteSet mEnemySprites;

public:
    EnemyCollisionSystem(ParticleSprites particleSprites, SpriteID dropTextureID,
                         sf::Shader* dropShader, EnemySpriteSet enemySprites, int dropLayer = 2,
                         float dropWidth = 64.0f, float dropHeight = 64.0f)
        : mParticleSprites(std::move(particleSprites)),
          mDropTextureID(dropTextureID),
          mDropShader(dropShader),
          mDropLayer(dropLayer),
          mDropWidth(dropWidth),
          mDropHeight(dropHeight),
          mEnemySprites(std::move(enemySprites)) {}

    const std::string& GetName() const override {
        static std::string name("EnemyCollisionSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {
        using namespace EnemyCollisionSystemDetail;
        using CollisionSystemDetail::Overlaps;
        using EnemySystemDetail::WorldBox;

        EntityManager<Components...>& entities = scene->GetEntityManager();
        std::vector<EntityID> players;
        std::vector<EntityID> expiredEnemies;
        std::vector<EntityID> starDropSpawners;
        std::vector<ParticleRequest> particleRequests;
        std::optional<EntityID> cameraEntity;

        for (const Entity& entity : entities) {
            const EntityID id = entity.GetID();
            if (!entities.IsEntityIDValid(id)) {
                continue;
            }
            if (entities.template HasComponent<CameraComponent>(id)) {
                cameraEntity = id;
            }
            if (entities.template HasComponent<InputComponent>(id) &&
                entities.template HasComponent<CollisionComponent>(id) &&
                entities.template HasComponent<LocationComponent>(id) &&
                entities.template HasComponent<MovementComponent>(id)) {
                players.push_back(id);
            }
        }

        ComponentStorage<EnemyComponent>& enemies =
            entities.template GetComponentStorage<EnemyComponent>();
        for (size_t i = 0; i < enemies.Size(); ++i) {
            if (!enemies.IsValid(i)) {
                continue;
            }
            const EntityID id = enemies.GetOwner(i);
            EnemyComponent& enemy = enemies.Get(i);
            if (enemy.defeated && AdvanceDefeatTimer(enemy.removeTimer)) {
                expiredEnemies.push_back(id);
            }
        }

        float shakeX = 0.0f;
        float shakeY = 0.0f;
        bool shouldShake = false;
        for (const EntityID playerID : players) {
            if (!entities.IsEntityIDValid(playerID)) {
                continue;
            }
            MovementComponent& playerMovement =
                entities.template GetComponent<MovementComponent>(playerID);
            CollisionComponent& playerCollision =
                entities.template GetComponent<CollisionComponent>(playerID);
            LocationComponent& playerLocation =
                entities.template GetComponent<LocationComponent>(playerID);
            const Rect currentPlayer = WorldBox(playerCollision, playerLocation);

            for (size_t i = 0; i < enemies.Size(); ++i) {
                if (!enemies.IsValid(i)) {
                    continue;
                }
                const EntityID enemyID = enemies.GetOwner(i);
                EnemyComponent& enemy = enemies.Get(i);
                if (enemy.defeated ||
                    std::find(expiredEnemies.begin(), expiredEnemies.end(), enemyID) !=
                        expiredEnemies.end() ||
                    !entities.template HasComponent<CollisionComponent>(enemyID) ||
                    !entities.template HasComponent<LocationComponent>(enemyID) ||
                    !entities.template HasComponent<MovementComponent>(enemyID)) {
                    continue;
                }

                CollisionComponent& enemyCollision =
                    entities.template GetComponent<CollisionComponent>(enemyID);
                LocationComponent& enemyLocation =
                    entities.template GetComponent<LocationComponent>(enemyID);
                const Rect currentEnemy = WorldBox(enemyCollision, enemyLocation);
                if (!Overlaps(currentPlayer, currentEnemy)) {
                    continue;
                }

                if (IsStomp(playerCollision.previousCollisionBox, currentPlayer, currentEnemy,
                            enemyCollision.previousCollisionBox, playerMovement.velocity.y,
                            enemy.defeated)) {
                    enemy.defeated = true;
                    enemy.removeTimer = kDefeatFrames;
                    entities.template GetComponent<MovementComponent>(enemyID).velocity =
                        Point2D{};
                    if (entities.template HasComponent<SpriteComponent>(enemyID)) {
                        SpriteComponent& sprite =
                            entities.template GetComponent<SpriteComponent>(enemyID);
                        sprite.animationFrames.clear();
                        sprite.textureID = mEnemySprites.squashedFrame;
                        sprite.flipX = false;
                    }

                    playerMovement.velocity.y = -kStompBounceVelocity;
                    engine->GetSoundManager().GetSound("stomp").play();
                    shakeY += 6.0f;
                    shouldShake = true;
                    starDropSpawners.push_back(enemyID);
                    if (mParticleSprites.configured) {
                        ParticleSystemDetail::QueueStompParticles(
                            particleRequests,
                            Point2D(currentEnemy.topLeft.x + currentEnemy.width / 2.0f,
                                    currentEnemy.topLeft.y),
                            mParticleSprites);
                    }
                } else if (entities.template HasComponent<RespawnComponent>(playerID)) {
                    RespawnComponent& respawn =
                        entities.template GetComponent<RespawnComponent>(playerID);
                    playerLocation.loc = respawn.loc;
                    respawn.justRespawned = true;
                    playerMovement.velocity = Point2D{};
                    playerCollision.onGround = 0;
                    playerCollision.onCeiling = 0;
                    playerCollision.onLeftWall = 0;
                    playerCollision.onRightWall = 0;
                    engine->GetSoundManager().GetSound("spike").play();
                    shakeX += 10.0f;
                    shakeY += 10.0f;
                    shouldShake = true;
                }
                break;
            }
        }

        if (shouldShake && cameraEntity.has_value()) {
            if (!entities.template HasComponent<CameraShakeComponent>(*cameraEntity)) {
                entities.template AddComponent<CameraShakeComponent>(
                    *cameraEntity, CameraShakeComponent{});
            }
            CameraShakeComponent& shake =
                entities.template GetComponent<CameraShakeComponent>(*cameraEntity);
            shake.frameLimit = kShakeFrameLimit;
            shake.offset = Point2D(shakeX, shakeY);
        }

        for (const EntityID spawnerID : starDropSpawners) {
            const SpawnSystemDetail::SpawnRequest request{
                spawnerID, mDropTextureID, mDropShader, mDropLayer};
            SpawnSystemDetail::SpawnStar(entities, request, mRandomGenerator,
                                         mDropWidth, mDropHeight);
        }

        EmitParticleRequests(entities, particleRequests);
        for (const EntityID id : expiredEnemies) {
            if (entities.IsEntityIDValid(id)) {
                entities.RemoveEntity(id);
            }
        }

        return kContinue;
    }

};

}  // namespace ECSEngine
