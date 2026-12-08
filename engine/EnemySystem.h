#pragma once

#include <algorithm>
#include <vector>

#include "CollisionComponent.h"
#include "EnemyComponent.h"
#include "Entity.h"
#include "EntityManager.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

struct EnemySpriteSet {
    std::vector<SpriteID> walkFrames;
    SpriteID squashedFrame{};
};

namespace EnemySystemDetail {

inline bool ShouldTurnAtWall(int direction, bool onLeftWall, bool onRightWall) {
    return (direction > 0 && onRightWall) || (direction < 0 && onLeftWall);
}

inline bool HasGroundAtPoint(const Point2D& point, const std::vector<Rect>& staticBoxes) {
    return std::any_of(staticBoxes.begin(), staticBoxes.end(), [&point](const Rect& box) {
        return point.x >= box.topLeft.x && point.x < box.topLeft.x + box.width &&
               point.y >= box.topLeft.y && point.y <= box.topLeft.y + box.height;
    });
}

inline bool HasGroundAhead(const Rect& enemyBox, int direction,
                           const std::vector<Rect>& staticBoxes) {
    const float probeX = direction > 0 ? enemyBox.topLeft.x + enemyBox.width + 2.0f
                                       : enemyBox.topLeft.x - 2.0f;
    const float probeY = enemyBox.topLeft.y + enemyBox.height + 2.0f;
    return HasGroundAtPoint(Point2D(probeX, probeY), staticBoxes);
}

inline Rect WorldBox(const CollisionComponent& collision, const LocationComponent& location) {
    Rect box = collision.collisionBox;
    box.topLeft.x += location.loc.x;
    box.topLeft.y += location.loc.y;
    return box;
}

}  // namespace EnemySystemDetail

template <typename... Components>
class EnemySystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("EnemySystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        using namespace EnemySystemDetail;

        EntityManager<Components...>& entities = scene->GetEntityManager();
        std::vector<Rect> staticBoxes;
        for (const Entity& entity : entities) {
            const EntityID id = entity.GetID();
            if (!entities.IsEntityIDValid(id) ||
                !entities.template HasComponent<CollisionComponent>(id) ||
                !entities.template HasComponent<LocationComponent>(id)) {
                continue;
            }

            const CollisionComponent& collision =
                entities.template GetComponent<CollisionComponent>(id);
            if (collision.staticEntity) {
                staticBoxes.push_back(
                    WorldBox(collision, entities.template GetComponent<LocationComponent>(id)));
            }
        }

        ComponentStorage<EnemyComponent>& enemies =
            entities.template GetComponentStorage<EnemyComponent>();
        for (size_t i = 0; i < enemies.Size(); ++i) {
            if (!enemies.IsValid(i)) {
                continue;
            }

            const EntityID id = enemies.GetOwner(i);
            if (!entities.template HasComponent<MovementComponent>(id) ||
                !entities.template HasComponent<CollisionComponent>(id) ||
                !entities.template HasComponent<LocationComponent>(id)) {
                continue;
            }

            EnemyComponent& enemy = enemies.Get(i);
            MovementComponent& movement =
                entities.template GetComponent<MovementComponent>(id);
            if (enemy.defeated) {
                movement.velocity.x = 0.0f;
                continue;
            }

            CollisionComponent& collision =
                entities.template GetComponent<CollisionComponent>(id);
            const bool hitWall =
                ShouldTurnAtWall(enemy.direction, collision.onLeftWall, collision.onRightWall);
            const bool reachedLedge =
                enemy.turnAtLedges && collision.onGround &&
                !HasGroundAhead(WorldBox(collision,
                                         entities.template GetComponent<LocationComponent>(id)),
                                enemy.direction, staticBoxes);
            if (hitWall || reachedLedge) {
                enemy.direction = -enemy.direction;
            }

            movement.velocity.x = enemy.speed * static_cast<float>(enemy.direction);
            if (entities.template HasComponent<SpriteComponent>(id)) {
                entities.template GetComponent<SpriteComponent>(id).flipX =
                    enemy.direction < 0;
            }
        }

        return kContinue;
    }
};

}  // namespace ECSEngine
