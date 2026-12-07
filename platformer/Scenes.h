#ifndef SCENES_H
#define SCENES_H

#include <memory>
#include <string>

#include "CameraComponent.h"
#include "CameraFollowerComponent.h"
#include "CameraShakeComponent.h"
#include "CollisionComponent.h"
#include "DoorComponent.h"
#include "ECSEngine.h"
#include "GravityComponent.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "ParticleComponent.h"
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
        ECSEngine::RespawnComponent, ECSEngine::TextComponent, ECSEngine::ParticleComponent,     \
        ECSEngine::DoorComponent
using Engine = ECSEngine::ECSEngine<COMPONENTS>;
using Scene = ECSEngine::SceneView<COMPONENTS>;
using EngineView = ECSEngine::EngineView<COMPONENTS>;

// folder holding the game assets
extern std::string gResourcePath;

// pause box over the frozen level
std::shared_ptr<Scene> MakePauseScene(ECSEngine::EngineView<COMPONENTS>& engine);

// the first scene, the main menu
std::shared_ptr<Scene> MakeMenuScene(EngineView& engine);

// level scene, built in main.cpp
std::shared_ptr<Scene> MakeLevelScene(EngineView& engine, int levelNumber, int grandTotal);

// map loader, also in main.cpp
float LoadMap(EngineView& engine, Scene& scene, const std::string& resourcePath,
              const std::string& mapFile, int layer);

#endif  // SCENES_H
