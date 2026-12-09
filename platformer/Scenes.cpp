#include "Scenes.h"

#include <memory>
#include <string>
#include <utility>

#include "EventSystem.h"
#include "MenuSystem.h"
#include "SpriteSystem.h"
#include "TextSystem.h"

namespace {

void AddMenuBackground(EngineView& engine, Scene& scene) {
    LoadMap(engine, scene, gResourcePath, "sky-far.map", -2);
    LoadMap(engine, scene, gResourcePath, "sky-mid.map", -1);
    LoadMap(engine, scene, gResourcePath, "sky-near.map", 0);
}

class CampaignSummarySystem : public ECSEngine::System<COMPONENTS> {
private:
    int mCompletedLevel;
    int mGrandTotal;
    std::shared_ptr<Platformer::CampaignProgress> mProgress;

    bool Pressed(Scene* scene, unsigned int key) {
        ECSEngine::ComponentStorage<ECSEngine::InputComponent>& inputs =
            scene->GetEntityManager().GetComponentStorage<ECSEngine::InputComponent>();
        for (size_t i = 0; i < inputs.Size(); ++i) {
            if (!inputs.IsValid(i)) {
                continue;
            }
            ECSEngine::InputComponent& input = inputs.Get(i);
            if (input.keydown[key] && !input.lastKeydown[key]) {
                return true;
            }
        }
        return false;
    }

public:
    CampaignSummarySystem(int completedLevel, int grandTotal,
                          std::shared_ptr<Platformer::CampaignProgress> progress)
        : mCompletedLevel(completedLevel),
          mGrandTotal(grandTotal),
          mProgress(std::move(progress)) {}

    const std::string& GetName() const override {
        static std::string name("CampaignSummarySystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<COMPONENTS>* engine,
                                 Scene* scene) override {
        if (!Pressed(scene, ECSEngine::Key::Enter)) {
            return ECSEngine::kContinue;
        }
        if (mCompletedLevel < Platformer::kLevelCount) {
            engine->AddScene(
                MakeLevelScene(*engine, mCompletedLevel + 1, mGrandTotal, mProgress));
        }
        return ECSEngine::kExit;
    }
};

}  // namespace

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

    AddMenuBackground(engine, *menu);

    AddMenuBox(engine, *menu, kBoxWidth, kBoxHeight);

    // title and controls, top to bottom
    AddMenuText(*menu, "Star Dash", -104.0f, kTitleSize);
    AddMenuText(*menu, "ARROWS to move", -29.0f, kTextSize);
    AddMenuText(*menu, "Z to jump", 4.0f, kTextSize);
    AddMenuText(*menu, "C to dash", 37.0f, kTextSize);
    AddMenuText(*menu, "ESC or P to pause", 70.0f, kTextSize);
    AddMenuText(*menu, "Press ENTER to start", 121.0f, kTextSize);

    ECSEngine::SystemManager<COMPONENTS>& systems = menu->GetSystemManager();
    systems.AddSystem(std::make_unique<ECSEngine::EventSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<MenuSystem>(kInMenu));
    systems.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>());
    return menu;
}

std::shared_ptr<Scene> MakeMedalSummaryScene(
    EngineView& engine, int completedLevel, int grandTotal,
    const Platformer::MedalThresholds& thresholds,
    const std::shared_ptr<Platformer::CampaignProgress>& progress) {
    std::shared_ptr<Scene> summary = engine.MakeScene();
    ECSEngine::EntityManager<COMPONENTS>& entities = summary->GetEntityManager();

    const ECSEngine::EntityID keys = entities.CreateEntity("summaryKeys");
    entities.AddComponent(keys, ECSEngine::InputComponent(keys));

    AddMenuBackground(engine, *summary);
    AddMenuBox(engine, *summary, 760.0f, 560.0f);

    const bool campaignComplete = completedLevel == Platformer::kLevelCount;
    const float titleOffset = campaignComplete ? -205.0f : -160.0f;
    const std::string title =
        campaignComplete ? "Star Dash"
                         : "LEVEL " + std::to_string(completedLevel) + " COMPLETE";
    AddMenuText(*summary, title, titleOffset, 56);

    if (completedLevel < Platformer::kLevelCount) {
        const std::size_t levelIndex = static_cast<std::size_t>(completedLevel - 1);
        AddMenuText(*summary,
                    "MEDAL: " +
                        std::string(Platformer::MedalName(progress->medals[levelIndex])),
                    -65.0f, 48);
        AddMenuText(*summary,
                    "STARS: " + std::to_string(progress->starsCollected[levelIndex]) + " / " +
                        std::to_string(thresholds.gold),
                    -5.0f, 36);
        AddMenuText(*summary,
                    "BRONZE " + std::to_string(thresholds.bronze) + "  SILVER " +
                        std::to_string(thresholds.silver) + "  GOLD " +
                        std::to_string(thresholds.gold),
                    55.0f, 24);
        AddMenuText(*summary, "PRESS ENTER FOR NEXT LEVEL", 160.0f, 32);
    } else {
        AddMenuText(*summary, "Campaign Complete!", -140.0f, 40);
        for (std::size_t i = 0; i < progress->medals.size(); ++i) {
            const std::string row =
                "LEVEL " + std::to_string(i + 1) + ": " +
                std::string(Platformer::MedalName(progress->medals[i])) + "  (" +
                std::to_string(progress->starsCollected[i]) + " STARS)";
            AddMenuText(*summary, row, -65.0f + static_cast<float>(i) * 45.0f, 32);
        }
        AddMenuText(*summary, "TOTAL STARS: " + std::to_string(grandTotal), 95.0f, 32);
        AddMenuText(*summary, "Press ENTER to return to the main menu", 180.0f, 32);
    }

    ECSEngine::SystemManager<COMPONENTS>& systems = summary->GetSystemManager();
    systems.AddSystem(std::make_unique<ECSEngine::EventSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<CampaignSummarySystem>(
        completedLevel, grandTotal, progress));
    systems.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>());
    return summary;
}
