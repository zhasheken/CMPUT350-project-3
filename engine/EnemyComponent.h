#pragma once

namespace ECSEngine {

struct EnemyComponent {
    float speed{2.0f};
    int direction{1};
    bool turnAtLedges{true};
    bool defeated{};
    int removeTimer{};
};

}  // namespace ECSEngine
