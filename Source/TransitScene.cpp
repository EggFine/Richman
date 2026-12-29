#include "Models.hpp"
#include <algorithm>
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <cmath>

namespace rich {
using namespace glm;
namespace {
mat4 at(vec3 p, float angle = 0, float scale = 1) {
    return glm::scale(rotate(translate(mat4(1), p), angle, vec3(0, 1, 0)), vec3(scale));
}
vec3 colorFor(Ride ride) {
    switch (ride) {
    case Ride::Road: return {1, .56f, .036f};
    case Ride::Branch: return {.05f, .89f, .43f};
    case Ride::Metro: return {.04f, .65f, 1};
    case Ride::Boat: return {.99f, .24f, .11f};
    default: return {.66f, .18f, 1};
    }
}
} // namespace
be::scene::Curve connection(const Game& game, int from, int to, Ride ride) {
    const auto size = game.size();
    vec3 a = plotPoint(from, size, 5.94f), b = plotPoint(to, size, 5.94f);
    vec3 h1 = mix(a, b, .3333f), h2 = mix(a, b, .6667f);
    if (ride == Ride::Branch) {
        const float bend = game.traffic() ? game.journey.map->plan.bends[from / (size / 4)] * .32f : 0;
        const vec3 lift =
            mat3(rotate(mat4(1), plotAngle(from, size), vec3(0, 1, 0))) * vec3(0, 2.24f, -2.53f + bend);
        h1 += lift;
        h2 += lift;
    } else if (ride == Ride::Metro || ride == Ride::Express) {
        const vec3 sweep = normalize(cross(normalize(b - a), vec3(0, 1, 0)));
        h1 += sweep * 1.57f;
        h2 += sweep * .93f;
    } else if (ride == Ride::Boat) {
        a = plotPoint(from, size, 9.54f);
        b = plotPoint(to, size, 9.54f);
        const float radius = size == 64 ? 14.31f : 9.54f;
        const auto axis = [&](int node) {
            return mat3(rotate(mat4(1), plotAngle(node, size), vec3(0, 1, 0))) * vec3(0, 0, radius);
        };
        h1 = axis(from) * 1.38f + axis(to) * 1.18f;
        h2 = axis(to) * 1.37f + axis(from) * .85f;
    } else if (ride == Ride::Flight) {
        a = plotPoint(game.current().boarding, size, 8.56f);
        b = plotPoint(to, size, 8.56f);
        const vec3 arc{0, 7.4f, 0};
        h1 = mix(a, b, .28f) + arc;
        h2 = mix(a, b, .78f) + arc;
    }
    if (size == 64 && (ride == Ride::Road || ride == Ride::Branch)) {
        if (from % 16 >= 12) a.y = .176f;
        if (to % 16 >= 12) b.y = .176f;
        if (ride == Ride::Road) {
            h1 = mix(a, b, .33f);
            h2 = mix(a, b, .67f);
        }
    }
    return {a, h1, h2, b};
}

void Models::transitScene(const Game& g, const CityFrame& f) {
    const auto& network = *g.journey.map;
    const auto size = g.size();
    const bool bayBoard = size == 64;
    const float pad = bayBoard ? .826f : 28.08f / size;
    const float night = f.hour > 18 || f.hour < 6 ? 1.7f : .22f;
    const be::Surface3D finish{.42f, .34f, night, true};
    auto add = [&](std::string_view name, vec3 p, float azimuth, float scale) {
        return stage.add(harbor.part(name), at(p, azimuth, scale), 0, vec3(1), finish);
    };
    auto reset = [](be::Mesh& mesh) {
        mesh.vertices.clear();
        mesh.indices.clear();
    };
    reset(lanes);
    reset(paintedRoute);
    reset(railBed);
    // Dynamic ribbons have different world bounds after every decision.
    bounds.erase(&lanes);
    bounds.erase(&paintedRoute);
    bounds.erase(&railBed);
    const auto highlight = [&](int from, int to, Ride mode, vec3 color, float width, bool dashed) {
        const auto path = connection(g, from, to, mode);
        path.ribbon(paintedRoute, color, width, dashed ? .42f : 0, dashed ? .13f : 0, f.clock * 1.21f);
    };
    const Ride mode = g.journey.ride;
    const bool service = g.inTransit();
    const auto line = connection(g, g.position(), g.nextSpace(), mode);
    if (!f.subterranean && !f.strategic && g.hasPlan()) {
        // Runway lamps mark the island's terminals from both approach directions.
        for (int node : network.airports) {
            const auto side = plotAngle(node, size);
            const auto apron = at(plotPoint(node, size, 9.47f), side);
            stage.add(&lot, apron * scale(mat4(1), vec3(1.34f, .31f, .33f)), 0, {.085f, .166f, .201f});
            for (int k = -3; k <= 3; ++k)
                for (float z : {-.21f, .21f}) {
                    stage.add(&spark, apron * at({k * .36f, .056f, z}, 0, .032f), 0,
                              k == 3 ? vec3(.12f, 1, .43f) : vec3(1, .72f, .21f), {.7f, .1f, 1.38f});
                }
        }
    }
    if (f.subterranean) {
        stage.clear();
        const auto start = line.progress(0), end = line.progress(1);
        const float initial = std::atan2(-start.direction.z, start.direction.x),
                    final = std::atan2(-end.direction.z, end.direction.x);
        const auto under = stage.add(nullptr, mat4(1), 0, vec3(1), {}, 2u);
        auto model = [&](std::string_view name, mat4 transform, be::scene::Node parent = 0) {
            return stage.add(harbor.part(name), transform, parent ? parent : under, vec3(1), finish);
        };
        for (auto [pos, azimuth] : {std::pair{start.position, initial}, std::pair{end.position, final}}) {
            model("station", at(pos, azimuth) * at({0, 0, -.99f}));
            // Keep the foreground platform open for boarding and the door animation.
            const auto walk = at(pos, azimuth) * at({0, .046f, 1.02f});
            stage.add(&lot, walk * scale(mat4(1), vec3(2, .82f, .591f)), under, {.39f, .63f, .7f});
            for (int j = -4; j <= 4; ++j) {
                stage.add(&lot, walk * at({.43f * j, .112f, -.371f}) * scale(mat4(1), vec3(.183f, .145f, .075f)),
                          under, {1, .58f, .01f});
            }
        }
        line.ribbon(lanes, {.026f, .048f, .093f}, 6.8f);
        line.ribbon(railBed, {.27f, .56f, .7f}, .68f);
        line.ribbon(paintedRoute, {.038f, .059f, .122f}, .55f);
        for (float d = .13f; d < line.length(); d += .68f) {
            auto p = line.sample(d);
            auto base = at(p.position, std::atan2(-p.direction.z, p.direction.x));
            model("tunnelLight", base);
            model("tunnelLight", base * at({}, pi<float>()));
            for (float sign : {-1.f, 1.f}) {
                const auto block = base * at({0, -.26f, sign * 2.16f}) * scale(mat4(1), vec3(.35f, 3.3f, .59f));
                stage.add(&lot, block, under, {.081f, .218f, .316f});
            }
        }
        const float doors =
            std::max(0.f, 1 - std::min(std::abs(f.progress - .16f), std::abs(f.progress - .85f)) * 12);
        for (int car = 0; car < 2; ++car) {
            auto p = line.sample(line.length() * f.movement - car * 2.11f);
            if (car && f.movement * line.length() < 2.11f) continue;
            const float angle = std::atan2(-p.direction.z, p.direction.x);
            auto coach = model("metroCoach", at(p.position + vec3(0, .099f, 0), angle));
            for (float side : {-1.f, 1.f})
                for (float x : {-1.f, 1.f})
                    model("trainDoor", at({x * (.14f + doors * .22f), .379f, side * .421f}), coach);
        }
        // Joint poses are in the station's local space. Arm and leg swing blend
        // down as the passenger crosses the threshold.
        be::scene::Rig passenger;
        passenger.bone(-1);
        for (int i = 0; i < 4; ++i) passenger.bone(0);
        if (doors > .025f) {
            const bool boarding = f.progress < .5f;
            const auto pos = boarding ? start.position : end.position;
            const auto platform = at(pos, boarding ? initial : final);
            for (int i = 0; i < 3; ++i) {
                const float walk =
                    clamp(boarding ? (f.progress - .115f) / .145f : (f.progress - .77f) / .123f, 0.f, 1.f);
                std::array<be::scene::JointPose, 5> key{};
                key[0].translation = {i * .52f - .52f, .18f,
                                      mix(boarding ? 1.18f : .29f, boarding ? .23f : 1.18f, walk)};
                for (int j = 0; j < 4; ++j) {
                    auto& pose = key[j + 1];
                    float side = j % 2 ? 1.f : -1.f;
                    pose.translation = {side * (j < 2 ? .055f : .115f), j < 2 ? .171f : .31f, 0};
                    pose.rotation =
                        angleAxis(side * (j < 2 ? 1.f : -1.f) * .56f * std::sin(walk * 12 + i), vec3(1, 0, 0));
                }
                passenger.pose(key);
                auto suit = platform * passenger.world(0);
                stage.add(harbor.part("pilot"), suit, under, i == 1 ? vec3(1) : vec3(1.22f, .69f, .5f), finish);
                for (int j = 0; j < 4; ++j) model("limb", platform * passenger.world(j + 1));
            }
        }
        stage.add(&lanes, at({0, -.053f, 0}), under);
        stage.add(&railBed, at({0, .071f, 0}), under);
        stage.add(&paintedRoute, at({0, .076f, 0}), under);
        return;
    }
    if (bayBoard) {
        for (int d = 0; d < 4; ++d) {
            const float angle = -half_pi<float>() * d;
            auto base = at({}, angle);
            for (int j = 0; j < 4; ++j) {
                const auto spot = base * at({-6.95f + j * .99f, .175f, 5.82f});
                if (j <= g.activity(d)) {
                    constexpr Use cityUse[]{Use::Shop, Use::Factory, Use::Bank, Use::Hotel};
                    harbor.lot(stage, spot * scale(mat4(1), vec3(.558f)), cityUse[d], f.strategic ? 0 : j + 1, 1,
                               night * .58f);
                } else
                    stage.add(harbor.part(d == 3 ? "palm" : "maple"), spot * scale(mat4(1), vec3(.756f)));
            }
            for (int j = 0; j < 3; ++j) {
                auto position = base * at({6.64f + j * .516f, .18f, 6.55f - j * .519f}, .9f, .61f);
                stage.add(harbor.part(j == 1 ? "bench" : "planter"), position);
            }
        }
    }
    for (int node = 0; node < size; ++node) {
        const int branch = g.on(Module::Branches) ? network.branch(node) : -1;
        const auto angle = plotAngle(node, size);
        if (branch >= 0) {
            auto curve = connection(g, node, branch, Ride::Branch);
            curve.ribbon(lanes, {.093f, .164f, .243f}, .725f);
            curve.ribbon(railBed, g.works(node) ? vec3(.85f, .13f, .09f) : vec3(.94f, .82f, .44f), .045f, .22f,
                         .16f);
            if (!f.strategic) {
                for (int j = 1; j < 12; ++j) {
                    const auto edge = curve.progress(j / 12.f);
                    const auto side = normalize(cross(edge.direction, vec3(0, 1, 0)));
                    for (float sign : {-1.f, 1.f})
                        add("lantern", edge.position + vec3(0, .067f, 0) + side * .36f * sign, angle, .235f);
                }
                add("junction", plotPoint(node, size, 5.52f), angle, .82f);
                for (float u : {.24f, .74f}) {
                    auto v = curve.progress(u).position;
                    stage.add(&lot,
                              at({v.x, .13f, v.z}) *
                                  scale(mat4(1), vec3(.142f, std::max(.1f, (v.y - .08f) / .132f), .16f)),
                              0, vec3(.47f, .58f, .62f));
                }
            }
        }
        if (bayBoard && (node % 16 >= 12 || (node % 16 == 4 && !g.on(Module::Branches)))) {
            const auto path = connection(g, node, g.forward(node), Ride::Road);
            path.ribbon(lanes, {.109f, .195f, .273f}, .729f);
            path.ribbon(railBed, {1, .942f, .73f}, .04f, .23f, .15f);
        }
        const Hub hub = network.hubs[node];
        if (hub == Hub::None || hub == Hub::Exchange) continue;
        const auto name = hub == Hub::Metro     ? "metroGate"
                          : hub == Hub::Airport ? "terminal"
                          : hub == Hub::Port    ? "dock"
                                                : "depot";
        const auto pos = plotPoint(node, size, 8.97f);
        if (!f.strategic) {
            stage.add(&lot, at(pos - vec3(0, .105f, 0), angle, pad), 0, vec3(.48f, .77f, .86f));
            add(name, pos + vec3(0, .018f, 0), angle, .86f * pad);
            if (hub == Hub::Port) add("crane", pos + vec3(0, .06f, 0), angle, .53f);
        }
        if (g.on(Module::Transport) && f.strategic && hub == Hub::Metro)
            highlight(node, network.link(node, Ride::Metro), Ride::Metro, {.056f, .64f, .91f}, .078f, true);
    }
    if (!lanes.indices.empty()) stage.add(&lanes, at({0, .041f, 0}));
    if (!railBed.indices.empty()) stage.add(&railBed, at({0, .054f, 0}));
    if (g.phase == Phase::Junction || g.phase == Phase::Rolled || g.phase == Phase::Walking) {
        const auto choices = g.options();
        for (int k = 0; k < int(choices.size()); ++k) {
            const auto& option = choices[k];
            if (g.phase != Phase::Junction && option.ride != mode) continue;
            int here = g.position();
            for (size_t step = 0; step < option.path.size(); ++step) {
                const auto next = option.path[step];
                highlight(here, next, step == 0 ? option.ride : Ride::Road, colorFor(option.ride),
                          k == f.preview ? .229f : .162f, k == f.preview);
                here = next;
            }
        }
    }
    if (!paintedRoute.indices.empty())
        stage.add(&paintedRoute,
                  at({0,
                      f.strategic ? 2.26f
                      : bayBoard  ? .26f
                                  : .09f,
                      0}),
                  0, vec3(1), {.54f, .15f, .27f});
    if (!service) return;
    const auto pose = line.progress(f.movement);
    const float direction = std::atan2(-pose.direction.z, pose.direction.x);
    if (mode == Ride::Boat) {
        const float wake = std::sin(f.progress * pi<float>());
        const auto hullMirror = be::scene::groundShadow(at(pose.position + vec3(0, .074f, 0), direction, 1.13f),
                                                        {.33f, 1, -.45f}, .018f);
        stage.add(harbor.part("liner"), hullMirror, 0, {.13f, .49f, .62f}, {.96f, .01f});
        for (int j = 0; j < 4; ++j) {
            float d = line.length() * f.movement - j * .91f;
            if (d < 0 || wake < .12f) continue;
            auto p = line.sample(d);
            stage.add(harbor.part("ripple"), at(p.position + vec3(0, .027f, 0), direction, 1.32f));
        }
        add("liner", pose.position + vec3(0, .075f + .043f * std::sin(f.clock * 6), 0), direction, 1.13f);
        for (float side : {-1.f, 1.f})
            for (int j = 1; j <= 7; ++j)
                stage.add(&foam,
                          at(pose.position, direction) * at({-.62f - .29f * j, 0, side * (.29f + .087f * j)},
                                                            side * .34f, .48f - j * .048f));
    } else if (mode == Ride::Flight) {
        const auto plane = at(pose.position + vec3(0, .52f, 0), direction, 1.17f) *
                           rotate(mat4(1), std::asin(clamp(pose.direction.y, -1.f, 1.f)), vec3(0, 0, 1));
        const auto fuselage = stage.add(harbor.part("jet"), plane, 0, vec3(1), finish);
        const float extension = 1 - glm::smoothstep(.03f, .26f, std::min(f.movement, 1 - f.movement));
        if (extension > .015f)
            for (float side : {-1.f, 1.f})
                for (float x : {-.4f, .83f}) {
                    const auto gear = at({x, -.16f - .224f * extension, side * (x < 0 ? .277f : .088f)}, 0, .37f);
                    stage.add(harbor.part("wheel"), gear, fuselage);
                }
        for (int j = 1; j <= 9; ++j)
            for (float sign : {-1.f, 1.f}) {
                float distance = line.length() * f.movement - j * .49f;
                if (distance < 0 || f.progress < .26f || f.progress > .77f) continue;
                const auto cloud = line.sample(distance);
                const vec3 offset = normalize(cross(cloud.direction, vec3(0, 1, 0))) * 1.91f * sign;
                stage.add(&spark,
                          at(cloud.position + offset + vec3(0, .44f, 0), direction) *
                              scale(mat4(1), vec3(.29f, .033f, .052f)),
                          0, vec3(.875f, .963f, 1));
            }
        for (float x : {-1.f, 1.f}) {
            const auto cloud = pose.position + vec3(x * (3.6f + std::sin(f.clock)), .07f, -1.2f);
            for (int i = 0; i < 3; ++i)
                stage.add(&spark,
                          at(cloud + vec3(i * .67f, 0, 0)) * scale(mat4(1), {.86f, .32f + .14f * (i % 2), .46f}));
        }
    } else
        add("metroCoach", pose.position + vec3(0, .12f, 0), direction, .78f);
}
} // namespace rich
