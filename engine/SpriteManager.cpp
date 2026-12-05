#include "SpriteManager.h"

#include <iostream>
#include <stdexcept>

namespace ECSEngine {

const int kSheetSize = 2048;
const int kPadding = 2;

SpriteManager::SpriteManager() {
    // first sprite goes top left
    mRowMinY = 0;
    mRowMaxY = 0;
    mColMinX = 0;

    // empty sheet for all sprites
    unsigned int sheetSize = static_cast<unsigned int>(kSheetSize);
    if (!mTexture.resize(sf::Vector2u(sheetSize, sheetSize))) {
        std::cerr << "Could not create sprite sheet\n";
    }
}

SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect) {
    // sprite position and size in pixels
    int sourceX = static_cast<int>(sourceRect.topLeft.x);
    int sourceY = static_cast<int>(sourceRect.topLeft.y);
    int width = static_cast<int>(sourceRect.width);
    int height = static_cast<int>(sourceRect.height);

    // name for this file and rect
    std::string key = texturePath;
    key += " " + std::to_string(sourceX);
    key += " " + std::to_string(sourceY);
    key += " " + std::to_string(width);
    key += " " + std::to_string(height);

    // reuse the id if already registered
    std::unordered_map<std::string, SpriteID>::iterator found = mSpriteMap.find(key);
    if (found != mSpriteMap.end()) {
        return found->second;
    }

    // load only this sprite area
    sf::IntRect sourceArea(sf::Vector2i(sourceX, sourceY), sf::Vector2i(width, height));
    sf::Texture spriteTexture;
    if (!spriteTexture.loadFromFile(texturePath, false, sourceArea)) {
        throw std::runtime_error("Could not load " + texturePath);
    }

    // start new row if too wide
    if (mColMinX + width > kSheetSize) {
        mColMinX = 0;
        mRowMinY = mRowMaxY + kPadding;
    }

    // stop if the sheet is full
    if (mRowMinY + height > kSheetSize) {
        throw std::runtime_error("Could not fit " + texturePath + " in sprite sheet");
    }

    // copy the sprite onto the sheet
    unsigned int sheetX = static_cast<unsigned int>(mColMinX);
    unsigned int sheetY = static_cast<unsigned int>(mRowMinY);
    mTexture.update(spriteTexture, sf::Vector2u(sheetX, sheetY));

    // sprite that points at the sheet
    sf::IntRect sheetArea(sf::Vector2i(mColMinX, mRowMinY), sf::Vector2i(width, height));
    mSprites.push_back(sf::Sprite(mTexture, sheetArea));
    SpriteID id = mSprites.size() - 1;
    mSpriteMap[key] = id;

    // next sprite goes to the right
    mColMinX = mColMinX + width + kPadding;

    // remember the tallest sprite in row
    if (mRowMinY + height > mRowMaxY) {
        mRowMaxY = mRowMinY + height;
    }

    return id;
}

sf::Sprite& SpriteManager::GetSprite(SpriteID id) {
    if (id >= mSprites.size()) {
        throw std::out_of_range("SpriteManager: sprite id " + std::to_string(id) +
                                " is out of range");
    }
    return mSprites[id];
}

}  // namespace ECSEngine
