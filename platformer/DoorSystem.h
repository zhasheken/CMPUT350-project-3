#ifndef DOORSYSTEM_H
#define DOORSYSTEM_H

#include <string>
#include <utility>
#include <vector>

#include "CollisionComponent.h"
#include "CollisionSystem.h"
#include "DoorComponent.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "ParticleSystem.h"
#include "Scenes.h"
#include "ScoreComponent.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

// AI-assisted door glow and particle effects for issue #17/#18; see ABOUT.TXT.
class DoorSystem : public ECSEngine::System<COMPONENTS> {
private:
    int mLevelNumber;
    int mStarsNeeded;
    int mGrandTotal;
    ECSEngine::ParticleSprites mParticleSprites;
    sf::Shader* mDoorGlowShader{};
    Platformer::MedalThresholds mMedalThresholds;
    std::shared_ptr<Platformer::CampaignProgress> mCampaignProgress;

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

    // shows stars left on the door
    void ShowStarsLeft(ECSEngine::EntityManager<COMPONENTS>& entities,
                       const ECSEngine::DoorComponent& doorComponent, int starsLeft) {
        if (!entities.HasComponent<ECSEngine::SpriteComponent>(doorComponent.onesEntity) ||
            !entities.HasComponent<ECSEngine::LocationComponent>(doorComponent.onesEntity) ||
            !entities.HasComponent<ECSEngine::LocationComponent>(doorComponent.lockEntity)) {
            return;
        }

        // two digits, so cap at 99
        int shownStars = starsLeft;
        if (shownStars > 99) {
            shownStars = 99;
        }
        const int tensDigit = shownStars / 10;
        const int onesDigit = shownStars % 10;
        entities.GetComponent<ECSEngine::SpriteComponent>(doorComponent.onesEntity).textureID =
            doorComponent.digitSprites[onesDigit];

        const float lockX =
            entities.GetComponent<ECSEngine::LocationComponent>(doorComponent.lockEntity).loc.x;
        ECSEngine::LocationComponent& onesLocation =
            entities.GetComponent<ECSEngine::LocationComponent>(doorComponent.onesEntity);

        // two digits sit side by side
        if (tensDigit > 0) {
            onesLocation.loc.x = lockX + 23.0f;
            if (entities.HasComponent<ECSEngine::SpriteComponent>(doorComponent.tensEntity)) {
                entities.GetComponent<ECSEngine::SpriteComponent>(doorComponent.tensEntity)
                    .textureID = doorComponent.digitSprites[tensDigit];
            }
            return;
        }

        // one digit is centered, tens hidden
        onesLocation.loc.x = lockX + 8.0f;
        if (entities.HasComponent<ECSEngine::SpriteComponent>(doorComponent.tensEntity)) {
            entities.RemoveComponent<ECSEngine::SpriteComponent>(doorComponent.tensEntity);
        }
    }

    // removes the lock box and number
    void UnlockDoor(ECSEngine::EntityManager<COMPONENTS>& entities,
                    ECSEngine::DoorComponent& doorComponent) {
        doorComponent.isOpen = true;
        if (entities.IsEntityIDValid(doorComponent.lockEntity)) {
            entities.RemoveEntity(doorComponent.lockEntity);
        }
        if (entities.IsEntityIDValid(doorComponent.tensEntity)) {
            entities.RemoveEntity(doorComponent.tensEntity);
        }
        if (entities.IsEntityIDValid(doorComponent.onesEntity)) {
            entities.RemoveEntity(doorComponent.onesEntity);
        }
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
    DoorSystem(int levelNumber, int starsNeeded, int grandTotal,
               ECSEngine::ParticleSprites particleSprites, sf::Shader* doorGlowShader,
               Platformer::MedalThresholds medalThresholds,
               std::shared_ptr<Platformer::CampaignProgress> campaignProgress)
        : mLevelNumber(levelNumber),
          mStarsNeeded(starsNeeded),
          mGrandTotal(grandTotal),
          mParticleSprites(std::move(particleSprites)),
          mDoorGlowShader(doorGlowShader),
          mMedalThresholds(medalThresholds),
          mCampaignProgress(std::move(campaignProgress)) {}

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
        std::vector<ECSEngine::ParticleRequest> particleRequests;
        bool leaveLevel = false;

        for (size_t i = 0; i < doors.Size(); i++) {
            if (!doors.IsValid(i)) {
                continue;
            }

            ECSEngine::EntityID door = doors.GetOwner(i);
            if (!entities.HasComponent<ECSEngine::LocationComponent>(door) ||
                !entities.HasComponent<ECSEngine::SpriteComponent>(door)) {
                continue;
            }

            // locked doors show the stars left
            ECSEngine::DoorComponent& doorComponent = doors.Get(i);
            if (!doorComponent.isOpen && levelScore < mStarsNeeded) {
                ShowStarsLeft(entities, doorComponent, mStarsNeeded - levelScore);
                continue;
            }

            // enough stars removes the lock
            if (!doorComponent.isOpen) {
                UnlockDoor(entities, doorComponent);
                entities.GetComponent<ECSEngine::SpriteComponent>(door).shader =
                    mDoorGlowShader;

                // top half glows too
                if (entities.HasComponent<ECSEngine::SpriteComponent>(doorComponent.topEntity)) {
                    entities.GetComponent<ECSEngine::SpriteComponent>(doorComponent.topEntity)
                        .shader = mDoorGlowShader;
                }
                if (mParticleSprites.configured) {
                    ECSEngine::Rect doorArea =
                        entities.GetComponent<ECSEngine::SpriteComponent>(door).bounds;
                    const ECSEngine::Point2D doorLocation =
                        entities.GetComponent<ECSEngine::LocationComponent>(door).loc;
                    doorArea.topLeft.x += doorLocation.x;
                    doorArea.topLeft.y += doorLocation.y;
                    particleRequests.push_back(ECSEngine::ParticleSystemDetail::MakeRequest(
                        ECSEngine::Point2D(doorArea.topLeft.x + doorArea.width / 2.0f,
                                           doorArea.topLeft.y),
                        18, mParticleSprites.starBurst,
                        -ECSEngine::ParticleSystemDetail::kPi / 2.0f,
                        ECSEngine::ParticleSystemDetail::kPi * 2.0f, 3.0f, 24));
                }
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
            const std::size_t levelIndex = static_cast<std::size_t>(mLevelNumber - 1);
            mCampaignProgress->medals[levelIndex] =
                Platformer::MedalForScore(levelScore, mMedalThresholds);
            mCampaignProgress->starsCollected[levelIndex] = levelScore;
            engine->AddScene(MakeMedalSummaryScene(
                *engine, mLevelNumber, newTotal, mMedalThresholds, mCampaignProgress));
            leaveLevel = true;
            break;
        }

        ECSEngine::EmitParticleRequests(entities, particleRequests);
        return leaveLevel ? ECSEngine::kExit : ECSEngine::kContinue;
    }
};

#endif  // DOORSYSTEM_H
