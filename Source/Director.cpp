#include "City.hpp"
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
namespace rich {
using namespace glm;
float plotAngle(int id, int count) {
    return -(id / (count / 4)) * half_pi<float>();
}
vec3 plotPoint(int id, int count, float radius) {
    const int side = count / 4;
    const float u = 1 - 2.f * (id % side) / side;
    switch (id / side) {
    case 0: return {u * radius, 0, radius};
    case 1: return {-radius, 0, u * radius};
    case 2: return {-u * radius, 0, -radius};
    default: return {radius, 0, -u * radius};
    }
}
CityDirector::CityDirector() {
    reset();
}
void CityDirector::reset() {
    rig.goal = rig.current = {{0, -2.12f, 0}, -.47f, .72f, 13.25f};
    follow = true;
    magnification = 1;
    selected = -1;
    frame.hour = 10;
    frame.view = rig.view(cityViewport);
}
void CityDirector::zoom(float multiplier) {
    if (follow)
        magnification = std::clamp(magnification * multiplier, .68f, 2.25f);
    else
        rig.goal.halfHeight = std::clamp(rig.goal.halfHeight / multiplier, 2.4f, 15.f);
}
void CityDirector::pan(vec2 pixels) {
    if (follow) rig.goal = rig.current;
    follow = false;
    selected = -1;
    rig.pan(pixels, cityViewport.w);
    rig.goal.target = clamp(rig.goal.target, vec3(-8, -1, -8), vec3(8, 2, 8));
}
void CityDirector::update(const Game& g, float seconds, float clock, float progress, float movement,
                          float handoff, int building, float rise, bool paused) {
    if (selected >= g.size()) selected = -1;
    auto& f = frame;
    const int here = g.position(), next = (here + 1) % g.size();
    const bool moving = g.phase == Phase::Walking;
    const bool rolling = g.phase == Phase::Rolling || g.phase == Phase::Rolled;
    const bool bought = building >= 0 && building < g.size() && rise < 1;
    f.conditions = weather;
    f.clock = clock;
    f.progress = progress;
    f.turnTime = handoff;
    f.movement = moving ? movement : 0;
    f.driver = mix(plotPoint(here, g.size(), 5.94f), plotPoint(next, g.size(), 5.94f), f.movement);
    f.building = bought ? building : -1;
    f.construction = bought ? rise : 1;
    f.paused = paused;
    f.focus = selected >= 0 ? selected : bought ? building : here;
    f.overview = follow && g.phase == Phase::Ready && handoff > 1.72f && !g.current().bot && !bought;
    if (follow) {
        auto& lens = rig.goal;
        const bool closeup =
            g.phase == Phase::Offer || g.phase == Phase::Arrived || g.phase == Phase::Ending || bought;
        const bool intro = handoff < .14f && g.day == 1 && here == 0 && !g.turn;
        const bool wide = f.overview || intro || g.phase == Phase::Over;
        const auto center = closeup ? mix(f.driver, plotPoint(f.focus, g.size()), .64f) : f.driver;
        lens.target = wide ? vec3(0, -2.12f, 0) : mix(center, vec3(0), rolling ? .48f : .20f) + vec3(0, .18f, 0);
        // Gain clearance over near-side rooftops while settling on a deed.
        const float elevation = closeup ? std::min(1.12f, .884f + .055f * g.deeds[here].level) : .753f;
        lens.elevation = wide ? .72f : rolling ? 1.06f : moving ? .81f : elevation;
        lens.halfHeight = std::clamp((wide      ? 13.25f
                                      : rolling ? 7.9f
                                      : closeup ? 4.18f
                                      : moving  ? 5.28f
                                                : 5.05f) /
                                         magnification,
                                     2.45f, 15.f);
    }
    const auto old = rig.current;
    rig.update(seconds, moving ? 10.5f : 4.7f);
    f.moving = length(old.target - rig.current.target) > .002f || std::abs(old.yaw - rig.current.yaw) > .001f ||
               std::abs(old.halfHeight - rig.current.halfHeight) > .002f;
    f.view = rig.view(cityViewport);
    const float daylight = std::fmod(10.f + clock * .102f, 24.f);
    const float hour = weather == Conditions::Cycle      ? daylight
                       : weather == Conditions::Midnight ? 23.f
                       : weather == Conditions::Rain     ? 17.f
                       : weather == Conditions::Snow     ? 8.f
                                                         : 12.f;
    if (!f.hour && clock < .02f) f.hour = hour;
    f.hour = std::fmod(24.f + f.hour + std::remainder(hour - f.hour, 24.f) * (1 - std::exp(-seconds * 6)), 24.f);
}
int CityDirector::pick(const Game& g, vec2 point) const {
    if (point.x < cityViewport.x || point.y < cityViewport.y || point.x >= cityViewport.x + cityViewport.z ||
        point.y >= cityViewport.y + cityViewport.w)
        return -1;
    const auto ray = frame.view.ray(point);
    int best = -1;
    float distance = std::numeric_limits<float>::max();
    const float scale = 28.08f / g.size();
    for (int i = 0; i < g.size(); ++i) {
        const auto center = plotPoint(i, g.size());
        const auto base = rotate(translate(mat4(1), center), plotAngle(i, g.size()), vec3(0, 1, 0));
        const auto box = [&](float y, vec3 half) {
            const auto d = ray.box(translate(base, vec3(0, y, 0)), half);
            if (d && *d < distance) {
                best = i;
                distance = *d;
            }
        };
        box(.08f, {scale, .10f, .85f * scale});
        if (g.city(i)) {
            const auto& deed = g.deeds[i];
            const float footprint = (deed.owner < 0 ? .48f : .89f) * scale;
            const float height = footprint * std::max(.74f, 1.f - .052f * deed.level);
            const float h = height * (1.085f + .36f * deed.level);
            box(.14f + h * .5f, {.683f * footprint, h * .5f, .491f * footprint});
            if (deed.use == Use::Factory || deed.use == Use::Landmark)
                box(.14f + h + .18f * height, {.34f * footprint, .24f * height, .30f * footprint});
        }
    }
    return best;
}
} // namespace rich
