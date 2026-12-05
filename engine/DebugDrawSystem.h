#ifndef DEBUGDRAWSYSTEM_H
#define DEBUGDRAWSYSTEM_H

#include <string>

#include "CollisionComponent.h"
#include "Entity.h"
#include "EntityManager.h"
#include "InputComponent.h"
#include "Keyboard.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "Scene.h"
#include "SystemManager.h"
#include "WindowManager.h"

namespace ECSEngine {

template <typename... Components>
class DebugDrawSystem : public System<Components...> {
private:
    bool mShowBoxes = false;

    // true if D was just pressed
    bool PressedD(ComponentStorage<InputComponent>& inputs) {
        for (size_t i = 0; i < inputs.Size(); i++) {
            if (!inputs.IsValid(i)) {
                continue;
            }

            InputComponent& input = inputs.Get(i);
            if (input.keydown[Key::D] && !input.lastKeydown[Key::D]) {
                return true;
            }
        }
        return false;
    }

public:
    // returns this system's name
    const std::string& GetName() const override {
        static std::string name("DebugDrawSystem");
        return name;
    }

    // outlines collision boxes when toggled
    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        EntityManager<Components...>& entities = scene->GetEntityManager();
        ComponentStorage<InputComponent>& inputs =
            entities.template GetComponentStorage<InputComponent>();

        // D toggles the boxes
        if (PressedD(inputs)) {
            mShowBoxes = !mShowBoxes;
        }
        if (!mShowBoxes) {
            return kContinue;
        }

        ComponentStorage<CollisionComponent>& collisions =
            entities.template GetComponentStorage<CollisionComponent>();

        // outline every collision box
        for (size_t i = 0; i < collisions.Size(); i++) {
            if (!collisions.IsValid(i)) {
                continue;
            }

            EntityID owner = collisions.GetOwner(i);
            Point2D location = entities.template GetComponent<LocationComponent>(owner).loc;
            Rect box = collisions.Get(i).collisionBox;

            // boxes are relative to the location
            box.topLeft.x += location.x;
            box.topLeft.y += location.y;

            scene->GetWindowManager().DebugFrameRect(box, 255, 0, 0);
        }
        return kContinue;
    }
};

}  // namespace ECSEngine

#endif  // DEBUGDRAWSYSTEM_H
