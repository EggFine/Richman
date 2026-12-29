#pragma once
#include "Catalog.hpp"
#include "Core/Features.hpp"
#include <string>

namespace rich {
enum class Module {
    Items,
    Abilities,
    Auctions,
    Trading,
    Transport,
    Branches,
    Stocks,
    Lottery,
    Development,
    Freight,
    Licences,
    Districts,
    Economy,
    Count
};
using Switches = be::Features<int(Module::Count)>;
using Flags = Switches::Mask;
constexpr Flags bit(Module id) {
    return Flags{1} << int(id);
}
inline constexpr Switches modules = [] {
    Switches config;
    config.needs[int(Module::Freight)] = bit(Module::Transport);
    config.needs[int(Module::Licences)] = bit(Module::Transport);
    config.needs[int(Module::Districts)] = bit(Module::Development);
    return config;
}();
inline constexpr Flags presets[]{0, bit(Module::Items) | bit(Module::Abilities),
                                 bit(Module::Transport) | bit(Module::Branches), Switches::all};
inline constexpr Label playsets[]{{"经典家庭", "Family"},
                                  {"欢乐派对", "Party"},
                                  {"城市旅行", "Tour"},
                                  {"商业大亨", "Tycoon"},
                                  {"自定义", "Custom"}};
enum class Goal { Classic, Short, Wealth, Friendly, Season };
inline constexpr Label goals[]{{"经典赛", "Classic"},
                               {"欢乐短局", "Quick play"},
                               {"财富竞赛", "Fortune"},
                               {"家庭友好", "Together"},
                               {"限时赛", "Sprint"}};
inline constexpr Label endings[]{{"最后留下的玩家获胜", "Last player standing"},
                                 {"15 轮后比总资产", "Highest worth in 15 rounds"},
                                 {"总资产先到 $40,000", "First to $40,000"},
                                 {"破产获援助，15 轮一起玩到底", "15 rounds with rescue funds"},
                                 {"30 轮后比总资产", "Highest worth in 30 rounds"}};
inline constexpr Money targetWealth = 40000;
struct SeatStyle {
    int actor{}, color{};
    std::string nickname;
};
bool validNickname(std::string_view);
struct Family {
    Flags flags{};
    Goal goal = Goal::Classic;
    std::array<SeatStyle, maxPlayers> styles{};
    Family() {
        for (int i = 0; i < maxPlayers; ++i) styles[i].actor = styles[i].color = i;
    }
    bool has(Module m) const { return (flags & bit(m)) != 0; }
    bool valid(int count) const;
    int preset() const {
        for (int i = 0; i < 4; ++i)
            if (flags == presets[i]) return i;
        return 4;
    }
};
} // namespace rich
