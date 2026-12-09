#ifndef TEXTSYSTEM_H
#define TEXTSYSTEM_H

#include <memory>
#include <string>

#include "EntityManager.h"
#include "FontManager.h"
#include "LocationComponent.h"
#include "Scene.h"
#include "SystemManager.h"
#include "TextComponent.h"
#include "WindowManager.h"
#include <SFML/Graphics.hpp>

namespace ECSEngine {

template <typename... Components>
class TextSystem : public System<Components...> {
public:
    // returns this system's name
    const std::string& GetName() const override {
        static std::string name("TextSystem");
        return name;
    }

    // draws without changing any state
    bool IsDrawSystem() const override { return true; }

    // draws text in window space
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        EntityManager<Components...>& entities = scene->GetEntityManager();
        FontManager& fontManager = engine->GetFontManager();
        std::shared_ptr<sf::RenderWindow> window = scene->GetWindowManager().GetWindow();
        ComponentStorage<TextComponent>& texts =
            entities.template GetComponentStorage<TextComponent>();

        for (size_t i = 0; i < texts.Size(); i++) {
            if (!texts.IsValid(i)) {
                continue;
            }

            EntityID owner = texts.GetOwner(i);
            if (!entities.template HasComponent<LocationComponent>(owner)) {
                continue;
            }

            TextComponent& textComponent = texts.Get(i);
            sf::Font* font = fontManager.GetFont(textComponent.fontName);
            if (font == nullptr) {
                continue;
            }

            sf::Text text(*font, textComponent.text, textComponent.size);
            text.setFillColor(textComponent.color);

            // center the text on location
            sf::FloatRect local = text.getLocalBounds();
            text.setOrigin(local.position + local.size / 2.0f);

            // left aligned text starts at location
            if (textComponent.leftAligned) {
                text.setOrigin(sf::Vector2f(local.position.x,
                                            local.position.y + local.size.y / 2.0f));
            }
            Point2D location = entities.template GetComponent<LocationComponent>(owner).loc;

            // world text scrolls with the camera
            if (textComponent.inWorld) {
                location = scene->GetWindowManager().WorldToWindow(location);
            }
            text.setPosition(sf::Vector2f(location.x, location.y));
            window->draw(text);
        }
        return kContinue;
    }
};

}  // namespace ECSEngine

#endif  // TEXTSYSTEM_H
