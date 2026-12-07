#ifndef DOORSYSTEM_H
#define DOORSYSTEM_H

#include <string>

#include "CollisionComponent.h"
#include "CollisionSystem.h"
#include "DoorComponent.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "Scenes.h"
#include "ScoreComponent.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

const int kLastLevel = 3;

class DoorSystem : public ECSEngine::System<COMPONENTS> {
private:
    int mLevelNumber;
    int mStarsNeeded;
    int mGrandTotal;

    // stars collected in this level
    int LevelScore(ECSEngine::EntityManager<COMPONENTS>& entities) {
        ECSEngine::ComponentStorage<ECSEngine::ScoreComponent>& scores =
            entities.GetComponentStorage<ECSEngine::ScoreComponent>();

        for (size_t i = 0; i < scores.Size(); i++) {
            if (scores.IsValid(i)) {
                return scores.Get(i).score;
            }
        }
        return 0;
    }

    // true if a player touches the area
    bool PlayerTouches(ECSEngine::EntityManager<COMPONENTS>& entities,
                       const ECSEngine::Rect& doorArea) {
        ECSEngine::ComponentStorage<ECSEngine::InputComponent>& inputs =
            entities.GetComponentStorage<ECSEngine::InputComponent>();

        for (size_t i = 0; i < inputs.Size(); i++) {
            if (!inputs.IsValid(i)) {
                continue;
            }

            ECSEngine::EntityID player = inputs.GetOwner(i);
            if (!entities.HasComponent<ECSEngine::LocationComponent>(player) ||
                !entities.HasComponent<ECSEngine::CollisionComponent>(player)) {
                continue;
            }

            // player box in the world
            ECSEngine::Rect playerBox =
                entities.GetComponent<ECSEngine::CollisionComponent>(player).collisionBox;
            const ECSEngine::Point2D playerLocation =
                entities.GetComponent<ECSEngine::LocationComponent>(player).loc;
            playerBox.topLeft.x += playerLocation.x;
            playerBox.topLeft.y += playerLocation.y;
            if (ECSEngine::CollisionSystemDetail::Overlaps(playerBox, doorArea)) {
                return true;
            }
        }
        return false;
    }

public:
    DoorSystem(int levelNumber, int starsNeeded, int grandTotal)
        : mLevelNumber(levelNumber), mStarsNeeded(starsNeeded), mGrandTotal(grandTotal) {}

    // returns this system's name
    const std::string& GetName() const override {
        static std::string name("DoorSystem");
        return name;
    }

    // open doors lead to the next level
    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<COMPONENTS>* engine, Scene* scene) override {
        ECSEngine::EntityManager<COMPONENTS>& entities = scene->GetEntityManager();
        ECSEngine::ComponentStorage<ECSEngine::DoorComponent>& doors =
            entities.GetComponentStorage<ECSEngine::DoorComponent>();
        const int levelScore = LevelScore(entities);

        // doors stay locked without enough stars
        if (levelScore < mStarsNeeded) {
            return ECSEngine::kContinue;
        }

        for (size_t i = 0; i < doors.Size(); i++) {
            if (!doors.IsValid(i) || !doors.Get(i).isOpen) {
                continue;
            }

            ECSEngine::EntityID door = doors.GetOwner(i);
            if (!entities.HasComponent<ECSEngine::LocationComponent>(door) ||
                !entities.HasComponent<ECSEngine::SpriteComponent>(door)) {
                continue;
            }

            // door area is its sprite
            ECSEngine::Rect doorArea = entities.GetComponent<ECSEngine::SpriteComponent>(door).bounds;
            const ECSEngine::Point2D doorLocation =
                entities.GetComponent<ECSEngine::LocationComponent>(door).loc;
            doorArea.topLeft.x += doorLocation.x;
            doorArea.topLeft.y += doorLocation.y;
            if (!PlayerTouches(entities, doorArea)) {
                continue;
            }

            // next level uses the start view
            ECSEngine::WindowManager& window = scene->GetWindowManager();
            ECSEngine::Rect bounds = window.GetWindowBounds();
            window.SetWorldCenter(ECSEngine::Point2D(bounds.width / 2.0f, bounds.height / 2.0f));

            // add this level's stars to the total
            const int newTotal = mGrandTotal + levelScore;

            // last level returns to the menu
            if (mLevelNumber < kLastLevel) {
                engine->AddScene(MakeLevelScene(*engine, mLevelNumber + 1, newTotal));
            }
            return ECSEngine::kExit;
        }
        return ECSEngine::kContinue;
    }
};

#endif  // DOORSYSTEM_H
