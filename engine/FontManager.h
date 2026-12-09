#ifndef FONTMANAGER_H
#define FONTMANAGER_H

#include <string>
#include <unordered_map>

#include <SFML/Graphics/Font.hpp>

namespace ECSEngine {

class FontManager {
public:
    FontManager() = default;
    ~FontManager() = default;
    FontManager(const FontManager&) = delete;
    FontManager& operator=(const FontManager&) = delete;

    // loads a font under a name
    void RegisterFont(const std::string& fontPath, const std::string& fontName);

    // returns nullptr if name is missing
    // Otherwise returns a font owned by this manager; the pointer lasts until manager destruction.
    sf::Font* GetFont(const std::string& fontName);

private:
    std::unordered_map<std::string, sf::Font> mFonts;
};

}  // namespace ECSEngine

#endif  // FONTMANAGER_H
