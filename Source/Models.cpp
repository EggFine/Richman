#include "Models.hpp"

#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <cmath>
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
    template <class F> void grid(int cols, int rows, F vertex) {
        const auto base = uint32_t(mesh.vertices.size());
        for (int j = 0; j <= rows; ++j)
            for (int i = 0; i <= cols; ++i) {
                vertex(i, j);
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
    void block(vec3 center, vec3 half, unsigned color, float bevel = .04f, mat3 rot = mat3(1), int steps = 2) {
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
                grid(last, last, [&](int i, int j) {
                    vec3 p{};
                    p[axis] = sign * half[axis];
                    p[u] = dimension(i, half[u]);
                    p[v] = dimension(j, half[v]);
                    auto core = glm::clamp(p, -inner, inner);
                    auto n = glm::normalize(p - core);
                    const auto w = rot * (core + b * n);
                    point(center + w, rot * n, color, .92f + .08f * p.y / half.y);
                });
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
    s.block({}, vec3(1), 0xfffafa, .32f, mat3(1), 6);
    for (int n = 1; n <= 6; ++n) {
        const auto rot = mat3(side(n));
        const auto dot = [&](int i, int j) {
            const auto at = rot * vec3(i * .48f, j * .48f, 1.002f);
            const float radius = n == 1 ? .296f : .168f;
            const mat3 up = rot * mat3(rx(pi / 2));
            s.drum(at, radius + .031f, .013f, 0xb1b1b8, up, 24);
            s.drum(at + rot * vec3(0, 0, .009f), radius, .019f, n == 1 || n == 4 ? 0xe32238 : 0x112143, up, 24);
        };
        if (n % 2) dot(0, 0);
        if (n >= 2) {
            dot(-1, 1);
            dot(1, -1);
        }
        if (n >= 4) {
            dot(1, 1);
            dot(-1, -1);
        }
        if (n == 6) {
            dot(-1, 0);
            dot(1, 0);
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

be::Mesh estate(int level, bool night = false) {
    Sculpt s;
    const unsigned roof[] = {0xf95a35, 0x0da997, 0x287dee, 0x5064e2, 0x3e58a4, 0x273a62};
    const unsigned trim = roof[level];
    s.block({0, -.86f, 0}, {.99f, .12f, .77f}, 0x39bf81, .105f);
    s.block({0, -.73f, 0}, {.8f, .051f, .67f}, 0xfbd496);
    const int floors = level + 1;
    const float h = std::min(.65f, 1.72f / floors);
    const float w = level < 3 ? .63f : .48f;
    for (int i = 0; i < floors; ++i) {
        const float y = -.68f + i * h;
        s.block({0, y + h / 2, 0}, {w, h / 2, .45f}, i % 2 == 0 ? cream : 0xffc887, .034f);
        for (int k = -1; k <= 1; ++k) {
            const bool door = !i && !k;
            s.block({k * w * .596f, y + h * (door ? .373f : .51f), .455f},
                    {w * .177f, h * (door ? .36f : .251f), .032f}, door ? 0x815046 : 0x2b537d, .015f);
            if (!door)
                s.block({k * w * .596f, y + h * .56f, .485f}, {w * .123f, h * .149f, .01f},
                        night ? 0xffec61 : 0x6acded, .01f);
        }
        for (int k : {-1, 1})
            for (int a : {-1, 1})
                s.block({k * w, y + h * .53f, a * .21f}, {.025f, h * .25f, .122f}, night ? 0xffd45e : 0x2179ad,
                        .013f);
        s.block({0, y + h, 0}, {w + .045f, .034f, .49f}, trim);
    }
    const float top = -.68f + h * floors;
    if (level < 2) {
        for (float side : {-1.f, 1.f})
            s.block({.353f * side, top + .144f, 0}, {.46f, .087f, .582f}, trim, .051f, mat3(rz(-side * .52f)));
        s.block({.382f, top + .33f, -.18f}, {.09f, .19f, .114f}, 0xec8147);
        s.block({0, top + .18f, 0}, {.36f, .165f, .44f}, cream);
        s.ball({0, top + .149f, .443f}, {.086f, .086f, .023f}, 0x156b9f);
    } else {
        s.block({0, top + .067f, 0}, {w + .092f, .078f, .57f}, trim);
        s.block({.07f, top + .18f, -.11f}, {.294f, .08f, .219f}, gold);
        if (level > 2) {
            s.drum({0, top + .337f, 0}, .027f, .4f, gold);
            s.star({0, top + .525f, .033f}, .176f, gold);
            for (int i : {-1, 1}) s.block({i * w * .94f, .09f, .474f}, {.043f, .821f, .044f}, gold);
        }
    }
    for (int i : {-1, 1}) {
        const vec3 tree{i * .76f, -.50f, .39f};
        s.drum(tree, .048f, .39f, 0x9d552a);
        s.ball(tree + vec3(0, .192f, 0), {.165f, .241f, .16f}, i > 0 ? 0x48cf69 : 0x18ac75);
    }
    return std::move(s.mesh);
}

void paint(be::Renderer2D& r, const std::string& name, const be::Mesh& mesh, const mat4& transform, float extent,
           int size, float gloss = .28f) {
    const be::Model3D model{&mesh, transform};
    be::Layer3D view{std::span(&model, 1)};
    view.preferGpu = true;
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
        figures[i] = pawn(i);
        paint(r, "pawn" + std::to_string(i), figures[i], rx(.135f) * ry(i % 2 ? -.2f : .2f), 1.22f, 224, .19f);
    }
    for (int i = 0; i < 6; ++i) {
        houses[i] = estate(i);
        paint(r, "estate" + std::to_string(i), houses[i], rx(.36f) * ry(-.52f), i < 4 ? 1.29f : 1.68f, 196);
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
    train = bulletTrain();
    motor = car();
    paint(r, "boat", boat, rx(.14f) * ry(-.29f), 1.18f, 147);
    paint(r, "train", train, rx(.24f) * ry(-.28f), 1.36f, 184);
    paint(r, "orb", orb(), rx(.12f), 1.f, 190);
    paint(r, "car", motor, rx(.37f) * ry(-.51f), 1.14f, 160);
    paint(r, "alarm", alarm(), rx(.29f), .96f, 164);
    paint(r, "brand", die, rz(.23f) * rx(-.32f) * ry(.32f) * glm::transpose(side(4)), 1.67f, 160);
}

void Models::token(be::Renderer2D& r, int id, be::Point2D p, float size, float angle) {
    draw(r, "pawn" + std::to_string(id), p, size, angle);
}

void Models::coin(be::Renderer2D& r, be::Point2D p, float size, float angle) {
    draw(r, "medal", p, size, angle);
}

void Models::building(be::Renderer2D& r, int level, be::Point2D center, float size, float turn) {
    auto name = "estate" + std::to_string(level);
    if (turn != 0) {
        name = "showroom";
        if (lastLevel != level || std::abs(yaw - turn) > .005f) {
            paint(r, name, houses[level], rx(.32f) * ry(turn), level < 4 ? 1.34f : 1.74f, 256);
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

void Models::roll(be::Renderer2D& r, Dice face, float phase, float time) {
    if (!face[0]) face = {5, 2};
    const bool spin = phase < 1;
    for (int i = 0; i < 2; ++i) {
        const float sign = i == 0 ? -1.f : 1.f;
        const float t = std::clamp(phase * (i ? 1.f : 1.06f), 0.f, 1.f);
        const auto leap = [](float u) { return 4 * u * (1 - u); };
        const float jump = t < .61f   ? leap(t / .61f) * 94
                           : t < .87f ? leap((t - .61f) / .26f) * 23
                                      : leap((t - .87f) / .13f) * 6;
        const float x = 450 + sign * (69 + std::sin(pi * t) * (35 + 6 * sign));
        const float y = 510 - jump + (spin || face != Dice{5, 2} ? 0.f : 2 * std::sin(time * 2 + i));
        const float range = std::max(0.f, 1 - t);
        const auto name = "die" + std::to_string(i);
        if (rolling || spin || face != shown) {
            const mat4 base = rz(-sign * .14f) * rx(-.41f) * ry(sign * .376f);
            const float speed = range * range;
            const mat4 twist = rx(speed * tau * 2) * ry(sign * speed * tau) * rz(sign * speed * tau);
            const mat4 settle = rx(.19f * std::sin(t * 9 * pi) * range);
            const auto from = glm::quat_cast(glm::transpose(side(i ? 2 : 5)));
            const auto to = glm::quat_cast(glm::transpose(side(face[i])));
            const mat4 pose = glm::mat4_cast(glm::slerp(from, to, 1.f - speed));
            paint(r, name, die, settle * base * twist * pose, 1.8f, 224, .19f);
        }
        const float width = 116 - jump * .36f;
        for (int j = 0; j < 3; ++j)
            r.image("pieces", {x - width / 2 - j * 4, 553.f - j * 3, width + j * 8, 22.f + j * 6},
                    {8, 34, 62, uint8_t(52 - jump * .32f)}, 0, false, be::Rect2D{200, 0, 200, 200});
        draw(r, name, {x, y}, 169 + jump * .18f);
    }
    shown = face;
    rolling = spin;
}

std::array<be::Point2D, 40> Models::city(be::Renderer2D& r, const Game& g, be::Rect2D scene, float angle,
                                         float scale, float clock, bool dusk) {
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
                s.block({i, .222f, sign * (.55f + .2f * std::sin(i * 2.f))}, {.22f, .01f, .045f}, 0xb0f6fa);
            }
        }
        for (float x : {-3.45f, 3.45f}) {
            for (float z : {-.89f, .89f}) s.block({x, .44f, z}, {.56f, .31f, .145f}, 0x902a20);
            s.block({x, .78f, 0}, {.62f, .095f, 1.73f}, 0xe5482c);
            for (float sign : {-1.f, 1.f}) s.block({x + sign * .55f, 1, 0}, {.055f, .13f, 1.73f}, gold);
        }
        for (int k = 0; k < 20; ++k) {
            const float x = k % 5 * 2.1f - 4.24f, z = (k / 10 ? 1.f : -1.f) * (k % 10 < 5 ? 1.89f : 4.57f);
            const float h = .39f + .12f * (k % 3);
            s.drum({x, .37f, z}, .075f, .42f, 0x88513a, mat3(1), 8);
            s.ball({x, h + .38f, z}, {.38f, h, .38f}, k % 3 ? 0x1c925d : 0xffb84e, 0, 9);
        }
        s.block({0, -.22f, 8.94f}, {8.25f, .16f, .47f}, 0x354769);
        for (float offset : {-.22f, .22f}) s.block({0, -.034f, 8.94f + offset}, {8.22f, .035f, .041f}, cream);
        for (int i = -15; i <= 15; ++i) s.block({.53f * i, -.064f, 8.94f}, {.068f, .042f, .356f}, 0x826558);
        islandBase = std::move(s.mesh);
        // Rooftop signs give each business a distinct silhouette.
        for (int i = 0; i < 6; ++i) litHouses[i] = estate(i, true);
        Sculpt neon;
        neon.drum({0, .35f, 0}, .027f, .65f, 0x25566d, mat3(1), 8);
        neon.ball({0, .74f, 0}, vec3(.11f), 0xffed93, 0, 9);
        lamp = std::move(neon.mesh);
        Sculpt awning;
        for (int j = -3; j <= 3; ++j)
            awning.block({j * .176f, .08f, .595f}, {.09f, .09f, .184f}, j % 2 ? 0xf64f3b : cream, .035f,
                         mat3(rx(.23f)));
        canopy = std::move(awning.mesh);
        Sculpt hotel;
        hotel.block({0, 0, 0}, {.48f, .34f, .068f}, 0xd63357);
        for (float sign : {-1.f, 1.f}) hotel.block({sign * .15f, 0, .08f}, {.043f, .22f, .038f}, milk);
        hotel.block({0, 0, .08f}, {.16f, .04f, .038f}, milk);
        tower = std::move(hotel.mesh);
        Sculpt bankFront;
        for (int j = -2; j <= 2; ++j) bankFront.drum({j * .234f, 0, .601f}, .053f, .55f, cream, mat3(1), 9);
        bankFront.block({0, .32f, .608f}, {.634f, .077f, .19f}, gold);
        facade = std::move(bankFront.mesh);
        Sculpt factory;
        for (float x : {-.25f, .25f}) {
            factory.drum({x, .27f, 0}, .122f, .7f, 0xe54e25, mat3(1), 12);
            factory.drum({x, .45f, 0}, .126f, .124f, milk, mat3(1), 12);
        }
        chimney = std::move(factory.mesh);
        Sculpt plaza;
        plaza.drum({0, 0, 0}, .047f, 1.04f, 0xffaf18);
        plaza.star({0, .6f, .06f}, .455f, gold);
        beacon = std::move(plaza.mesh);
        Sculpt slab;
        slab.block({0, .045f, 0}, {1, .09f, .85f}, milk, .08f);
        lot = std::move(slab.mesh);
        Sculpt sign;
        sign.drum({0, 0, 0}, .52f, .14f, milk, mat3(1), 16);
        marker = std::move(sign.mesh);
    }
    const float extent = 8.7f / scale, w = extent * scene.w / scene.h;
    const vec3 eye{23 * std::sin(angle), 20, 23 * std::cos(angle)};
    const mat4 vp =
        glm::orthoRH_ZO(-w, w, -extent, extent, .1f, 62.f) * glm::lookAtRH(eye, vec3(0), vec3(0, 1, 0));
    std::array<be::Point2D, 40> projections{};
    const float side = float(g.size() / 4);
    const auto at = [&](int i, float radius) {
        const int edge = i / (g.size() / 4);
        const float u = 1 - 2 * (i % (g.size() / 4)) / side;
        return ry(-edge * pi / 2) * glm::vec4(u * radius, 0, radius, 1);
    };
    for (int i = 0; i < g.size(); ++i) {
        const auto p = vp * (at(i, 7.32f) + glm::vec4(0, .48f, 0, 0));
        projections[i] = {scene.x + scene.w * (.5f + p.x * .5f), scene.y + scene.h * (.5f - p.y * .5f)};
    }
    if (cityClock < 0 || clock - cityClock >= (cityGpu ? .04f : .17f) || cityAngle != angle ||
        cityScale != scale || night != dusk || g.serial != lastSerial) {
        std::vector<be::Model3D> instances;
        auto place = [&](const be::Mesh& mesh, vec3 pos, float size, float heading = 0, vec3 tint = vec3(1)) {
            instances.push_back(
                {&mesh, glm::scale(glm::translate(mat4(1), pos) * ry(heading), vec3(size)), tint});
        };
        place(islandBase, {}, 1);
        const auto& skyline = dusk ? litHouses : houses;
        for (int i = 0; i < 16; ++i) {
            const auto p = mat3(ry(-pi * (i / 4) / 2)) * vec3((i % 4 - 1.5f) * 3.45f, 0, 5.4f);
            place(lamp, p, 1, 0, dusk ? vec3(3, 2.2f, 1) : vec3(1));
        }
        for (int i = 0; i < g.size(); ++i) {
            auto& deed = g.deeds[i];
            const auto pos = vec3(at(i, 7.32f));
            const float orientation = -(i / (g.size() / 4)) * pi * .5f;
            const auto tint =
                deed.owner < 0 ? pigment(g.city(i) ? 0xffedcb : 0x75dcee) : pigment(colors[deed.owner]);
            const float pad = 7.02f / side;
            place(lot, pos, pad, orientation, tint);
            if (g.city(i)) {
                const float height = (deed.owner < 0 ? .37f : .66f) * pad;
                const auto center = pos + vec3(0, .14f + height, 0);
                const bool active = !deed.mortgaged && !deed.closed;
                place(active ? skyline[deed.level] : houses[deed.level], center, height, orientation,
                      active ? vec3(1) : vec3(.45f));
                const auto roof = center + vec3(0,
                                                height * (deed.level == 0   ? .54f
                                                          : deed.level == 1 ? 1.15f
                                                                            : 1.49f),
                                                0);
                switch (deed.use) {
                case Use::Home: break;
                case Use::Shop: place(canopy, center, height, orientation); break;
                case Use::Hotel: place(tower, roof, height, orientation); break;
                case Use::Bank: place(facade, center - vec3(0, height * .34f, 0), height, orientation); break;
                case Use::Factory: place(chimney, roof, height, orientation); break;
                case Use::Landmark: place(beacon, roof, height, clock * .91f); break;
                }
            } else
                place(marker, pos + vec3(0, .21f, 0), pad, 0, pigment(i ? 0xffb13e : 0x09b588));
        }
        for (int i = 0; i < g.count(); ++i) {
            const auto& person = g.players[i];
            if (person.out) continue;
            int rank = 0, total = 0;
            for (int j = 0; j < g.count(); ++j)
                if (!g.players[j].out && g.players[j].space == person.space) {
                    rank += j < i;
                    ++total;
                }
            const float offset = (rank - .5f * (total - 1)) * .62f;
            const auto pos = vec3(at(person.space, 5.92f)) +
                             mat3(ry(-(person.space / (g.size() / 4)) * pi * .5f)) * vec3(offset, .61f, 0);
            place(figures[i], pos + vec3(0, i == g.turn ? .16f + .11f * std::sin(clock * 4) : 0, 0),
                  i == g.turn ? .69f : .51f, angle);
        }
        for (int i = -2; i <= 2; ++i)
            for (int sign : {-1, 1}) {
                const int level = (i + sign + 4 + g.map) % 6;
                place(skyline[level], {i * 1.72f, .87f, sign * 3.2f}, .72f, sign > 0 ? 0 : pi);
            }
        place(train, {std::fmod(clock * 1.6f, 18.f) - 9.f, .44f, 8.96f}, .88f);
        place(motor, {5.94f, .32f, 5.21f - std::fmod(clock * 1.8f, 10.42f)}, .55f, pi * .5f);
        place(boat, {2.36f * std::sin(.64f * clock), .48f, .08f}, .67f, .22f);
        be::Layer3D layer{instances};
        layer.preferGpu = true;
        layer.eye = eye;
        layer.viewProjection = vp;
        layer.ambient = dusk ? vec3(.16f, .24f, .49f) : vec3(.53f, .57f, .62f);
        layer.light = dusk ? vec3(.56f, .45f, .55f) : vec3(.85f, .77f, .68f);
        layer.gloss = .13f;
        r.render3D("city-view", {1254, 616}, layer);
        cityGpu = r.lastLayerOnGpu();
        cityClock = clock;
        cityAngle = angle;
        cityScale = scale;
        night = dusk;
        lastSerial = g.serial;
    }
    r.image("city-view", scene);
    return projections;
}
} // namespace rich
