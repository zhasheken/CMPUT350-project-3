#ifndef TOTALDISPLAYSYSTEM_H
#define TOTALDISPLAYSYSTEM_H

#include <string>

#include "Scenes.h"
#include "ScoreComponent.h"
#include "SystemManager.h"
#include "TextComponent.h"

// shows earlier levels plus this level
class TotalDisplaySystem : public ECSEngine::System<COMPONENTS> {
private:
    int mGrandTotal;
    ECSEngine::EntityID mTotalText;

public:
    TotalDisplaySystem(int grandTotal, ECSEngine::EntityID totalText)
        : mGrandTotal(grandTotal), mTotalText(totalText) {}

    // returns this system's name
    const std::string& GetName() const override {
        static std::string name("TotalDisplaySystem");
        return name;
    }

    // updates the total text every frame
    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<COMPONENTS>*, Scene* scene) override {
        ECSEngine::EntityManager<COMPONENTS>& entities = scene->GetEntityManager();
        if (!entities.HasComponent<ECSEngine::TextComponent>(mTotalText)) {
            return ECSEngine::kContinue;
        }

        // stars collected in this level
        ECSEngine::ComponentStorage<ECSEngine::ScoreComponent>& scores =
            entities.GetComponentStorage<ECSEngine::ScoreComponent>();
        int levelScore = 0;
        for (size_t i = 0; i < scores.Size(); i++) {
            if (scores.IsValid(i)) {
                levelScore = scores.Get(i).score;
                break;
            }
        }

        const int liveTotal = mGrandTotal + levelScore;
        entities.GetComponent<ECSEngine::TextComponent>(mTotalText).text =
            "TOTAL: " + std::to_string(liveTotal);
        return ECSEngine::kContinue;
    }
};

#endif  // TOTALDISPLAYSYSTEM_H
