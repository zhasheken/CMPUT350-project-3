#ifndef TEXTCOMPONENT_H
#define TEXTCOMPONENT_H

#include <string>

#include <SFML/Graphics/Color.hpp>

namespace ECSEngine {

// centered on the entity location
struct TextComponent {
    std::string text;
    std::string fontName;
    unsigned int size = 32;
    sf::Color color = sf::Color::White;
    bool inWorld = false;  // moves with the camera when true
    bool leftAligned = false;  // left edge starts at location
};

}  // namespace ECSEngine

#endif  // TEXTCOMPONENT_H
