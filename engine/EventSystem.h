#ifndef EVENTSYSTEM_H
#define EVENTSYSTEM_H

#include <memory>
#include <optional>
#include <string>

#include "EntityManager.h"
#include "InputComponent.h"
#include "Keyboard.h"
#include "Scene.h"
#include "SystemManager.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>

namespace ECSEngine {

template <typename... Components>
class EventSystem : public System<Components...> {
private:
    // set one key in every input
    void SetKey(ComponentStorage<InputComponent>& inputs, unsigned int key, bool isDown) {
        for (size_t i = 0; i < inputs.Size(); i++) {
            if (inputs.IsValid(i)) {
                inputs.Get(i).keydown[key] = isDown;
            }
        }
    }

    // let go of every held key
    void ClearKeys(ComponentStorage<InputComponent>& inputs) {
        for (size_t i = 0; i < inputs.Size(); i++) {
            if (inputs.IsValid(i)) {
                inputs.Get(i).keydown.reset();
            }
        }
    }

    // let go of keys released elsewhere
    void ReleaseStaleKeys(ComponentStorage<InputComponent>& inputs) {
        for (size_t i = 0; i < inputs.Size(); i++) {
            if (!inputs.IsValid(i)) {
                continue;
            }

            InputComponent& input = inputs.Get(i);
            for (unsigned int key = 0; key < Key::ScanCount; key++) {
                if (!input.keydown[key]) {
                    continue;
                }

                sf::Keyboard::Scancode code = static_cast<sf::Keyboard::Scancode>(key);
                if (!sf::Keyboard::isKeyPressed(code)) {
                    input.keydown[key] = false;
                }
            }
        }
    }

public:
    // returns this system's name
    const std::string& GetName() const override {
        static std::string name("EventSystem");
        return name;
    }

    // polls window events into input
    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        std::shared_ptr<sf::RenderWindow> window = scene->GetWindowManager().GetWindow();
        ComponentStorage<InputComponent>& inputs =
            scene->GetEntityManager().template GetComponentStorage<InputComponent>();

        // remember last frame's keys
        for (size_t i = 0; i < inputs.Size(); i++) {
            if (inputs.IsValid(i)) {
                inputs.Get(i).lastKeydown = inputs.Get(i).keydown;
            }
        }

        // keys may lift while covered
        ReleaseStaleKeys(inputs);

        while (const std::optional<sf::Event> event = window->pollEvent()) {
            // window closed
            if (event->is<sf::Event::Closed>()) {
                window->close();
                return kExit;
            }

            // forget held keys on focus loss
            if (event->is<sf::Event::FocusLost>()) {
                ClearKeys(inputs);
            }

            // a key went down
            const sf::Event::KeyPressed* pressed = event->getIf<sf::Event::KeyPressed>();
            if (pressed != nullptr && pressed->scancode != sf::Keyboard::Scan::Unknown) {
                SetKey(inputs, static_cast<unsigned int>(pressed->scancode), true);
            }

            // a key went up
            const sf::Event::KeyReleased* released = event->getIf<sf::Event::KeyReleased>();
            if (released != nullptr && released->scancode != sf::Keyboard::Scan::Unknown) {
                SetKey(inputs, static_cast<unsigned int>(released->scancode), false);
            }
        }
        return kContinue;
    }
};

}  // namespace ECSEngine

#endif  // EVENTSYSTEM_H
