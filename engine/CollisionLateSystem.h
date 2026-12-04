#pragma once

#include "CollisionComponent.h"
#include "Entity.h"
#include "EntityManager.h"
#include "LocationComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

template <typename... Components>
class CollisionLateSystem : public System<Components...> {
public:
    // Returns this system's stable name.
    const std::string& GetName() const override {
        static std::string name("CollisionLateSystem");
        return name;
    }

    // Captures current collision boxes in world space before movement for this frame.
    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        EntityManager<Components...>& entities = scene->GetEntityManager();
        ComponentStorage<CollisionComponent>& collisions =
            entities.template GetComponentStorage<CollisionComponent>();

        // save boxes before anything moves
        for (size_t i = 0; i < collisions.Size(); i++) {
            if (!collisions.IsValid(i)) {
                continue;
            }

            // skip boxes with no location
            EntityID owner = collisions.GetOwner(i);
            if (!entities.template HasComponent<LocationComponent>(owner)) {
                continue;
            }

            Point2D location = entities.template GetComponent<LocationComponent>(owner).loc;
            CollisionComponent& collision = collisions.Get(i);

            // store it in world coordinates
            collision.previousCollisionBox = collision.collisionBox;
            collision.previousCollisionBox.topLeft.x += location.x;
            collision.previousCollisionBox.topLeft.y += location.y;
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
