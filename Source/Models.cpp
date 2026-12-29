#include "Models.hpp"
#include "Assets/ModelAssets.hpp"
#include "Renderer/Daylight.hpp"
#include "Platform/Paths.hpp"

#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace rich {
namespace {
using glm::mat3;
using glm::mat4;
using glm::vec3;
constexpr float pi = glm::pi<float>(), tau = 2 * pi;
constexpr unsigned cream = 0xfff4d2, black = 0x182037, milk = 0xfffdf4, gold = 0xffb823;
constexpr unsigned colors[] = {0x1478fc, 0xe62b3b, 0x00b688, 0x944bea, 0xff7514, 0x00adc9, 0xff5697, 0x96562f};
vec3 pigment(unsigned c) {
    const vec3 s{float(c >> 16) / 255, float((c >> 8) & 255) / 255, float(c & 255) / 255};
    return s * s;
}
mat4 rx(float angle) {
    return glm::rotate(mat4(1), angle, vec3(1, 0, 0));
}
mat4 ry(float angle) {
    return glm::rotate(mat4(1), angle, vec3(0, 1, 0));
}
mat4 rz(float angle) {
    return glm::rotate(mat4(1), angle, vec3(0, 0, 1));
}

struct Sculpt {
    be::Mesh mesh;
    void point(vec3 p, vec3 n, unsigned c, float ao = 1) {
        mesh.vertices.push_back({p, n, glm::vec4(pigment(c) * ao, 1)});
    }
    template <class F> void grid(int cols, int rows, F vertex, bool hollow = false) {
        const auto base = uint32_t(mesh.vertices.size());
        for (int j = 0; j <= rows; ++j)
            for (int i = 0; i <= cols; ++i) {
                vertex(i, j);
                if (hollow && (i == cols / 2 - 1 || i == cols / 2) && (j == rows / 2 - 1 || j == rows / 2))
                    continue;
                if (i < cols && j < rows) {
                    const auto a = base + j * (cols + 1) + i, b = a + cols + 1;
                    mesh.indices.insert(mesh.indices.end(), {a, a + 1, b, b, b + 1, a + 1});
                }
            }
    }
    void ball(vec3 center, vec3 radius, unsigned color, float tilt = 0, int slices = 20) {
        const auto rotate = mat3(rz(tilt));
        grid(slices, slices / 2, [&](int i, int j) {
            const float u = tau * i / slices, v = pi * (float(j) / (slices / 2) - .5f);
            const vec3 p{std::cos(u) * std::cos(v), std::sin(v), std::sin(u) * std::cos(v)};
            point(center + rotate * (p * radius), rotate * glm::normalize(p / radius), color, .84f + .16f * p.y);
        });
    }
    void block(vec3 center, vec3 half, unsigned color, float bevel = .04f, mat3 rot = mat3(1), int steps = 2,
               bool hollow = false) {
        const float b = std::min({bevel, half.x, half.y, half.z}) * .96f;
        const auto inner = half - vec3(b);
        const int last = 2 * steps + 2;
        auto dimension = [&](int i, float size) {
            if (i == steps + 1) return 0.f;
            return i <= steps ? -size + b * i / steps : size - b * (last - i) / steps;
        };
        for (int axis = 0; axis < 3; ++axis)
            for (int sign : {-1, 1}) {
                const int u = (axis + 1) % 3, v = (axis + 2) % 3;
                grid(
                    last, last,
                    [&](int i, int j) {
                        vec3 p{};
                        p[axis] = sign * half[axis];
                        p[u] = dimension(i, half[u]);
                        p[v] = dimension(j, half[v]);
                        auto core = glm::clamp(p, -inner, inner);
                        auto n = glm::normalize(p - core);
                        const auto w = rot * (core + b * n);
                        point(center + w, rot * n, color, .92f + .08f * p.y / half.y);
                    },
                    hollow);
            }
    }
    void drum(vec3 center, float radius, float height, unsigned c, mat3 rotation = mat3(1), int slices = 36) {
        const float a = std::min(height * .32f, radius * .1f), h = height * .5f;
        const float r[]{0, radius - a, radius - .3f * a, radius, radius, radius - .3f * a, radius - a, 0};
        const float y[]{-h, -h, -h + .3f * a, -h + a, h - a, h - .3f * a, h, h};
        const float slope[]{-pi / 2, -pi / 2, -pi / 4, 0, 0, pi / 4, pi / 2, pi / 2};
        grid(slices, 7, [&](int i, int j) {
            const float t = tau * i / slices;
            const vec3 side{std::sin(t), 0, std::cos(t)}, up{0, 1, 0};
            point(center + rotation * (r[j] * side + y[j] * up),
                  rotation * (std::cos(slope[j]) * side + std::sin(slope[j]) * up), c, .91f + .09f * y[j] / h);
        });
    }
    void star(vec3 center, float radius, unsigned color) {
        const uint32_t base = uint32_t(mesh.vertices.size());
        point(center + vec3(0, 0, radius * .27f), {0, 0, 1}, color);
        for (uint32_t i = 0; i < 10; i++) {
            vec3 n{std::sin(i * pi / 5), std::cos(i * pi / 5), 0};
            point(center + n * radius * (i % 2 ? .48f : 1.f), glm::normalize(n + vec3(0, 0, 1.8f)), color);
            mesh.indices.insert(mesh.indices.end(), {base, base + i + 1, base + (i + 1) % 10 + 1});
        }
    }
};

mat4 side(int n) {
    switch (n) {
    case 2: return rx(pi / 2);
    case 3: return ry(pi / 2);
    case 4: return ry(-pi / 2);
    case 5: return rx(-pi / 2);
    case 6: return ry(pi);
    default: return mat4(1);
    }
}

be::Mesh diceMesh() {
    Sculpt s;
    constexpr float bevel = .32f, inner = 1 - bevel * .96f;
    s.block({}, vec3(1), 0xfffafa, bevel, mat3(1), 6, true);
    // A square annulus on each tile of the face leads into a shallow round well.
    for (int n = 1; n <= 6; ++n) {
        const auto rot = mat3(side(n));
        const int span = n == 1 ? 0 : 1;
        const float half = inner / (2 * span + 1);
        for (int y = -span; y <= span; ++y)
            for (int x = -span; x <= span; ++x) {
                const bool pip = (!x && !y && (n % 2)) || (x * y < 0 && n >= 2) || (x * y > 0 && n >= 4) ||
                                 (n == 6 && x && !y);
                const vec3 p{x * 2 * half, y * 2 * half, 1.f};
                if (!pip) {
                    s.grid(1, 1, [&](int i, int j) {
                        s.point(rot * (p + vec3((2 * i - 1) * half, (2 * j - 1) * half, 0)), rot * vec3(0, 0, 1),
                                0xfffafa);
                    });
                    continue;
                }
                const float radius = n == 1 ? .303f : .165f;
                const unsigned tone = n == 1 || n == 4 ? 0xe32238 : 0x112143;
                s.grid(32, 5, [&](int i, int j) {
                    const float a = i * tau / 32;
                    const vec3 out{std::cos(a), std::sin(a), 0};
                    const float radii[]{half / std::max(std::abs(out.x), std::abs(out.y)),
                                        radius + .023f,
                                        radius,
                                        radius * .89f,
                                        radius * .70f,
                                        0};
                    const float z[]{0, 0, -.014f, -.047f, -.062f, -.077f};
                    const float slope[]{0, 0, .84f, .66f, .31f, 0};
                    s.point(rot * (p + out * radii[j] + vec3(0, 0, z[j])),
                            rot * glm::normalize(vec3(0, 0, 1) - slope[j] * out),
                            j <= 1   ? 0xfffafa
                            : j == 2 ? 0x83879a
                                     : tone,
                            j == 3 ? .59f : 1);
                });
            }
    }
    return std::move(s.mesh);
}

be::Mesh pawn(int id) {
    Sculpt s;
    constexpr unsigned fur[]{0xffa139, 0x38384a, 0x74db48, 0xf5dcff, 0xff9725, 0xfffbef, 0xff9fba, 0xc47547};
    const unsigned skin = fur[id], team = colors[id];
    s.drum({0, -.88f, 0}, .82f, .22f, team);
    s.drum({0, -.79f, 0}, .78f, .069f, gold);
    s.drum({0, -.74f, 0}, .73f, .095f, team);
    s.ball({0, -.48f, 0}, {.48f, .43f, .42f}, skin);
    s.ball({0, -.48f, .25f}, {.36f, .33f, .22f}, cream);
    for (float sign : {-1.f, 1.f}) {
        s.ball({sign * .34f, -.59f, .36f}, {.19f, .15f, .23f}, cream);
        s.ball({sign * .46f, -.36f, .20f}, {.16f, .27f, .18f}, skin, sign * .55f);
        const bool longEar = id == 3, round = id >= 4;
        const auto radius = longEar ? vec3(.2f, .53f, .16f)
                            : round ? vec3(.26f, .26f, .15f)
                                    : vec3(.248f, .425f, .2f);
        const vec3 ear{sign * (longEar ? .39f : .55f), longEar ? .77f : .562f, -.08f};
        if (id != 2) {
            s.ball(ear, radius, id == 5 ? black : skin, -sign * .48f);
            s.ball(ear + vec3(0, .013f, .043f), radius * .74f, 0xff8f89, -sign * .48f);
        }
    }
    s.ball({0, .181f, 0}, {.85f, .676f, .68f}, skin, 0, 32);
    s.ball({0, -.044f, .36f}, {.737f, .38f, .36f}, id == 6 ? 0xff7994 : cream);
    const float eyeY = id == 2 ? .62f : .245f;
    for (float sign : {-1.f, 1.f}) {
        if (id == 2) s.ball({sign * .367f, .662f, .274f}, {.26f, .27f, .29f}, skin);
        if (id == 5) s.ball({sign * .336f, .23f, .574f}, {.229f, .256f, .097f}, black, sign * .4f);
        const vec3 eye{sign * .343f, eyeY, id == 2 ? .523f : .634f};
        if (id == 2 || id == 5) s.ball(eye, {.149f, .159f, .09f}, milk);
        const vec3 lens = eye + vec3(0, 0, .057f);
        s.ball(lens, {.121f, .151f, .082f}, 0x160f21);
        s.ball(lens + vec3(-.029f, .048f, .075f), vec3(.043f), milk, 0, 12);
        s.ball(lens + vec3(.05f, -.034f, .067f), vec3(.022f), milk, 0, 10);
        if (id == 0 || id == 1)
            s.ball({sign * .345f, .47f, .55f}, {.113f, .052f, .044f}, id == 0 ? cream : 0x201627, sign * .23f);
        s.ball({sign * .549f, .034f, .614f}, {.109f, .048f, .034f}, 0xff8682, 0, 16);
        if (id == 4)
            for (int k = 0; k < 2; ++k)
                s.ball({sign * .647f, .33f + k * .16f, .376f}, {.128f, .046f, .079f}, 0x733826, sign * .33f);
    }
    s.ball({0, -.104f, .706f}, {.153f, .129f, .042f}, 0x572238);
    s.ball({0, -.148f, .74f}, {.103f, .074f, .027f}, 0xff6478);
    for (float sign : {-1.f, 1.f}) {
        s.ball({sign * .092f, .008f, .693f}, {.152f, .126f, .105f}, cream);
        if (id == 6) s.ball({sign * .076f, .067f, .849f}, vec3(.035f), 0x9d425d);
        s.ball({sign * .128f, -.314f, .574f}, {.163f, .115f, .11f}, team, sign * .22f);
    }
    if (id != 2)
        s.ball({0, .084f, .783f}, {id == 6 ? .19f : .101f, .071f, .071f},
               id == 6   ? 0xfe8098
               : id == 3 ? 0xd9668c
                         : black);
    s.ball({0, -.322f, .661f}, vec3(.084f), gold);
    if (id == 0 || id == 4) {
        s.ball({0, .767f, .047f}, {.59f, .304f, .56f}, team);
        s.ball({0, .702f, .432f}, {.621f, .065f, .475f}, team);
        s.star({0, .868f, .618f}, .138f, gold);
        s.ball({0, 1.06f, .024f}, vec3(.077f), gold);
    } else if (id == 1) {
        s.drum({0, .781f, 0}, .53f, .11f, team);
        s.drum({0, .969f, 0}, .344f, .405f, 0xb00c33);
        s.drum({0, .891f, 0}, .353f, .083f, gold);
        s.drum({0, 1.146f, 0}, .373f, .12f, team);
    } else if (id == 7 || id == 2)
        s.star({0, .784f, .40f}, .15f, gold);
    return std::move(s.mesh);
}
be::Mesh island() {
    Sculpt s;
    s.ball({0, -.55f, 0}, {1.65f, .25f, .93f}, 0xf5a942);
    s.ball({0, -.47f, .04f}, {1.60f, .26f, .87f}, 0xffdf88);
    for (int i = 0; i < 2; ++i) {
        const float h = i ? .65f : 1.16f;
        const vec3 origin{i ? .33f : -.65f, -.31f, -.08f};
        for (int j = 0; j < 6; ++j) {
            auto c = origin + vec3(-.22f * j / 6, h * j / 6, 0);
            s.drum(c, .088f, .23f, i ? 0xbb5e1d : 0xa75620, mat3(rz(.22f)), 12);
        }
        const vec3 tip = origin + vec3(-.22f, h, 0);
        for (int j = 0; j < 7; ++j) {
            const float a = j * tau / 7;
            const vec3 off{.36f * std::cos(a), .10f * std::sin(a * 3), .36f * std::sin(a)};
            const auto from = s.mesh.vertices.size();
            s.ball({.32f, 0, 0}, {.464f, .101f, .174f}, j % 2 ? 0x0caa5c : 0x66d42d, -.19f, 14);
            const mat3 rot(ry(-a));
            for (size_t k = from; k < s.mesh.vertices.size(); ++k) {
                auto& v = s.mesh.vertices[k];
                v.position = tip + vec3(0, off.y, 0) + rot * v.position * (i ? .68f : 1.f);
                v.normal = rot * v.normal;
            }
        }
        s.ball(tip - vec3(0, .10f, -.09f), vec3(.112f), 0x904423);
    }
    s.drum({-.18f, -.103f, .463f}, .021f, .61f, cream);
    for (int j = 0; j < 10; ++j) {
        s.grid(4, 2, [&](int u, int v) {
            const float a = tau * (j + u / 4.f) / 10, radius = .169f * v;
            const vec3 d{std::sin(a), 0, std::cos(a)};
            s.point(vec3(-.18f, .254f - v * .07f, .463f) + d * radius, glm::normalize(vec3(0, 1, 0) + d * .5f),
                    j % 2 ? milk : 0xff4939);
        });
    }
    s.block({.036f, -.236f, .608f}, {.21f, .02f, .121f}, 0xff694a, .012f, mat3(ry(.37f)));
    for (int j = 0; j < 5; j++)
        s.ball({.62f + .097f * j, -.275f, .35f - .12f * j}, vec3(.212f), j % 2 ? 0x32b273 : 0x68c941);
    return std::move(s.mesh);
}

be::Mesh schooner() {
    Sculpt s;
    s.ball({0, -.48f, 0}, {.97f, .32f, .48f}, 0xd83836);
    s.block({0, -.295f, 0}, {.92f, .086f, .453f}, milk, .084f);
    s.block({0, .334f, 0}, {.03f, .73f, .03f}, 0x9b5c22);
    for (int sign : {-1, 1}) {
        s.grid(9, 8, [&](int i, int j) {
            const float u = i / 9.f, v = j / 8.f;
            s.point({sign * (.05f + .755f * (1 - v) * u), -.122f + v * (sign == 1 ? 1.f : 1.16f),
                     .31f * (1 - v) * std::sin(pi * u)},
                    {0, .24f, 1}, sign < 0 ? milk : gold);
        });
    }
    s.block({.175f, 1.014f, 0}, {.17f, .08f, .045f}, 0xf73e39);
    return std::move(s.mesh);
}

be::Mesh bulletTrain() {
    Sculpt s;
    s.block({-.17f, -.03f, 0}, {.916f, .305f, .424f}, milk, .155f);
    s.ball({.69f, -.08f, 0}, {.591f, .242f, .4f}, milk, -.13f);
    s.ball({.759f, .073f, 0}, {.31f, .16f, .371f}, 0x245887, -.33f);
    for (int i = 0; i < 5; ++i) s.block({-.864f + i * .278f, .063f, .412f}, {.11f, .095f, .035f}, 0x184468, .03f);
    s.block({-.09f, -.162f, .418f}, {.963f, .037f, .02f}, 0x187be1);
    for (int i : {-1, 1}) s.ball({i * .652f, -.323f, 0}, {.230f, .105f, .37f}, black);
    return std::move(s.mesh);
}

be::Mesh orb() {
    Sculpt s;
    s.drum({0, -.70f, 0}, .663f, .16f, 0xbc5923);
    s.drum({0, -.63f, 0}, .70f, .133f, gold);
    s.drum({0, -.49f, 0}, .49f, .185f, 0xac4711);
    s.ball({0, .14f, 0}, vec3(.765f), 0x8a3cf0, 0, 36);
    s.ball({-.304f, .514f, .615f}, {.15f, .074f, .04f}, milk, .63f);
    s.star({.32f, .15f, .752f}, .27f, 0xffcf43);
    s.star({-.26f, -.11f, .752f}, .117f, cream);
    return std::move(s.mesh);
}

be::Mesh car() {
    Sculpt s;
    s.block({0, -.133f, 0}, {.803f, .244f, .62f}, 0x05b797, .17f);
    s.block({0, .129f, 0}, {.573f, .319f, .524f}, 0x17577b, .186f);
    s.block({0, .389f, 0}, {.48f, .087f, .459f}, 0x17d7b2, .086f);
    s.block({-.12f, .227f, .527f}, {.035f, .135f, .026f}, 0x80e4d5);
    for (int side : {-1, 1}) {
        s.drum({side * .486f, -.344f, .53f}, .222f, .26f, black, mat3(rx(pi / 2)));
        s.drum({side * .486f, -.344f, .67f}, .12f, .04f, 0xdde9fa, mat3(rx(pi / 2)));
        s.ball({.792f, -.115f, side * .369f}, vec3(.105f), gold);
    }
    return std::move(s.mesh);
}

be::Mesh alarm() {
    Sculpt s;
    s.drum({0, -.49f, 0}, .785f, .28f, 0x173651);
    s.drum({0, -.329f, 0}, .74f, .13f, 0xcfe5fa);
    s.drum({0, .016f, 0}, .619f, .586f, 0xec1124);
    s.ball({0, .268f, 0}, {.62f, .421f, .62f}, 0xf91826);
    s.ball({-.25f, .293f, .551f}, {.086f, .24f, .044f}, 0xffefa9, -.2f);
    return std::move(s.mesh);
}

void paint(be::Renderer2D& r, const std::string& name, const be::Mesh& mesh, const mat4& transform, float extent,
           int size, float gloss = .28f) {
    const be::Model3D model{&mesh, transform};
    be::Layer3D view{std::span(&model, 1)};
    view.preferGpu = true;
    view.antialias = true;
    view.eye = {0, 0, 9};
    view.viewProjection = glm::orthoRH_ZO(-extent, extent, -extent, extent, .1f, 20.f) *
                          glm::lookAtRH(view.eye, vec3(0), vec3(0, 1, 0));
    view.toLight = {-.54f, .84f, .73f};
    view.ambient = {.41f, .44f, .54f};
    view.gloss = gloss;
    r.render3D(name, {size, size}, view);
}

void draw(be::Renderer2D& r, const std::string& name, be::Point2D p, float size, float angle = 0) {
    r.image(name, {p.x - size / 2, p.y - size / 2, size, size}, {}, angle);
}
} // namespace

void Models::load(be::Renderer2D& r) {
    // Decode the glTF while the main thread builds meshes and paints the board sprites.
    be::AssetManager assets({.root = be::basePath() / "Assets", .workers = 1});
    be::assets::registerModels(assets);
    be::assets::registerModelParts(assets);
    const auto town = assets.loadAsync<be::ModelParts>("Harbor.glb");
    const auto plane = assets.loadAsync<be::Mesh>("Skyliner.gltf");
    die = diceMesh();
    for (int k = 0; k < 2; ++k) {
        Sculpt card;
        const unsigned varnish = k ? 0x954ffa : 0xf9841c;
        card.block({}, {1, .92f, .056f}, 0x162c48, .05f);
        card.block({0, 0, -.041f}, {.978f, .898f, .045f}, 0xfff6dc, .035f);
        card.block({0, 0, .046f}, {.978f, .898f, .043f}, gold, .035f);
        card.block({0, 0, .08f}, {.935f, .855f, .032f}, varnish, .029f);
        const auto front = mat3(rx(pi / 2));
        card.drum({0, 0, .112f}, .589f, .038f, gold, front, 52);
        card.drum({0, 0, .137f}, .526f, .026f, 0x283c67, front, 52);
        card.star({0, 0, .165f}, .43f, 0xffd442);
        for (int i : {-1, 1})
            for (int j : {-1, 1}) card.star({i * .76f, j * .677f, .118f}, .118f, 0xfff9ab);
        cards[k] = std::move(card.mesh);
    }
    for (int i = 0; i < maxPlayers; ++i) {
        paint(r, "pawn" + std::to_string(i), pawn(i), rx(.135f) * ry(i % 2 ? -.2f : .2f), 1.22f, 224, .19f);
    }

    Sculpt coin;
    const auto front = mat3(rx(pi / 2));
    coin.drum({}, .951f, .21f, 0xb85a0d, front);
    coin.drum({0, 0, .106f}, .926f, .11f, 0xffd433, front);
    coin.drum({0, 0, .17f}, .742f, .07f, 0xe48b0b, front);
    coin.star({0, 0, .218f}, .606f, 0xfff8af);
    paint(r, "medal", coin.mesh, rx(-.28f) * ry(-.22f), 1, 108, .28f);
    Sculpt cloud;
    cloud.ball({0, .08f, 0}, {.46f, .39f, .39f}, milk);
    cloud.ball({-.46f, -.084f, 0}, {.35f, .22f, .29f}, milk);
    cloud.ball({.405f, -.068f, .01f}, {.382f, .24f, .36f}, milk);
    cloud.ball({0, -.175f, .04f}, {.815f, .148f, .33f}, milk);
    paint(r, "cloud", cloud.mesh, mat4(1), 1.f, 139, .12f);
    paint(r, "islet", island(), rx(.21f), 1.76f, 354);
    boat = schooner();
    reflection = boat;
    for (auto& point : reflection.vertices) {
        point.color = glm::mix(glm::vec4(pigment(0x2fc5e8), 1), point.color, .215f);
        point.normal = {0, 1, 0};
    }
    train = bulletTrain();
    motor = car();
    paint(r, "boat", boat, rx(.14f) * ry(-.29f), 1.18f, 147);
    paint(r, "train", train, rx(.24f) * ry(-.28f), 1.36f, 184);
    paint(r, "orb", orb(), rx(.12f), 1.f, 190);
    paint(r, "car", motor, rx(.37f) * ry(-.51f), 1.14f, 160);
    paint(r, "alarm", alarm(), rx(.29f), .96f, 164);
    paint(r, "brand", die, rz(.23f) * rx(-.32f) * ry(.32f) * glm::transpose(side(4)), 1.67f, 160);
    assets.wait();
    harbor.parts = town.snapshot();
    if (!harbor.parts) throw std::runtime_error("Harbor.glb: " + town.error());
    harbor.prepare();
    for (int level = 0; level <= maxLevel; ++level)
        harbor.paint(r, "estate" + std::to_string(level), Use::Home, level, -.52f, 196);
    aircraft = plane.snapshot();
    if (!aircraft) throw std::runtime_error("Skyliner.gltf: " + plane.error());
}

void Models::token(be::Renderer2D& r, int id, be::Point2D p, float size, float angle) {
    draw(r, "pawn" + std::to_string(id), p, size, angle);
}

void Models::coin(be::Renderer2D& r, be::Point2D p, float size, float angle) {
    draw(r, "medal", p, size, angle);
}

void Models::building(be::Renderer2D& r, int level, be::Point2D center, float size, float turn, Use use) {
    auto name = "estate" + std::to_string(level);
    if (turn == 0 && use != Use::Home) {
        const int key = int(use) * 6 + level;
        name = "deed" + std::to_string(key);
        if (!thumbnails[key]) {
            harbor.paint(r, name, use, level, -.52f, 196);
            thumbnails[key] = true;
        }
    } else if (turn != 0) {
        name = "showroom";
        if (lastLevel != level || lastUse != use || std::abs(yaw - turn) > .005f) {
            harbor.paint(r, name, use, level, turn, 288);
            lastUse = use;
            lastLevel = level;
            yaw = turn;
        }
    }
    draw(r, name, center, size);
}

void Models::card(be::Renderer2D& r, bool fate, float t, float offset) {
    const float ease = t * t * (3 - 2 * t);
    const auto transform = rz(-.17f * (1 - ease)) * rx(-.15f * std::sin(pi * t)) * ry(pi * ease);
    const be::Model3D instance{&cards[fate ? 1 : 0], transform};
    be::Layer3D layer{std::span(&instance, 1)};
    layer.preferGpu = true;
    layer.eye = {0, 0, 5};
    layer.viewProjection =
        glm::perspectiveRH_ZO(.56f, 1.f, .1f, 10.f) * glm::lookAtRH(layer.eye, vec3(0), vec3(0, 1, 0));
    layer.ambient = {.56f, .56f, .58f};
    layer.gloss = .22f;
    r.render3D("event", {636, 636}, layer);
    draw(r, "event", {700, 445 + offset - 36 * std::sin(t * pi)}, 856 * (.62f + .38f * ease));
}

// The board uses an orthographic lens. Cull groups outside both the camera
// and the ground swept by their shadow before submitting any vertex data.
void Models::gather(const be::scene::View& view, vec3 sun, bool high) {
    const be::Mesh* reduced = nullptr;
    visible.clear();
    const vec3 drift = -sun / sun.y;
    const glm::vec2 shadowOffset = glm::vec2(view.vp * glm::vec4(drift, 0));
    const be::Mesh* previous = nullptr;
    Bounds current{};
    for (const auto& instance : stage.models(true, layerMask)) {
        if (previous != instance.mesh) {
            previous = instance.mesh;
            const auto alt = harbor.distant.find(previous);
            reduced = alt == harbor.distant.end() ? nullptr : alt->second;
            auto [it, create] = bounds.try_emplace(previous);
            if (create) {
                vec3 lo(1e9f), hi(-1e9f);
                for (const auto& vertex : previous->vertices) {
                    lo = glm::min(lo, vertex.position);
                    hi = glm::max(hi, vertex.position);
                }
                it->second = {(lo + hi) * .5f, (hi - lo) * .5f};
            }
            current = it->second;
        }
        const auto vp = view.vp * instance.transform;
        const auto xy = glm::vec2(vp * glm::vec4(current.center, 1));
        const auto reach = glm::abs(glm::vec2(vp[0])) * current.half.x +
                           glm::abs(glm::vec2(vp[1])) * current.half.y +
                           glm::abs(glm::vec2(vp[2])) * current.half.z;
        const auto& t = instance.transform;
        const float y =
            (t * glm::vec4(current.center, 1)).y + glm::dot(glm::abs(vec3(t[0].y, t[1].y, t[2].y)), current.half);
        const auto end = xy + shadowOffset * std::max(y + .25f, 0.f);
        if (glm::any(glm::greaterThan(glm::min(xy, end) - reach, glm::vec2(1.01f))) ||
            glm::any(glm::lessThan(glm::max(xy, end) + reach, glm::vec2(-1.01f))))
            continue;
        visible.push_back(instance);
        // Keep full geometry for close shots. On the wide board, avoid
        // drawing wheel spokes, bevels and seams smaller than a pixel.
        const float extent = std::max(reach.x, reach.y) * cityViewport.w;
        if (reduced && extent < (cityGpu ? (high ? 43.f : 113.f) : 157.f)) visible.back().mesh = reduced;
    }
}
void Models::city(be::Renderer2D& r, const Game& g, const CityFrame& f) {
    // Build a raised, landscaped island once. The ring and its occupants are instances.
    if (islandBase.vertices.empty()) {
        Sculpt s;
        s.block({0, -.72f, 0}, {8.56f, .49f, 8.56f}, 0x1d5474, .43f);
        s.block({0, -.34f, 0}, {8.47f, .26f, 8.47f}, 0xf7c076, .24f);
        s.block({0, -.12f, 0}, {8.41f, .11f, 8.41f}, 0x65c992, .11f);
        s.block({0, 0, 0}, {6.4f, .02f, 6.4f}, 0x51627a);
        s.block({0, .04f, 0}, {5.43f, .075f, 5.43f}, 0xffeac4);
        s.block({0, .1f, 0}, {5.27f, .06f, 5.27f}, 0x6dd598);
        s.block({0, .16f, 0}, {5.22f, .05f, 1.25f}, 0x2fc5e8);
        for (int i = -5; i <= 5; ++i) {
            for (float sign : {-1.f, 1.f}) {
                s.block({i, .032f, 5.93f * sign}, {.28f, .01f, .035f}, cream);
                s.block({5.93f * sign, .032f, i}, {.035f, .01f, .28f}, cream);
            }
        }
        s.block({0, -.22f, 8.94f}, {8.25f, .16f, .47f}, 0x354769);
        for (float offset : {-.22f, .22f}) s.block({0, -.034f, 8.94f + offset}, {8.22f, .035f, .041f}, cream);
        for (int i = -15; i <= 15; ++i) s.block({.53f * i, -.064f, 8.94f}, {.068f, .042f, .356f}, 0x826558);
        islandBase = std::move(s.mesh);
        Sculpt slab;
        slab.block({0, .045f, 0}, {1, .09f, .85f}, milk, .08f);
        lot = std::move(slab.mesh);
        Sculpt markerMesh;
        markerMesh.drum({0, 0, 0}, .52f, .14f, milk, mat3(1), 16);
        marker = std::move(markerMesh.mesh);
        Sculpt table;
        table.block({0, -.29f, 0}, {4.41f, .215f, 2.19f}, 0x112a4b, .19f);
        table.block({0, -.116f, 0}, {4.33f, .104f, 2.12f}, 0xffbd3d, .10f);
        table.block({0, -.032f, 0}, {4.21f, .04f, 1.99f}, 0x126b71);
        for (float sign : {-1.f, 1.f}) {
            table.block({0, .07f, sign * 2.095f}, {4.23f, .132f, .093f}, 0x153655, .079f);
            table.block({sign * 4.307f, .08f, 0}, {.09f, .14f, 2.051f}, 0x153655, .09f);
            for (float z : {-1.93f, 1.93f}) table.drum({sign * 4.146f, .151f, z}, .231f, .24f, gold, mat3(1), 16);
        }
        tray = std::move(table.mesh);
        // A different skyline anchor for each route.
        Sculpt pearl;
        pearl.drum({0, .09f, 0}, .796f, .18f, cream);
        for (int j = 0; j < 3; ++j) {
            const mat3 rot(ry(tau * j / 3));
            pearl.drum(rot * vec3(.385f, .65f, 0), .075f, 1.318f, cream, rot * mat3(rz(.42f)), 12);
            pearl.drum(rot * vec3(.132f, 1.86f, 0), .068f, 1.72f, 0xdbeeff, mat3(1), 12);
        }
        for (int j = 0; j < 2; ++j) {
            const float y = j ? 2.65f : 1.19f, radius = j ? .37f : .54f;
            pearl.ball({0, y, 0}, vec3(radius), 0xe62c69, 0, 16);
            pearl.drum({0, y, 0}, radius + .019f, .155f, 0x163959);
            pearl.drum({0, y + .076f, 0}, radius + .029f, .048f, gold);
        }
        pearl.drum({0, 3.24f, 0}, .06f, .83f, cream);
        pearl.ball({0, 3.41f, 0}, vec3(.136f), 0xee3964, 0, 9);
        landmarks[0] = std::move(pearl.mesh);
        Sculpt station;
        station.block({0, .42f, 0}, {1.91f, .416f, .666f}, cream, .086f);
        for (int j = -5; j <= 5; ++j)
            for (float z : {-.667f, .667f})
                station.block({j * .31f, .42f, z}, {.128f, .281f, .029f}, j % 2 ? 0x386ea6 : 0x19adc9);
        station.block({0, .951f, 0}, {2.05f, .134f, .86f}, 0x1c4e98, .108f);
        for (int j = -1; j <= 1; ++j)
            station.drum({j * 1.28f, .833f, 0}, .576f, 1.56f, 0x54c6df, mat3(rx(pi * .5f)), 16);
        station.block({0, 1.126f, 0}, {.43f, 1.11f, .48f}, 0xfbcc78);
        station.block({0, 2.246f, 0}, {.514f, .09f, .574f}, 0x24385e);
        station.drum({0, 1.853f, .501f}, .308f, .085f, milk, mat3(rx(pi / 2)));
        station.block({.063f, 1.933f, .558f}, {.037f, .131f, .016f}, black, .01f, mat3(rz(-.5f)));
        station.block({-.067f, 1.84f, .558f}, {.106f, .033f, .016f}, black);
        landmarks[1] = std::move(station.mesh);
        Sculpt lighthouse;
        lighthouse.drum({0, .177f, 0}, .916f, .34f, 0xf4d293);
        for (int j = 0; j < 5; ++j)
            lighthouse.drum({0, .54f + j * .37f, 0}, .548f - j * .043f, .395f, j % 2 ? milk : 0xec382b);
        lighthouse.drum({0, 2.282f, 0}, .563f, .147f, 0x1d4368);
        lighthouse.drum({0, 2.579f, 0}, .35f, .563f, 0xffda48);
        lighthouse.ball({0, 2.843f, 0}, {.462f, .248f, .462f}, 0xe5322d);
        for (int j = 0; j < 6; ++j) {
            const float a = tau * j / 6;
            lighthouse.drum({.375f * std::cos(a), 2.582f, .375f * std::sin(a)}, .043f, .512f, 0x203250, mat3(1),
                            7);
        }
        landmarks[2] = std::move(lighthouse.mesh);
        Sculpt standard;
        standard.drum({0, .57f, 0}, .028f, 1.14f, cream, mat3(1), 8);
        standard.ball({0, 1.14f, 0}, vec3(.065f), gold, 0, 7);
        standard.block({.226f, .921f, 0}, {.236f, .153f, .04f}, milk);
        flag = std::move(standard.mesh);
        Sculpt barricade;
        for (float sign : {-1.f, 1.f}) barricade.block({0, .23f, .32f * sign}, {.06f, .22f, .06f}, 0x132941);
        for (int i = -3; i <= 3; ++i)
            barricade.block({0, .465f, i * .138f}, {.07f, .128f, .071f}, i % 2 ? 0xff5037 : milk);
        roadBlock = std::move(barricade.mesh);
        Sculpt dot;
        dot.ball({}, vec3(1), milk, 0, 6);
        spark = std::move(dot.mesh);
        Sculpt oval;
        oval.drum({}, .5f, .036f, milk, mat3(1), 14);
        foam = std::move(oval.mesh);
        Sculpt hull;
        hull.block({0, .55f, 0}, {.48f, .543f, .39f}, 0x356968, .032f, mat3(1), 1);
        shadow = std::move(hull.mesh);
        Sculpt dock;
        dock.block({0, -.04f, 0}, {1.9f, .084f, .54f}, 0xeeb075, .036f, mat3(1), 1);
        for (int i = -2; i <= 2; ++i)
            for (float sign : {-1.f, 1.f})
                dock.drum({i * .869f, -.18f, .446f * sign}, .112f, .772f, 0x875333, mat3(1), 9);
        pier = std::move(dock.mesh);
    }
    const float clock = f.clock;
    const bool paused = f.paused;
    const bool throwing = g.phase == Phase::Rolling || g.phase == Phase::Rolled;
    const float budget = paused ? .38f : cityGpu ? .015f : (throwing || f.moving ? .079f : .153f);
    if (cityClock < 0 || clock < cityClock || clock - cityClock >= budget || g.serial != lastSerial ||
        g.phase != cityPhase || g.position() != citySpace || g.map != cityMap ||
        (paused && lastView != f.view.vp && f.moving)) {
        lastView = f.view.vp;
        const auto light = be::daylight(f.hour);
        const bool wet = f.conditions == Conditions::Rain;
        const bool winter = f.conditions == Conditions::Snow;
        const vec3 sun{light.direction.x, std::max(.39f, light.direction.y), light.direction.z};
        const float angle = std::atan2(f.view.eye.x - f.view.focus.x, f.view.eye.z - f.view.focus.z);
        const bool bayBoard = g.map == bayMap;
        const float worldScale = bayBoard ? 1.5f : 1.f;
        const float pad = bayBoard ? .826f : 28.08f / g.size();
        stage.clear();
        auto pose = [](vec3 pos, float heading, float size) {
            return glm::scale(glm::translate(mat4(1), pos) * ry(heading), vec3(size));
        };
        auto place = [&](const be::Mesh& mesh, vec3 pos, float size, float heading = 0, vec3 tint = vec3(1)) {
            return stage.add(&mesh, pose(pos, heading, size), be::scene::root, tint);
        };
        stage.add(&islandBase, glm::scale(mat4(1), {worldScale, 1, worldScale}), 0,
                  winter     ? vec3(1.14f, 1.23f, 1.48f)
                  : bayBoard ? vec3(.86f, 1.04f, 1.07f)
                             : vec3(1));
        const float night = 1 - light.day;
        if (!f.subterranean) harbor.waterfront(stage, clock, night, g.map, !f.overview);
        std::array<bool, maxSpaces> aheadNodes{};
        if (g.phase == Phase::Walking || g.phase == Phase::Rolled) {
            for (const auto& option : g.options())
                if (option.ride == g.journey.ride) {
                    for (int node : option.path) aheadNodes[node] = true;
                    break;
                }
        }
        for (int i = 0; i < g.size(); ++i) {
            const auto& d = g.deeds[i];
            const auto pos = plotPoint(i, g.size());
            const auto heading = plotAngle(i, g.size());
            const auto shade =
                d.owner < 0 ? pigment(g.city(i) ? 0xffedcb : 0x75dcee) : pigment(colors[g.color(d.owner)]);
            const auto lane = plotPoint(i, g.size(), 5.92f);
            const int ahead = (i + g.size() - g.position()) % g.size();
            const bool trail = aheadNodes[i];
            place(lot, pos, pad, heading, trail ? pigment(0xffc236) : shade);
            if (g.modern && g.city(i)) {
                const auto hue = pigment(colors[g.setId(i) % 8]);
                const auto stripe =
                    glm::scale(pose(plotPoint(i, g.size(), 7.96f) + vec3(0, .129f, 0), heading, pad),
                               vec3(.88f, .29f, .144f));
                stage.add(&lot, stripe, 0, hue);
            }
            if (trail) {
                place(marker, lane + vec3(0, .086f, 0), .414f + .061f * std::sin(6 * clock - ahead), 0,
                      vec3(2, 1.1f, .03f));
            }
            if (g.barriers[i] >= 0) place(roadBlock, lane, 1, heading);
            if (f.strategic) {
                if (d.owner >= 0)
                    place(flag, pos + vec3(-.48f, .15f, 0), .52f, 0, pigment(colors[g.color(d.owner)]));
                continue;
            }
            if (!g.city(i)) {
                place(marker, pos + vec3(0, .21f, 0), pad, 0, pigment(i ? 0xffb13e : 0x09b588));
                continue;
            }
            const float t = f.building == i ? f.construction : 1;
            const bool active = !d.mortgaged && !d.closed;
            const float height = (d.owner < 0 ? .48f : .89f) * pad;
            const float elevation = std::max(.74f, 1.f - .052f * d.level);
            const auto site = glm::scale(pose(pos + vec3(0, .139f, 0), heading, height), vec3(1, elevation, 1));
            const auto roof = pos + vec3(0, .14f + height * elevation * (.66f + .36f * d.level), 0);
            harbor.lot(stage, site, g.modern && d.use == Use::Home && d.level == maxLevel ? Use::Hotel : d.use,
                       d.level, t, night, active ? vec3(1) : vec3(.42f), t < 1 && f.upgrade);
            if (!cityGpu)
                stage.add(&shadow,
                          be::scene::groundShadow(glm::scale(site, vec3(1, 1 + d.level * .29f, 1)), sun, .141f));
            const auto footprint = mat3(ry(heading));
            if (d.owner >= 0 && t > .56f) {
                const float lift = std::min(1.f, (t - .56f) / .31f);
                place(flag, pos + footprint * vec3(-.75f, .13f, .54f) * pad, pad * lift, angle,
                      pigment(colors[g.color(d.owner)]) * 1.75f);
            }
            if (t < .79f) {
                const float phase = t / .79f;
                for (int k = 0; k < 15; ++k) {
                    const float a = k * 2.39996f;
                    be::scene::Particle dust{pos + vec3(0, .2f + phase * .23f, 0),
                                             {std::cos(a), 1.1f + .34f * (k % 4), std::sin(a)},
                                             {0, -3.5f, 0},
                                             k * .028f,
                                             .565f};
                    if (auto loc = dust.at(t))
                        place(spark, *loc, .087f + .022f * (k % 3), 0, pigment(k % 2 ? 0xffda61 : cream));
                }
            }
            if (d.use == Use::Factory && active && t > .83f) {
                for (int k = 0; k < 6; ++k) {
                    float w = std::fmod(clock * .55f + k / 6.f, 1.f);
                    place(spark,
                          roof + footprint * vec3((k % 2 ? -.314f : .314f) * height + w * .4f,
                                                  .83f * elevation * height + w, -.21f * height),
                          .093f * (1 - w) + .023f, 0, vec3(.93f));
                }
            }
        }
        for (int id = 0; id < g.count(); ++id) {
            const auto& person = g.players[id];
            if (person.out) continue;
            const bool active = id == g.turn;
            if (active && g.inTransit()) continue;
            const int here = person.space;
            int rank = 0, total = 0;
            for (int j = 0; j < g.count(); ++j)
                if (!g.players[j].out && g.players[j].space == here) {
                    rank += j < id;
                    ++total;
                }
            const float heading = plotAngle(here, g.size());
            const bool driving = active && g.phase == Phase::Walking;
            const float departure = driving ? 1.f - f.movement : 1.f;
            const int cols = std::min(total, 2);
            const int rows = (total + 1) / 2;
            const float scale = total == 1 ? std::min(.65f, 5.5f / (g.size() / 4)) : total <= 4 ? .36f : .27f;
            const auto off = mat3(ry(heading)) * vec3((rank % cols - .5f * (cols - 1)) * scale * 2.17f, 0,
                                                      (rank / cols - .5f * (rows - 1)) * scale * 1.34f);
            const auto position = (active ? f.driver : plotPoint(here, g.size(), 5.94f)) + off * departure;
            if (g.modern)
                stage.add(harbor.part("shade"),
                          glm::scale(glm::translate(mat4(1), position + vec3(0, .024f, 0)),
                                     vec3(scale * 1.14f, .067f, scale * .875f)),
                          0, pigment(colors[g.color(id)]));
            const bool corner = bayBoard ? here % 16 == 11 : (here + 1) % (g.size() / 4) == 0;
            const float steering = corner && driving ? glm::smoothstep(.58f, 1.f, f.movement) : 0.f;
            const float direction = driving && (g.journey.ride == Ride::Branch || (bayBoard && here % 16 >= 12))
                                        ? f.heading
                                        : heading + pi - steering * pi * .5f;
            const float look = std::clamp(std::remainder(angle - direction - pi * .5f, tau), -.89f, .89f);
            const float distance =
                (here + (driving ? f.movement : 0.f)) * (bayBoard ? 71.28f / 48 : 47.52f / g.size());
            harbor.driver(stage, g.actor(id), position + vec3(0, .026f, 0), direction, scale, distance, clock,
                          4 * steering * (1 - steering), look,
                          active && (g.phase == Phase::Arrived || g.phase == Phase::Offer), driving);
        }
        if (!f.subterranean) {
            for (int i = -2; i <= 2; ++i)
                for (int sign : {-1, 1}) {
                    const int level =
                        f.strategic ? 0
                                    : std::min((i + sign + 4 + g.map) % 6,
                                               1 + g.day / 5 + (g.hasPlan() ? g.activity(i < 0 ? 1 : 3) : 0));
                    const vec3 pos{i * 1.72f, .17f, sign * 3.2f};
                    if (sign < 0 && i == 0) {
                        place(landmarks[bayBoard ? 0 : g.map], pos, f.strategic ? .83f : 1);
                        if (g.map == 2)
                            place(spark, pos + vec3(.43f * std::sin(clock), 2.61f, .43f * std::cos(clock)), .126f,
                                  0, vec3(4, 3, 1));
                    } else if (sign < 0 && g.map == 1 && std::abs(i) == 1)
                        place(*harbor.part("linden"), pos + vec3(float(i) * .88f, 0, 0), 1.15f);
                    else if (g.map == 2 && std::abs(i) == 2)
                        place(*harbor.part("palm"), pos, 1.25f);
                    else if (g.day < 5 && (i + sign) % 2 == 0)
                        place(*harbor.part(g.map == 2 ? "palm" : "maple"), pos, 1.21f);
                    else {
                        constexpr Use neighborhood[3][5]{
                            {Use::Home, Use::Hotel, Use::Home, Use::Hotel, Use::Shop},
                            {Use::Factory, Use::Bank, Use::Shop, Use::Landmark, Use::Bank},
                            {Use::Home, Use::Shop, Use::Hotel, Use::Home, Use::Hotel}};
                        const int kind = (i + 2 + (sign < 0 ? 2 : 0)) % 5;
                        harbor.lot(stage, pose(pos, sign > 0 ? 0 : pi, .826f),
                                   neighborhood[bayBoard ? (sign > 0 ? 0 : 1) : g.map][kind],
                                   g.map == 2 ? level % 2 : std::min(level, 3), 1, night);
                    }
                }
            if (bayBoard) {
                place(landmarks[1], {-3.09f, .22f, -2.16f}, .7f, pi / 3);
                place(landmarks[2], {3.75f, .2f, 2.09f}, .76f);
            }
            constexpr std::array<vec3, 4> path{
                {{5.04f, .17f, 5.04f}, {-5.04f, .17f, 5.04f}, {-5.04f, .17f, -5.04f}, {5.04f, .17f, -5.04f}}};
            for (int k = 0; k < 3; ++k) {
                const auto carPose = be::scene::along(path, clock * 1.49f + 12.628f * k);
                place(motor, carPose.position * .911f + vec3(0, .23f, 0), .35f,
                      std::atan2(-carPose.direction.z, carPose.direction.x));
            }
            place(train, {(std::fmod(clock * 1.6f, 21.f) - 10.5f) * worldScale, .44f, 8.96f * worldScale}, .88f);
            // Project the mirrored sail onto the water along the orthographic eye ray.
            // Keep a small depth offset so the moving ripple strips remain visible.
            const float wave = .64f * clock;
            const float speed = std::cos(wave);
            const vec3 berth{2.29f * std::sin(wave), .486f + .014f * std::cos(5.4f * clock), .05f};
            const auto hullPose =
                pose(berth, .21f + .038f * std::sin(wave), .67f) * rx(.051f * std::sin(3.1f * clock));
            stage.add(&boat, hullPose);
            const auto sight = glm::normalize(f.view.eye - f.view.focus);
            const vec3 mirror{-sight.x + .04f * std::sin(5 * clock), std::max(.83f, sight.y), -sight.z};
            const auto projection = be::scene::groundShadow(hullPose, mirror, .211f);
            stage.add(&reflection, projection, 0, vec3(.86f), {.97f, .02f});
            for (float bankSide : {-1.f, 1.f})
                for (int j = 0; j < 4; ++j) {
                    const float t = std::fmod(j * .25f + clock * .66f, 1.f);
                    const float drift = speed * (.45f + .99f * t);
                    const float spread = .16f + .29f * t;
                    auto wake = glm::translate(mat4(1), {berth.x - drift, .227f, .05f + bankSide * spread}) *
                                ry(bankSide * speed * .37f);
                    stage.add(&foam, glm::scale(wake, {.34f * (1 - t) + .025f, .18f, .057f}), 0,
                              glm::mix(pigment(0x36bbd7), vec3(1), std::abs(speed) * (1 - t)));
                }
            place(pier, {-.4f, -.15f, -8.89f * worldScale}, .87f);
            for (int k = 0; k < std::min(5, 1 + g.day / 6); ++k) {
                const float a = clock * .069f + k * 2.397f;
                const vec3 pos{13.38f * worldScale * std::sin(a), -.04f + .054f * std::sin(a * 95),
                               13.38f * worldScale * std::cos(a)};
                place(boat, pos, 1.f, a + .12f);
                for (float sideSign : {-1.f, 1.f})
                    for (int j = 1; j <= 3; ++j) {
                        const auto tail =
                            pos + mat3(ry(a)) * vec3(-.57f - j * .33f, -.24f, sideSign * (.14f + .104f * j));
                        stage.add(&foam, glm::scale(pose(tail, a + sideSign * .31f, 1),
                                                    vec3(.394f - .054f * j, .48f, .113f)));
                    }
            }
            const auto flight = glm::translate(mat4(1), vec3(std::fmod(clock * 2.14f + 24, 66.f) - 33,
                                                             3.95f + .2f * std::sin(clock), -3.46f)) *
                                ry(-.16f) * rx(.16f * std::cos(.53f * clock));
            stage.add(aircraft.get(), flight);
        }
        layerMask = f.subterranean ? 2u : 1u;
        if (g.hasPlan()) transitScene(g, f);
        if (throwing) {
            // Wind down the rotation onto the already accepted faces. Rebounds follow ballistic arcs.
            const float t = g.phase == Phase::Rolled ? 1 : std::clamp(f.progress, 0.f, 1.f);
            const auto bounce = [](float v) { return 4 * v * (1 - v); };
            const float up = t < .61f   ? bounce(t / .61f) * 1.97f
                             : t < .87f ? bounce((t - .61f) / .26f) * .358f
                                        : bounce((t - .87f) / .13f) * .0895f;
            // Integrate the separating impulse along the tray's X axis, using
            // the changing support radius of each rotating cube at contact.
            const float size = .929f;
            const float extent = 1.f / glm::length(vec3(f.view.vp[0].y, f.view.vp[1].y, f.view.vp[2].y));
            const float traySize = std::clamp(extent / 7.94f, .42f, 1.47f);
            const auto trayPose = pose(f.view.focus + mat3(ry(angle)) * vec3(0, 2.56f, 1.92f), angle, traySize);
            const auto trayNode = stage.add(&tray, trayPose, 0, vec3(1), {.87f, .13f});
            mat4 rotations[2];
            float width[2], support[2];
            for (int i = 0; i < 2; ++i) {
                const float sign = i ? 1.f : -1.f, weight = (1 - t) * (1 - t);
                auto& rot = rotations[i];
                rot = ry(.151f * sign) * rx(-pi * .5f) * rx(tau * weight * 2) * ry(tau * weight * sign) *
                      rz(tau * weight) * glm::transpose(side(g.dice[i]));
                width[i] = size * (std::abs(rot[0].x) + std::abs(rot[1].x) + std::abs(rot[2].x));
                support[i] = size * (std::abs(rot[0].y) + std::abs(rot[1].y) + std::abs(rot[2].y));
            }
            const float separation =
                std::max((width[0] + width[1]) * .5f - .04f,
                         t < .47f ? 2.87f - 3.67f * t : 1.147f + .75f * (1 - std::exp(-7 * (t - .47f))));
            for (int i = 0; i < 2; ++i) {
                const float sign = i ? 1.f : -1.f;
                const vec3 pos{sign * separation, support[i] + up + .032f, .34f * std::sin(t * 2 * pi) * sign};
                stage.add(&die, glm::scale(glm::translate(mat4(1), pos) * rotations[i], vec3(size)), trayNode,
                          vec3(1), {.34f, .38f});
                stage.add(
                    &foam,
                    glm::scale(glm::translate(mat4(1), vec3(pos.x, .018f, pos.z)), vec3(2.37f, .49f, 2.37f)),
                    trayNode, vec3(.004f, .12f, .125f));
            }
        }
        gather(f.view, sun, f.highQuality);
        be::Layer3D layer{visible};
        layer.preferGpu = true;
        layer.shadowRadius = f.strategic ? 0.f : 15.f * worldScale;
        layer.antialias = f.highQuality;
        layer.eye = f.view.eye;
        layer.viewProjection = f.view.vp;
        layer.toLight = sun;
        layer.ambient = glm::mix(vec3(.13f, .18f, .38f), vec3(.52f, .56f, .63f), light.day);
        layer.light = glm::mix(vec3(.48f, .42f, .63f), vec3(.85f, .79f, .74f), light.day) +
                      light.sunset * vec3(.35f, -.22f, -.31f);
        if (wet) layer.light *= .71f;
        layer.gloss = wet ? .22f : .083f;
        if (throwing) layer.ambient *= .94f;
        const int edge = cityClock >= 0 && !cityGpu ? (f.highQuality ? 768 : 638) : f.highQuality ? 1056 : 864;
        r.render3D("city-view", {f.wide ? edge * 1000 / 864 : edge, edge}, layer);
        cityGpu = r.lastLayerOnGpu();
        cityClock = clock;
        lastSerial = g.serial;
        cityPhase = g.phase;
        citySpace = g.position();
        cityMap = g.map;
    }
    r.image("city-view", {cityViewport.x, cityViewport.y, f.wide ? 1000.f : cityViewport.z, cityViewport.w});
}
} // namespace rich
