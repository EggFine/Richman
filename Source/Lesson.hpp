#pragma once
#include "Game.hpp"
#include "UI/Guide.hpp"

namespace rich {
struct Topic {
    Label title, purpose, when, action, example, tip;
};
inline constexpr int baseTopic = int(Module::Count), tutorial = baseTopic, estates = baseTopic + 1,
                     cards = baseTopic + 2, controls = baseTopic + 3, victory = baseTopic + 4,
                     topics = baseTopic + 5;
const Topic& topic(int);
struct Lesson {
    Game game;
    be::ui::Guide guide;
    int topicId{}, count{}, building = -1;
    float clock{}, motion{}, construction = 1;
    bool autoplay{}, moving{}, assets{}, retry{};
    int choice = -1;
    bool hasChoice() const;
    Label option(int n) const;
    int solution() const;
    bool select(int n);
    Label hint{}, action{}, result{};
    Lesson(int id, bool automatic, bool english);
    void prepare();
    void apply();
    void update(float seconds);
    float progress() const;
};
} // namespace rich
