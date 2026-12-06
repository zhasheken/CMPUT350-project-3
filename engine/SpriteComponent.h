#pragma once

#include <cstddef>
#include <vector>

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
    std::vector<SpriteID> animationFrames{};  // empty means not animated
    int ticksPerFrame{1};
    int animationTicks{};
    std::size_t currentFrame{};
};

// starts new frames, ignores the same frames
inline void SetAnimation(SpriteComponent& sprite, const std::vector<SpriteID>& frames,
                         int ticksPerFrame) {
    if (sprite.animationFrames == frames) {
        return;
    }

    sprite.animationFrames = frames;
    sprite.ticksPerFrame = ticksPerFrame;
    sprite.animationTicks = 0;
    sprite.currentFrame = 0;
    if (!frames.empty()) {
        sprite.textureID = frames[0];
    }
}

}  // namespace ECSEngine
