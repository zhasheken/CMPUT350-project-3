#ifndef MEDALDISPLAYSYSTEM_H
#define MEDALDISPLAYSYSTEM_H

#include <string>

#include "Scenes.h"
#include "SystemManager.h"

// Updates a screen-space label with the medal currently earned in this level.
class MedalDisplaySystem : public ECSEngine::System<COMPONENTS> {
private:
    ECSEngine::EntityID mDisplayText;
    Platformer::MedalThresholds mThresholds;

public:
    // Uses the display entity and the current level's medal thresholds.
    MedalDisplaySystem(ECSEngine::EntityID displayText,
                       Platformer::MedalThresholds thresholds)
        : mDisplayText(displayText), mThresholds(thresholds) {}

    // Returns the stable system name.
    const std::string& GetName() const override {
        static std::string name("MedalDisplaySystem");
        return name;
    }

    // Updates the live medal label from the current score.
    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<COMPONENTS>*,
                                 Scene* scene) override {
        ECSEngine::EntityManager<COMPONENTS>& entities = scene->GetEntityManager();
        if (!entities.HasComponent<ECSEngine::TextComponent>(mDisplayText)) {
            return ECSEngine::kContinue;
        }

        int score = 0;
        ECSEngine::ComponentStorage<ECSEngine::ScoreComponent>& scores =
            entities.GetComponentStorage<ECSEngine::ScoreComponent>();
        for (size_t i = 0; i < scores.Size(); ++i) {
            if (scores.IsValid(i)) {
                score = scores.Get(i).score;
                break;
            }
        }

        const Platformer::LevelMedal medal = Platformer::MedalForScore(score, mThresholds);
        entities.GetComponent<ECSEngine::TextComponent>(mDisplayText).text =
            "MEDAL: " + std::string(Platformer::MedalName(medal));
        return ECSEngine::kContinue;
    }
};

#endif  // MEDALDISPLAYSYSTEM_H
