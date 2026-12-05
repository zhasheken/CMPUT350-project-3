#include "Scenes.h"

#include <memory>

#include "EventSystem.h"
#include "MenuSystem.h"
#include "SpriteSystem.h"

std::shared_ptr<Scene> MakePauseScene(ECSEngine::EngineView<COMPONENTS>& engine) {
    const float kBoxWidth = 576.0f;
    const float kBoxHeight = 192.0f;

    std::shared_ptr<Scene> pause = engine.MakeScene();
    pause->SetDrawsSceneBelow(true);
    ECSEngine::EntityManager<COMPONENTS>& entities = pause->GetEntityManager();

    // keyboard input for the pause scene
    ECSEngine::EntityID keys = entities.CreateEntity("pauseKeys");
    entities.AddComponent(keys, ECSEngine::InputComponent(keys));

    // box in the window center
    ECSEngine::EntityID box = entities.CreateEntity("pauseBox");
    ECSEngine::Rect window = pause->GetWindowManager().GetWindowBounds();
    ECSEngine::LocationComponent location;
    location.loc.x = (window.width - kBoxWidth) / 2.0f;
    location.loc.y = (window.height - kBoxHeight) / 2.0f;
    entities.AddComponent(box, location);

    ECSEngine::Rect boxRect{ECSEngine::Point2D(0, 0), 192, 64};
    ECSEngine::SpriteComponent sprite;
    sprite.textureID =
        engine.GetSpriteManager().RegisterTexture(gResourcePath + "ui/box.png", boxRect);
    sprite.bounds.width = kBoxWidth;
    sprite.bounds.height = kBoxHeight;
    sprite.worldSpace = false;
    entities.AddComponent(box, sprite);

    ECSEngine::SystemManager<COMPONENTS>& systems = pause->GetSystemManager();
    systems.AddSystem(std::make_unique<ECSEngine::EventSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<MenuSystem>(kInPause));
    systems.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    return pause;
}
