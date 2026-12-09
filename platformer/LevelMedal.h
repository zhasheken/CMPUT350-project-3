#ifndef LEVELMEDAL_H
#define LEVELMEDAL_H

#include <array>
#include <string_view>

namespace Platformer {

inline constexpr int kLevelCount = 3;

enum class LevelMedal {
    none,
    bronze,
    silver,
    gold
};

// Star totals required to pass, earn silver, and earn gold.
struct MedalThresholds {
    int bronze{};
    int silver{};
    int gold{};
};

// Medal and collected-star results retained while progressing through a campaign.
struct CampaignProgress {
    std::array<LevelMedal, kLevelCount> medals{};
    std::array<int, kLevelCount> starsCollected{};
};

// Returns the highest medal whose star threshold has been met.
inline LevelMedal MedalForScore(int score, const MedalThresholds& thresholds) {
    if (score >= thresholds.gold) {
        return LevelMedal::gold;
    }
    if (score >= thresholds.silver) {
        return LevelMedal::silver;
    }
    if (score >= thresholds.bronze) {
        return LevelMedal::bronze;
    }
    return LevelMedal::none;
}

// Returns the display label for a medal.
inline std::string_view MedalName(LevelMedal medal) {
    switch (medal) {
        case LevelMedal::bronze:
            return "BRONZE";
        case LevelMedal::silver:
            return "SILVER";
        case LevelMedal::gold:
            return "GOLD";
        case LevelMedal::none:
            return "NONE";
    }
    return "NONE";
}

}  // namespace Platformer

#endif  // LEVELMEDAL_H
