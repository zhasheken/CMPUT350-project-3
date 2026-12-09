#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

using SpriteID = size_t;
class SpriteManager {
public:
	SpriteManager();
	~SpriteManager() = default;
	SpriteManager(const SpriteManager &) = delete;
	SpriteManager &operator=(const SpriteManager &) = delete;
	// Copies sourceRect into the atlas and returns its ID; repeated calls return the same ID.
	// Throws std::runtime_error if the image cannot be loaded.
	[[nodiscard]] SpriteID RegisterTexture(const std::string &texturePath, const Rect &sourceRect);
	// Returns a sprite owned by this manager; the reference may be invalidated by RegisterTexture.
	// Throws std::out_of_range for an unknown id.
	sf::Sprite &GetSprite(SpriteID id);
	// Returns the atlas texture; the reference lasts until manager destruction.
	sf::Texture &GetTexture() { return mTexture; }
private:
	int mRowMinY, mRowMaxY, mColMinX;
	sf::Texture mTexture;
	std::unordered_map<std::string, SpriteID> mSpriteMap;
	std::vector<sf::Sprite> mSprites;
};

}  // namespace ECSEngine
