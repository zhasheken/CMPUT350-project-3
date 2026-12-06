#pragma once

#include "MathUtil.h"
#include "SpriteManager.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {

// The sprite rectangle is relative to the entity location in the world
// This is only defined if an entity also has a LocationComponent.
class SpriteComponent {
public:
    SpriteID textureID{};
    Rect bounds{};
    bool worldSpace{};  // If false, this sprite is drawn in screen space instead of world space
    int layer{};
    bool flipX{};
    sf::Color tint{sf::Color::White};
    sf::Shader* shader{};
};

}  // namespace ECSEngine
