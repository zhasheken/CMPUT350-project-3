#ifndef DOOR_COMPONENT_H
#define DOOR_COMPONENT_H

#include "Entity.h"
#include "SpriteManager.h"

namespace ECSEngine {

// door that ends the level
struct DoorComponent {
    bool isOpen{true};  // closed doors do nothing
    EntityID topEntity{};  // the door's top half
    EntityID lockEntity{};  // lock box above the door
    EntityID tensEntity{};  // tens digit of stars left
    EntityID onesEntity{};  // ones digit of stars left
    SpriteID digitSprites[10]{};
};

}  // namespace ECSEngine

#endif
