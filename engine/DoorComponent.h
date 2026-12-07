#ifndef DOOR_COMPONENT_H
#define DOOR_COMPONENT_H

namespace ECSEngine {

// door that ends the level
struct DoorComponent {
    bool isOpen{true};  // closed doors do nothing
};

}  // namespace ECSEngine

#endif
