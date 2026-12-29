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
    if (count == 64) {
        const int local = id % 16;
        float z = radius * 1.5f;
        float x = (1.f - 2.f * local / 12.f) * z;
        if (local >= 12) {
            z = radius < 6.5f ? 7.16f : radius > 8.3f ? 6.55f : 5.99f;
            x = 4.92f - (local - 12) * 1.78f;
        }
        switch (id / 16) {
        case 0: return {x, 0, z};
        case 1: return {-z, 0, x};
        case 2: return {-x, 0, -z};
        default: return {z, 0, -x};
        }
    }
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
    strategy = false;
    magnification = 1;
    selected = -1;
    frame.hour = 10;
    frame.view = rig.view(cityViewport);
}
void CityDirector::zoom(float multiplier) {
    if (follow || strategy)
        magnification = std::clamp(magnification * multiplier, .68f, 2.25f);
    else
        rig.goal.halfHeight = std::clamp(rig.goal.halfHeight / multiplier, 2.4f, 24.f);
}
void CityDirector::pan(vec2 pixels) {
    if (follow || strategy) rig.goal = rig.current;
    strategy = false;
    follow = false;
    selected = -1;
    rig.pan(pixels, cityViewport.w);
    rig.goal.target = clamp(rig.goal.target, vec3(-13, -1, -13), vec3(13, 2, 13));
}
void CityDirector::update(const Game& g, float seconds, float clock, float progress, float movement,
                          float handoff, int building, float rise, bool paused) {
    if (selected >= g.size()) selected = -1;
    auto& f = frame;
    const int here = g.position(), next = g.nextSpace();
    const bool moving = g.phase == Phase::Walking || g.phase == Phase::Flying;
    const bool rolling = g.phase == Phase::Rolling || g.phase == Phase::Rolled;
    const bool bought = building >= 0 && building < g.size() && rise < 1;
    f.conditions = weather;
    f.clock = clock;
    f.progress = progress;
    f.turnTime = handoff;
    f.movement = moving ? movement : 0;
    const auto line = connection(g, here, next, g.journey.ride);
    if (g.inTransit()) {
        // Hold both thresholds for the door and embarkation cues.
        f.movement = glm::smoothstep(.215f, .795f, progress);
    }
    const auto pose = line.progress(f.movement);
    f.driver = pose.position;
    f.heading = std::atan2(-pose.direction.z, pose.direction.x);
    const bool subway = g.journey.ride == Ride::Metro || g.journey.ride == Ride::Express;
    f.subterranean = moving && subway && progress > .11f && progress < .91f && follow;
    const bool choosing = g.phase == Phase::Junction || g.phase == Phase::Dock;
    f.strategic = strategy || choosing;
    f.building = bought ? building : -1;
    f.construction = bought ? rise : 1;
    f.paused = paused;
    f.focus = selected >= 0 ? selected : bought ? building : here;
    f.overview = follow && g.phase == Phase::Ready && handoff > 1.72f && !g.current().bot && !bought;
    if (f.strategic) {
        rig.goal = {vec3(0, 0, 2.22f), 0, 1.54f, 16.f / (choosing ? 1.f : magnification)};
    } else if (follow) {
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
    if (g.inTransit() && follow) {
        const float middle = std::sin(progress * pi<float>());
        const float distance = g.journey.ride == Ride::Flight ? 4.77f + middle * 4.88f
                               : g.journey.ride == Ride::Boat ? 4.17f
                                                              : 3.52f;
        rig.goal.target = f.driver + vec3(0, .38f, 0);
        rig.goal.elevation = f.subterranean                   ? .485f
                             : g.journey.ride == Ride::Flight ? .52f + middle * .17f
                                                              : .65f;
        if (g.journey.ride == Ride::Flight) rig.goal.yaw = -.8f + .54f * progress;
        rig.goal.halfHeight = distance;
    }
    if (f.strategic) f.overview = true;
    if (g.size() == 64 && (f.strategic || (follow && (f.overview || g.phase == Phase::Over)))) {
        rig.goal.halfHeight *= 1.48f;
        rig.goal.target *= 1.5f;
    }
    const auto old = rig.current;
    rig.update(seconds, g.inTransit() ? 15.f : moving ? 10.5f : 5.3f);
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
    if (point.x < cityViewport.x || point.y < cityViewport.y ||
        point.x >= cityViewport.x + (frame.wide ? 1000.f : cityViewport.z) ||
        point.y >= cityViewport.y + cityViewport.w)
        return -1;
    const auto ray = frame.view.ray(point);
    int best = -1;
    float distance = std::numeric_limits<float>::max();
    const float scale = g.size() == 64 ? .826f : 28.08f / g.size();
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
