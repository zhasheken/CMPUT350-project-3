#pragma once

#include <string>

#include "Entity.h"
#include "SpriteManager.h"
#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {

// The sprite rectangle is relative to the entity location in the world
// This is only defined if an entity also has a LocationComponent.
class SpawnComponent {
public:
    EntityID entityID{};  // The entity that this spawn component is attached to
    std::string spawnType{};
    SpriteID spawnTextureID{};
    sf::Shader* spawnShader{};
    // sprite layer for spawned stars
    int spawnLayer{};
    int timeToNextSpawn{};
    int timeBetweenSpawns{};  // in frames
    int totalSpawns{};
};

}  // namespace ECSEngine
