#ifndef MENUSYSTEM_H
#define MENUSYSTEM_H

#include <string>

#include "InputComponent.h"
#include "Keyboard.h"
#include "Scenes.h"
#include "SystemManager.h"

enum tMenuMode { kInMenu, kInGame, kInPause, kInEnd };

class MenuSystem : public ECSEngine::System<COMPONENTS> {
private:
    tMenuMode mMode;

    // true if key was just pressed
    bool Pressed(Scene* scene, unsigned int key) {
        ECSEngine::ComponentStorage<ECSEngine::InputComponent>& inputs =
            scene->GetEntityManager().GetComponentStorage<ECSEngine::InputComponent>();

        for (size_t i = 0; i < inputs.Size(); i++) {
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
    MenuSystem(tMenuMode mode) : mMode(mode) {}

    // returns this system's name
    const std::string& GetName() const override {
        static std::string name("MenuSystem");
        return name;
    }

    // changes scenes on menu keys
    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<COMPONENTS>* engine, Scene* scene) override {
        // Esc in a level opens pause
        if (mMode == kInGame && Pressed(scene, ECSEngine::Key::Escape)) {
            engine->AddScene(MakePauseScene(*engine));
            return ECSEngine::kContinue;
        }

        // P also opens pause
        if (mMode == kInGame && Pressed(scene, ECSEngine::Key::P)) {
            engine->AddScene(MakePauseScene(*engine));
            return ECSEngine::kContinue;
        }

        if (mMode == kInMenu) {
            // Enter starts a new game
            if (Pressed(scene, ECSEngine::Key::Enter)) {
                engine->AddScene(MakeLevelScene(*engine, 1, 0));
            }

            // Esc closes the game
            if (Pressed(scene, ECSEngine::Key::Escape)) {
                return ECSEngine::kExit;
            }
            return ECSEngine::kContinue;
        }

        // Enter leaves the end screen
        if (mMode == kInEnd) {
            if (Pressed(scene, ECSEngine::Key::Enter)) {
                return ECSEngine::kExit;
            }
            return ECSEngine::kContinue;
        }

        if (mMode != kInPause) {
            return ECSEngine::kContinue;
        }

        // Esc resumes the level
        if (Pressed(scene, ECSEngine::Key::Escape)) {
            return ECSEngine::kExit;
        }

        // P also resumes the level
        if (Pressed(scene, ECSEngine::Key::P)) {
            return ECSEngine::kExit;
        }

        // Q goes back to the menu
        if (Pressed(scene, ECSEngine::Key::Q)) {
            // menu sky uses the start view
            ECSEngine::WindowManager& window = scene->GetWindowManager();
            ECSEngine::Rect bounds = window.GetWindowBounds();
            window.SetWorldCenter(ECSEngine::Point2D(bounds.width / 2.0f, bounds.height / 2.0f));

            // pop pause now, level on exit
            engine->PopScene();
            return ECSEngine::kExit;
        }
        return ECSEngine::kContinue;
    }
};

#endif  // MENUSYSTEM_H
