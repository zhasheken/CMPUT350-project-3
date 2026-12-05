#pragma once

#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace ECSEngine {

// A system can continue the pipeline or request it to stop.
enum tSystemReturn { kContinue, kExit };

template <typename... Components>
class EngineView;

template <typename... Components>
class SceneView;

template <typename... Components>
class System {
public:
    // Virtual destruction lets SystemManager safely own derived systems.
    virtual ~System() = default;

    // updates using the engine and scene
    virtual tSystemReturn Run(EngineView<Components...>* engine,
                              SceneView<Components...>* scene) = 0;

    // Returns a stable display name for this system.
    virtual const std::string& GetName() const = 0;

    // true if this system only draws
    virtual bool IsDrawSystem() const { return false; }
};

template <typename... Components>
class SystemManager {
public:
    // returns kExit if any system does
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) {
        for (auto& system : mSystems) {
            if (system->Run(engine, scene) == kExit)  // system wants to exit
            {
                std::cout << system->GetName() << " requested exit from system manager\n";
                return kExit;
            }
        }
        return kContinue;
    }

    // runs only the draw systems
    void RunDrawSystems(EngineView<Components...>* engine, SceneView<Components...>* scene) {
        for (size_t i = 0; i < mSystems.size(); i++) {
            if (!mSystems[i]->IsDrawSystem()) {
                continue;
            }
            mSystems[i]->Run(engine, scene);
        }
    }

    // Takes ownership of system and appends it to the update order.
    void AddSystem(std::unique_ptr<System<Components...>>&& system) {
        mSystems.push_back(std::move(system));
    }

    // Destroys all owned systems and clears the update order.
    void ClearSystems() { mSystems.clear(); }

private:
    std::vector<std::unique_ptr<System<Components...>>> mSystems;
};

}  // namespace ECSEngine
