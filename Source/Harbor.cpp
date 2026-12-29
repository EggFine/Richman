#include "Harbor.hpp"
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace rich {
namespace {
using namespace glm;
mat4 stretch(vec3 v) {
    return scale(mat4(1), v);
}
mat4 at(vec3 v) {
    return translate(mat4(1), v);
}
mat4 pitch(float a) {
    return rotate(mat4(1), a, vec3(1, 0, 0));
}
mat4 yaw(float a) {
    return rotate(mat4(1), a, vec3(0, 1, 0));
}
mat4 roll(float a) {
    return rotate(mat4(1), a, vec3(0, 0, 1));
}
be::Surface3D finish(float emission = 0) {
    return {.45f, .37f, emission, true};
}
} // namespace
void Harbor::prepare() {
    for (const auto& [name, mesh] : *parts) {
        if (!name.ends_with("Entry") && !name.ends_with("Floor")) continue;
        auto& dusk = nightParts[name];
        dusk = mesh;
        for (auto& vertex : dusk.vertices) {
            if (vertex.uv1.y < .5f) continue;
            const auto& point = vertex.position;
            vertex.color =
                point.x > .1f && point.z < 0 ? vec4(.053f, .22f, .39f, 1) : vec4(.97f, .476f, .106f, 1);
        }
    }
    for (const auto* library : {parts.get(), static_cast<const be::ModelParts*>(&nightParts)}) {
        for (const auto& [name, mesh] : *library)
            if (!name.starts_with("distant_")) {
                const auto& reduced = library->at("distant_" + name);
                distant.emplace(&mesh, &reduced);
            }
    }
}
void Harbor::paint(be::Renderer2D& canvas, const std::string& name, Use use, int level, float turn,
                   int size) const {
    be::scene::Stage preview;
    const float center = .56f + .18f * level;
    lot(preview, pitch(.34f) * yaw(turn) * at({0, -center, 0}), use, level, 1, 0);
    be::Layer3D layer{preview.models(true)};
    layer.preferGpu = true;
    layer.antialias = true;
    layer.eye = {0, 0, 9};
    const float h = std::max(1.04f, center + .33f +
                                        (use == Use::Landmark  ? .55f
                                         : use == Use::Factory ? .31f
                                                               : 0));
    layer.viewProjection = orthoRH_ZO(-h, h, -h, h, .1f, 20.f) * lookAtRH(layer.eye, vec3(0), vec3(0, 1, 0));
    layer.toLight = {-.54f, .84f, .73f};
    layer.ambient = {.46f, .51f, .58f};
    canvas.render3D(name, {size, size}, layer);
}
const be::Mesh* Harbor::part(std::string_view name) const {
    auto it = parts->find(name);
    if (it == parts->end()) throw std::runtime_error("Missing Harbor part " + std::string(name));
    return &it->second;
}
void Harbor::driver(be::scene::Stage& stage, int id, vec3 position, float angle, float size, float travel,
                    float clock, float turn, float look, bool braking, bool moving) const {
    const std::string suffix = std::to_string(id);
    const auto root = stage.add(nullptr, at(position) * yaw(angle) * stretch(vec3(size)));
    const float spring = moving ? .017f * std::sin(travel * 7) : 0;
    const auto body =
        stage.add(part("kart" + suffix), at({0, spring, 0}) * pitch(.042f * turn) * roll(braking ? -.034f : 0),
                  root, vec3(1), finish(.67f));
    stage.add(part("brake"), mat4(1), body, vec3(1), finish(braking ? 3.f : .08f));
    for (float x : {-1.f, 1.f})
        for (float z : {-1.f, 1.f}) {
            const auto wheel = at({x * .613f, .258f, z * .568f}) * yaw(x > 0 ? .28f * turn : 0) *
                               roll(-travel / (size * .265f)) * yaw(z < 0 ? pi<float>() : 0);
            stage.add(part("wheel"), wheel, root, vec3(1), finish());
        }
    const float nod = .034f * std::sin(clock * 3 + id);
    const auto head = stage.add(part("head" + suffix), at({-.237f, 1.227f, 0}) * yaw(look) * roll(.27f + nod),
                                body, vec3(1), finish(.22f));
    const float blink = std::abs(std::remainder(clock + .761f * id, 3.25f));
    const float opening = .085f + .915f * glm::smoothstep(0.f, .106f, blink);
    stage.add(part("eyes" + suffix), at({0, id == 2 ? .29f : .018f, 0}) * stretch({1, opening, 1}), head, vec3(1),
              finish(.67f));
    stage.add(part("shade"), stretch({2.08f, 1, 1.32f}), root, vec3(.68f), finish());
}
void Harbor::lot(be::scene::Stage& stage, mat4 transform, Use use, int level, float construction, float night,
                 vec3 tint, bool upgrade) const {
    const auto root = stage.add(part("courtyard"), transform, 0, tint, finish());
    constexpr const char* names[]{"house", "shop", "hotel", "bank", "factory", "spire"};
    const std::string type = names[int(use)];
    const auto model = [&](std::string_view suffix) {
        auto key = type + std::string(suffix);
        if (night > .52f)
            if (auto it = nightParts.find(key); it != nightParts.end()) return &it->second;
        return part(key);
    };
    const float t = construction;
    auto piece = [&](std::string_view name, float y, float start) {
        if (t < start) return;
        const float q = std::clamp((t - start) / .31f, 0.f, 1.f), h = (1 - q) * (1 - q);
        stage.add(model(name), at({0, y + .57f * h, 0}) * roll(h * .047f), root, tint, finish(1.8f * night));
    };
    if (upgrade) {
        stage.add(model("Entry"), at({0, .09f, 0}), root, tint, finish(1.8f * night));
        for (int j = 0; j < level - 1; ++j)
            stage.add(model("Floor"), at({0, .66f + j * .36f, 0}), root, tint, finish(1.8f * night));
        if (level) piece("Floor", .66f + (level - 1) * .36f, .12f);
    } else {
        piece("Entry", .09f, 0);
        for (int j = 0; j < level; ++j) piece("Floor", .66f + j * .36f, .19f + .38f * j / std::max(1, level));
    }
    piece("Roof", .66f + level * .36f, .62f);
}
void Harbor::waterfront(be::scene::Stage& stage, float clock, float night, int route, bool close) const {
    for (int j = 0; j < 4; ++j) {
        const auto base = yaw(j * half_pi<float>());
        for (int k = -5; k <= 5; ++k) stage.add(part("paving"), base * at({k * .90f, 0, 5.13f}));
        for (float x : {-2.32f, 1.76f}) stage.add(part("drain"), base * at({x, .025f, 5.54f}));
        for (float x : {-3.452f, 3.452f}) stage.add(part("zebra"), base * at({x, .025f, 5.93f}));
        for (float x : {-4.96f, -2.68f, 0.f, 2.68f, 4.96f})
            stage.add(part("lantern"), base * at({x, .197f, 5.26f}), 0, vec3(1), finish(2.8f * night + .18f));
    }
    for (float sign : {-1.f, 1.f}) {
        for (int i = -5; i <= 5; ++i)
            if (i != -3 && i != 3 && i != -4 && i != 4)
                stage.add(part("embankment"), at({i * .962f, 0, (route == 3 ? 1.91f : 1.315f) * sign}) *
                                                  yaw(sign < 0 ? 0 : pi<float>()));
        stage.add(part("bridge"), at({3.45f * sign, 0, 0}) * stretch({1, 1, route == 3 ? 1.35f : 1.f}), 0,
                  vec3(1), finish());
        for (int k = 0; k < 8; ++k) {
            const float phase = clock * .56f + 1.46f * k;
            stage.add(part("ripple"), at({k * 1.214f - 4.38f + .17f * std::sin(phase), .221f,
                                          sign * (.56f + .18f * std::cos(phase))}) *
                                          stretch({.73f + .38f * std::cos(phase), 1, 1}));
        }
    }
    for (float sideSign : {-1.f, 1.f}) {
        for (float x : {-3.02f, -1.15f, 1.19f, 3.07f}) {
            stage.add(part("planter"), at({x, .17f, sideSign * 4.21f}));
        }
        for (float x : {-1.16f, 1.26f})
            stage.add(part("bench"), at({x, .168f, 1.754f * sideSign}) * yaw(sideSign > 0 ? pi<float>() : 0));
    }
    for (int i = 0; i < 20; ++i) {
        const float x = (i % 5 - 2) * 2.08f, z = (i / 10 ? 1.f : -1.f) * (i % 10 < 5 ? 1.88f : 4.46f);
        const float h = .72f + .127f * (i % 4);
        const auto tracked = at({x, .16f, z});
        const auto* plant = part(route == 2 && i % 3 ? "palm" : ((i + route) % 5 == 1 ? "maple" : "linden"));
        stage.add(plant, tracked * roll(.038f * std::sin(clock * 1.8f + i)) * yaw(1.461f * i) * stretch(vec3(h)),
                  0, vec3(1), finish());
    }
    constexpr std::array<vec3, 4> walk{
        {{5.04f, .178f, 5.04f}, {-5.04f, .178f, 5.04f}, {-5.04f, .178f, -5.04f}, {5.04f, .178f, -5.04f}}};
    for (int k = 0; k < 16; ++k) {
        const float step = (k % 2 ? -1.f : 1.f);
        const auto p = be::scene::along(walk, k * 2.54f + step * clock * (.49f + .063f * (k % 3)));
        const float walkAngle = atan2(p.direction.x * step, p.direction.z * step);
        const float swing = .61f * std::sin(clock * 8 + k);
        auto placement = at(p.position + vec3(0, std::abs(swing) * .026f, 0)) * yaw(walkAngle) *
                         stretch(vec3(close ? .99f : .92f));
        const auto person = stage.add(part("walker" + std::to_string(k % 4)), placement);
        for (float sign : {1.f, -1.f}) {
            stage.add(part("boot"), at({.049f * sign, .17f, 0}) * pitch(sign * swing), person);
            stage.add(part("sleeve"), at({.119f * sign, .349f, 0}) * pitch(-sign * swing), person);
        }
    }
}
} // namespace rich
