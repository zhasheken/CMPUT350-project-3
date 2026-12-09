#ifndef SCENES_H
#define SCENES_H

#include <memory>
#include <string>

#include "CameraComponent.h"
#include "CameraFollowerComponent.h"
#include "CameraShakeComponent.h"
#include "CollisionComponent.h"
#include "CollectibleComponent.h"
#include "DoorComponent.h"
#include "ECSEngine.h"
#include "EnemyComponent.h"
#include "EnemySystem.h"
#include "GravityComponent.h"
#include "InputComponent.h"
#include "LevelMedal.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "ParticleComponent.h"
#include "PlayerAnimationComponent.h"
#include "RespawnComponent.h"
#include "Scene.h"
#include "ScoreComponent.h"
#include "SpawnComponent.h"
#include "SpriteComponent.h"
#include "TextComponent.h"

#define COMPONENTS                                                                               \
    ECSEngine::LocationComponent, ECSEngine::MovementComponent, ECSEngine::CollisionComponent,   \
        ECSEngine::SpriteComponent, ECSEngine::SpawnComponent, ECSEngine::CameraComponent,       \
        ECSEngine::CameraFollowerComponent, ECSEngine::InputComponent,                           \
        ECSEngine::GravityComponent, ECSEngine::CameraShakeComponent, ECSEngine::ScoreComponent, \
        ECSEngine::RespawnComponent, ECSEngine::TextComponent, ECSEngine::CollectibleComponent, \
        ECSEngine::ParticleComponent, ECSEngine::DoorComponent,                                 \
        ECSEngine::PlayerAnimationComponent, ECSEngine::EnemyComponent
using Engine = ECSEngine::ECSEngine<COMPONENTS>;
using Scene = ECSEngine::SceneView<COMPONENTS>;
using EngineView = ECSEngine::EngineView<COMPONENTS>;

// folder holding the game assets
extern std::string gResourcePath;

// pause box over the frozen level
std::shared_ptr<Scene> MakePauseScene(ECSEngine::EngineView<COMPONENTS>& engine);

std::shared_ptr<Scene> MakeMenuScene(EngineView& engine);
std::shared_ptr<Scene> MakeLevelScene(
    EngineView& engine, int levelNumber, int grandTotal,
    std::shared_ptr<Platformer::CampaignProgress> progress = {});
// Creates the exit summary and continues to the next level or title menu.
std::shared_ptr<Scene> MakeMedalSummaryScene(
    EngineView& engine, int completedLevel, int grandTotal,
    const Platformer::MedalThresholds& thresholds,
    const std::shared_ptr<Platformer::CampaignProgress>& progress);
float LoadMap(EngineView& engine, Scene& scene, const std::string& resourcePath,
              const std::string& mapFile, int layer,
              const ECSEngine::EnemySpriteSet* enemySprites = nullptr);

#endif  // SCENES_H
