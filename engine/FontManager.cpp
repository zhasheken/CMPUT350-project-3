#include "FontManager.h"

#include <iostream>

namespace ECSEngine {

void FontManager::RegisterFont(const std::string& fontPath, const std::string& fontName) {
    sf::Font& font = mFonts[fontName];
    if (!font.openFromFile(fontPath)) {
        std::cerr << "Could not load font " << fontPath << "\n";
        mFonts.erase(fontName);
    }
}

sf::Font* FontManager::GetFont(const std::string& fontName) {
    std::unordered_map<std::string, sf::Font>::iterator found = mFonts.find(fontName);
    if (found == mFonts.end()) {
        return nullptr;
    }

    // valid until manager is destroyed
    return &found->second;
}

}  // namespace ECSEngine
