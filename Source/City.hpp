#pragma once
#include "Game.hpp"
#include "Scene/Transit.hpp"
#include <array>

namespace rich {
inline constexpr glm::vec4 cityViewport{18, 18, 864, 864};
enum class Conditions { Cycle, Noon, Midnight, Rain, Snow };
glm::vec3 plotPoint(int id, int count, float radius = 7.32f);
float plotAngle(int id, int count);
be::scene::Curve connection(const Game&, int from, int to, Ride ride);
struct CityFrame {
    be::scene::View view;
    float hour{}, clock{}, progress{}, movement{}, construction = 1, turnTime{};
    int building = -1, focus = -1;
    Conditions conditions{};
    glm::vec3 driver{};
    int preview{};
    bool subterranean{}, strategic{}, wide{};
    float heading{};
    bool overview{}, moving{}, paused{}, upgrade{}, highQuality = true;
};
struct CityDirector {
    be::scene::Orbit rig;
    CityFrame frame{};
    Conditions weather = Conditions::Cycle;
    bool follow = true, strategy{};
    int selected = -1;
    float magnification = 1;
    explicit CityDirector();
    void reset();
    void update(const Game&, float seconds, float clock, float progress, float movement, float handoff,
                int building, float rise, bool paused);
    int pick(const Game&, glm::vec2 point) const;
    void zoom(float multiplier);
    void pan(glm::vec2 pixels);
};
} // namespace rich
