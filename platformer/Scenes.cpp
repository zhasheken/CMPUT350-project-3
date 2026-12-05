#include "Scenes.h"

#include <memory>

#include "EventSystem.h"
#include "MenuSystem.h"

std::shared_ptr<Scene> MakePauseScene(ECSEngine::EngineView<COMPONENTS>& engine) {
    std::shared_ptr<Scene> pause = engine.MakeScene();
    ECSEngine::EntityManager<COMPONENTS>& entities = pause->GetEntityManager();

    // keyboard input for the pause scene
    ECSEngine::EntityID keys = entities.CreateEntity("pauseKeys");
    entities.AddComponent(keys, ECSEngine::InputComponent(keys));

    ECSEngine::SystemManager<COMPONENTS>& systems = pause->GetSystemManager();
    systems.AddSystem(std::make_unique<ECSEngine::EventSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<MenuSystem>(kInPause));
    return pause;
}
