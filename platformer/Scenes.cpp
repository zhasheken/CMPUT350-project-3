#include "Scenes.h"

#include <memory>
#include <string>

#include "EventSystem.h"
#include "MenuSystem.h"
#include "SpriteSystem.h"
#include "TextSystem.h"

void AddMenuBox(EngineView& engine, Scene& scene, float width, float height) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();

    // box in the window center
    ECSEngine::EntityID box = entities.CreateEntity("menuBox");
    ECSEngine::Rect window = scene.GetWindowManager().GetWindowBounds();
    ECSEngine::LocationComponent location;
    location.loc.x = (window.width - width) / 2.0f;
    location.loc.y = (window.height - height) / 2.0f;
    entities.AddComponent(box, location);

    ECSEngine::Rect boxRect{ECSEngine::Point2D(0, 0), 192, 64};
    ECSEngine::SpriteComponent sprite;
    sprite.textureID =
        engine.GetSpriteManager().RegisterTexture(gResourcePath + "ui/box.png", boxRect);
    sprite.bounds.width = width;
    sprite.bounds.height = height;
    sprite.worldSpace = false;
    sprite.layer = 100;
    entities.AddComponent(box, sprite);
}

std::shared_ptr<Scene> MakePauseScene(ECSEngine::EngineView<COMPONENTS>& engine) {
    const float kBoxWidth = 576.0f;
    const float kBoxHeight = 192.0f;

    std::shared_ptr<Scene> pause = engine.MakeScene();
    pause->SetDrawsSceneBelow(true);
    ECSEngine::EntityManager<COMPONENTS>& entities = pause->GetEntityManager();

    // keyboard input for the pause scene
    ECSEngine::EntityID keys = entities.CreateEntity("pauseKeys");
    entities.AddComponent(keys, ECSEngine::InputComponent(keys));

    AddMenuBox(engine, *pause, kBoxWidth, kBoxHeight);
    ECSEngine::Rect window = pause->GetWindowManager().GetWindowBounds();

    // title in the box center
    ECSEngine::EntityID title = entities.CreateEntity("pauseTitle");
    ECSEngine::LocationComponent titleLocation;
    titleLocation.loc.x = window.width / 2.0f;
    titleLocation.loc.y = window.height / 2.0f;
    entities.AddComponent(title, titleLocation);

    ECSEngine::TextComponent text;
    text.text = "PAUSED";
    text.fontName = "pixel";
    text.size = 144;
    text.color = sf::Color::Black;
    entities.AddComponent(title, text);

    ECSEngine::SystemManager<COMPONENTS>& systems = pause->GetSystemManager();
    systems.AddSystem(std::make_unique<ECSEngine::EventSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<MenuSystem>(kInPause));
    systems.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>());
    return pause;
}

// one line of centered menu text
void AddMenuText(Scene& scene, const std::string& words, float yFromCenter, unsigned int size) {
    ECSEngine::EntityManager<COMPONENTS>& entities = scene.GetEntityManager();
    ECSEngine::Rect window = scene.GetWindowManager().GetWindowBounds();

    ECSEngine::EntityID line = entities.CreateEntity("menuText");
    ECSEngine::LocationComponent location;
    location.loc.x = window.width / 2.0f;
    location.loc.y = window.height / 2.0f + yFromCenter;
    entities.AddComponent(line, location);

    ECSEngine::TextComponent text;
    text.text = words;
    text.fontName = "pixel";
    text.size = size;
    text.color = sf::Color::Black;
    entities.AddComponent(line, text);
}

std::shared_ptr<Scene> MakeMenuScene(EngineView& engine) {
    const float kBoxWidth = 576.0f;
    const float kBoxHeight = 384.0f;
    const unsigned int kTitleSize = 112;
    const unsigned int kTextSize = 40;

    std::shared_ptr<Scene> menu = engine.MakeScene();
    ECSEngine::EntityManager<COMPONENTS>& entities = menu->GetEntityManager();

    // keyboard input for the menu
    ECSEngine::EntityID keys = entities.CreateEntity("menuKeys");
    entities.AddComponent(keys, ECSEngine::InputComponent(keys));

    // same sky as the level
    LoadMap(engine, *menu, gResourcePath, "sky-far.map", -2);
    LoadMap(engine, *menu, gResourcePath, "sky-mid.map", -1);
    LoadMap(engine, *menu, gResourcePath, "sky-near.map", 0);

    AddMenuBox(engine, *menu, kBoxWidth, kBoxHeight);

    // title and controls, top to bottom
    AddMenuText(*menu, "PLATFORMER", -120.0f, kTitleSize);
    AddMenuText(*menu, "ARROWS TO MOVE", -45.0f, kTextSize);
    AddMenuText(*menu, "Z TO JUMP", -12.0f, kTextSize);
    AddMenuText(*menu, "C TO DASH", 21.0f, kTextSize);
    AddMenuText(*menu, "ESC TO PAUSE", 54.0f, kTextSize);
    AddMenuText(*menu, "PRESS ENTER TO START", 105.0f, kTextSize);
    AddMenuText(*menu, "ESC TO QUIT", 138.0f, kTextSize);

    ECSEngine::SystemManager<COMPONENTS>& systems = menu->GetSystemManager();
    systems.AddSystem(std::make_unique<ECSEngine::EventSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<MenuSystem>(kInMenu));
    systems.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>());
    return menu;
}
