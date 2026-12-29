#include "Table.hpp"
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <cmath>

namespace rich {
using enum Action;
void Models::exhibit(be::Renderer2D& canvasRenderer, be::Rect2D viewport, int id, bool architecture, int level,
                     float angle, float clock, bool night, bool high) {
    using namespace glm;
    be::scene::Stage sample;
    if (architecture) {
        const float center = .58f + .18f * level;
        auto pivot = rotate(translate(mat4(1), vec3(0, -center, 0)), angle, vec3(0, 1, 0));
        harbor.lot(sample, pivot, Use(id), level, 1, night ? 1.f : 0.f);
    } else {
        harbor.driver(sample, id, {0, -.85f, 0}, angle, 1, 0, clock, 0, -.50f + .14f * std::sin(clock * 1.07f),
                      night, false);
    }
    const float h = architecture ? 1.27f + .147f * level + (id == int(Use::Landmark) ? .24f : 0.f)
                                 : (id == 3 ? 1.47f : 1.34f);
    const float w = h * viewport.w / viewport.h;
    be::Layer3D layer{sample.models(true)};
    layer.eye = {0, architecture ? 3.15f : 1.75f, 7};
    layer.viewProjection = orthoRH_ZO(-w, w, -h, h, .05f, 20.f) * lookAtRH(layer.eye, vec3(0), vec3(0, 1, 0));
    layer.toLight = {-.6f, .92f, .6f};
    layer.preferGpu = true;
    layer.shadowRadius = 3;
    layer.antialias = true;
    layer.shadowCenter = {0, 0, 0};
    layer.ambient = night ? vec3(.23f, .26f, .46f) : vec3(.54f, .56f, .68f);
    layer.light = night ? vec3(.54f, .61f, .74f) : vec3(.91f, .85f, .8f);
    canvasRenderer.render3D("exhibit", high ? be::Extent{1008, 820} : be::Extent{819, 666}, layer);
    canvasRenderer.image("exhibit", viewport);
}
void Table::collection() {
    panel({127, 51, 1146, 798}, tr("城市图鉴", "City collection"), Car);
    button({726, 72, 203, 47}, tr("角色座驾", "Drivers"), CollectionMode, architecture ? ice : gold, true, 0, 19);
    button({942, 72, 190, 47}, tr("地产建筑", "Properties"), CollectionMode, architecture ? gold : ice, true, 1,
           19);
    constexpr Label cars[]{{"海湾跑车", "Bayside racer"},  {"绅士巡游车", "Grand tourer"},
                           {"青柠越野车", "Lime buggy"},   {"紫电方程式", "Violet racer"},
                           {"烈焰肌肉车", "Ember coupe"},  {"旅行皮卡", "Explorer"},
                           {"蜜桃敞篷车", "Peach cabrio"}, {"山地越野车", "Summit truck"}};
    box({167, 191, 607, 494}, 29, nightPreview ? rgb(0x172e52) : rgb(0xccece9));
    for (int i = 0; i < 20; ++i) {
        const float x = 201.f + (i * 193) % 536, y = 221.f + (i * 151) % 435;
        icon(Spark, x, y, 9.f + 4 * std::sin(time * 2 + i), 0, nightPreview ? gold : white);
    }
    for (int i = 0; i < 4; ++i)
        box({305.f + 19 * i, 571.f + 9 * i, 333.f - 38 * i, 41.f - 6 * i}, 18, rgb(0x123655, 20));
    models.exhibit(r, {167, 191 + slide, 607, 494}, specimen, architecture, sampleLevel,
                   azimuth + .14f * std::sin(time * .97f), time, nightPreview, highQuality);
    text(tr("拖动旋转     左右键切换", "Drag to rotate     Arrow keys to browse"), 470, 652, 17,
         nightPreview ? ice : grey);
    const auto captionText =
        architecture ? std::string(developments[specimen].name(g.english))
                     : std::string(actors[specimen](g.english)) + "   " + std::string(cars[specimen](g.english));
    text(captionText, 823, 226, 29, ink, 0, 395);
    text(architecture ? developments[specimen].description(g.english) : perks[specimen](g.english), 823, 284, 19,
         green, 0, 393);
    const int count = architecture ? 6 : 8;
    for (int i = 0; i < count; ++i) {
        const float x = 817.f + i % 2 * 211, y = 332.f + i / 2 * 87;
        button({x, y, 192, 67}, architecture ? developments[i].name(g.english) : actors[i](g.english),
               CollectionItem, i == specimen ? (architecture ? gold : team[i]) : white, true, i, 19);
    }
    if (architecture) {
        button({824, 597, 84, 59}, "-", CollectionLevel, ice, sampleLevel > 0, -1);
        text("Lv. " + number(sampleLevel), 1018, 626, 22);
        button({1125, 597, 84, 59}, "+", CollectionLevel, ice, sampleLevel < maxLevel, 1);
    }
    button({170, 726, 196, 63}, nightPreview ? tr("白天   W", "Day   W") : tr("夜景   W", "Night   W"),
           CollectionLight, nightPreview ? gold : ink, true, 0, 19);
    button({383, 726, 175, 63}, "<", CollectionItem, ice, true, (specimen + count - 1) % count);
    button({572, 726, 201, 63}, ">", CollectionItem, ice, true, (specimen + 1) % count);
    button({818, 726, 402, 63}, tr("返回主菜单", "Main menu"), Close, gold);
}
} // namespace rich
