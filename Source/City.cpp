#include "Table.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <sstream>

namespace rich {
using enum Action;
void Table::selectMap(int id) {
    route = id;
    swapFrom = -1;
    blueprint.resize(maps[route].size());
    std::iota(blueprint.begin(), blueprint.end(), 0);
    loadMap();
}

void Table::loadMap() {
    if (file.empty()) return;
    const auto path = file.parent_path() / ("route-" + std::to_string(route) + ".txt");
    try {
        if (!fs::exists(path)) return;
        std::istringstream stream(be::readFile(path, 2048));
        auto slots = blueprint;
        for (int& i : slots)
            if (!(stream >> i)) return;
        std::string extra;
        if (!(stream >> extra) && Game(1, route).setLayout(slots)) blueprint = std::move(slots);
    } catch (const std::exception&) {
        saveFailed = true;
    }
}
void Table::storeMap() {
    if (file.empty() || !Game(1, route).setLayout(blueprint)) return;
    std::ostringstream data;
    for (int slot : blueprint) data << slot << ' ';
    try {
        be::writeFileReplacing(file.parent_path() / ("route-" + std::to_string(route) + ".txt"), data.str());
    } catch (const std::exception&) {
        saveFailed = true;
    }
}

void Table::editorView() {
    panel({73, 42, 1254, 808}, tr("自定义路线", "Route editor"), Pin);
    const auto tiles = maps[route];
    text(routes[route](g.english), 1154, 86, 24, green, 1);
    text(swapFrom < 0 ? tr("依次点选两座城市，交换它们的位置。特殊格固定。",
                           "Select two cities to swap their positions. Special spaces stay in place.")
                      : tr("已选  ", "Selected  ") + std::string(tiles[blueprint[swapFrom]].name(g.english)) +
                            tr("     请选择另一座城市", "     Select another city"),
         700, 158, 21, ink);
    const int rows = (int(tiles.size()) + 7) / 8;
    const float gap = 510.f / rows;
    for (int i = 0; i < int(tiles.size()); ++i) {
        const auto& tile = tiles[blueprint[i]];
        Rect b{106.f + (i % 8) * 149, 199.f + (i / 8) * gap, 144, gap - 8};
        const bool movable = tile.kind == Kind::City;
        const bool selectedSlot = swapFrom == i;
        const auto color = team[i / (int(tiles.size()) / 4)];
        if (movable) hit(b, LayoutCell, i);
        box(b, 14, selectedSlot ? gold : movable ? (hot(b) ? ice : rgb(0xe7f0f5)) : rgb(0xd9e1e4));
        box({b.x + 10, b.y + 9, 37, 24}, 10, movable ? color : grey);
        text(number(i + 1), b.x + 28, b.y + 20, 15, white);
        if (movable)
            text(cash(tile.price), b.x + 130, b.y + 21, 15, grey, 1);
        else
            icon(symbolFor(tile.kind), b.x + 113, b.y + 22, 28);
        text(tile.name(g.english), b.x + 72, b.y + b.h * .64f, 21, movable ? ink : grey, .5f, 132);
    }
    text(tr("关闭时保存，适用于下次单机或房主开局", "Saved on close for solo play and hosting."), 112, 770, 18,
         grey, 0, 524);
    button({723, 737, 253, 65}, tr("恢复默认", "Restore default"), ResetLayout, ice);
    button({1004, 737, 283, 65}, tr("完成", "Done"), Close);
}

void Table::cityView() {
    panel({45, 25, 1310, 840}, tr("城市漫游", "City tour"), House);
    text(std::string(routes[g.map](g.english)) + "     " + tr("第 ", "Day ") + number(g.day) + tr(" 天", ""),
         1228, 69, 22, ink, 1);
    const Rect scene{73, 119, 1254, 616};
    box(scene, 24, dusk ? rgb(0x162852) : rgb(0x9eddff));
    for (int i = 0; i < 21; ++i) {
        const float x = 114 + std::fmod(103.f * i + time * 11, 1170.f), y = 157.f + i * 89 % 537;
        if (dusk)
            icon(Spark, x, y, 8.f + (i * 7) % 12, 0, paper);
        else
            box({x, y, 20.f + (i * 11) % 29, 6}, 3, rgb(0xffffff, 138));
    }
    const auto points =
        models.city(r, g, {scene.x, scene.y + slide, scene.w, scene.h}, cityYaw, zoom, time, dusk);
    float near = 65;
    int focus = focusCity >= 0 ? focusCity : g.position();
    for (int i = 0; i < g.size(); ++i) {
        auto p = points[i];
        if (!scene.contains(p)) continue;
        const float d = std::hypot(mouse.x - p.x, mouse.y - p.y - slide);
        if (d < near) {
            focus = i;
            near = d;
        }
        hit({p.x - 27, p.y - 26, 54, 52}, CityPlot, i);
    }
    const auto& d = g.deeds[focus];
    const auto p = points[focus];
    if (scene.contains(p)) icon(Pin, p.x, p.y - 34 + std::sin(time * 4) * 4, 43);
    box({94, 142, 275, 123}, 19, rgb(0x0c203c, 231));
    text(tileName(focus), 116, 173, 26, gold, 0, 234);
    text(d.owner < 0 ? (g.city(focus) ? tr("待售  ", "For sale  ") + cash(g.tiles[focus].price)
                                      : tr("特殊地块", "Special space"))
                     : name(d.owner) + "    " + std::string(developments[int(d.use)].name(g.english)),
         116, 212, 19, white, 0, 235);
    text(d.owner < 0 ? tr("地块  ", "Space  ") + number(focus + 1) : tr("租金  ", "Rent  ") + cash(g.rent(focus)),
         116, 240, 17, ice, 0);
    text(tr("点击地块，拖动或方向键旋转，滚轮缩放", "Pick a plot. Drag or use arrows to orbit. Scroll to zoom."),
         95, 793, 19, grey, 0, 489);
    button({608, 761, 105, 62}, "<", RotateCity, ice, true, -1);
    button({727, 761, 105, 62}, ">", RotateCity, ice, true, 1);
    button({856, 761, 92, 62}, "-", CityZoom, white, zoom > .65f, -1);
    button({960, 761, 92, 62}, "+", CityZoom, white, zoom < 1.6f, 1);
    button({1075, 761, 226, 62}, dusk ? tr("切换白天", "Daylight") : tr("切换夜景", "Nightfall"), Daylight,
           dusk ? gold : ink);
}
} // namespace rich
