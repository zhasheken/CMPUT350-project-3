#ifndef MENUSYSTEM_H
#define MENUSYSTEM_H

#include <string>

#include "InputComponent.h"
#include "Keyboard.h"
#include "Scenes.h"
#include "SystemManager.h"

enum tMenuMode { kInGame, kInPause };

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

        if (mMode != kInPause) {
            return ECSEngine::kContinue;
        }

        // Esc resumes the level
        if (Pressed(scene, ECSEngine::Key::Escape)) {
            return ECSEngine::kExit;
        }
        return ECSEngine::kContinue;
    }
};

#endif  // MENUSYSTEM_H
