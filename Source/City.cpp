#include "Table.hpp"
#include "Renderer/Daylight.hpp"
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

void Table::saveView() {
    if (file.empty()) return;
    try {
        be::writeFileReplacing(file.parent_path() / "view.txt",
                               std::string(preferCity ? "3D" : "2D") + (highQuality ? " HQ" : " Std"));
    } catch (const std::exception&) {
        saveFailed = true;
    }
}
void Table::toggleCity() {
    cityMode = !cityMode;
    if (!replaying()) {
        preferCity = cityMode;
        saveView();
    }
    buttons.reset();
    dragX = -1;
    if (cityMode) {
        director.reset();
        director.update(g, 0, cityClock, elapsed / duration(), animation.value(1), turnTime, buildPlot, buildTime,
                        false);
    } else if (audio)
        audio->flat();
}
void Table::pan(Point delta) {
    if (cityMode && page() == Page::Board && !replaying()) director.pan({delta.x, delta.y});
}
void Table::cityFocus(int index) {
    director.selected = index;
    if (index < 0 || index >= g.size()) return;
    sound(Cue::Select, .68f);
}
void Table::cityWeather() {
    const auto& f = director.frame;
    const bool snow = f.conditions == Conditions::Snow;
    const bool rain = f.conditions == Conditions::Rain;
    if (!rain && !snow) return;
    for (int i = 0; i < (rain ? 136 : 83); ++i) {
        const float t = std::fmod(i * .7213f + cityClock * (rain ? 1.26f : .19f), 1.f);
        const float x =
            31 + std::fmod(880.f + i * 63.354f - t * (rain ? 126.f : 21.f) + std::sin(6 * t + i) * 9, 831.f);
        const float y = 28 + 837 * t;
        if (snow)
            icon(Dot, x, y, 3.f + i % 5, 0, rgb(0xf6fffe, 182));
        else
            r.line({x, y}, {x - 2, y + 13}, rgb(0xc2edff, 129));
    }
}
void Table::cityView() {
    const auto& f = director.frame;
    const auto daylight = be::daylight(f.hour);
    const auto water = [&](unsigned a, unsigned b) {
        const auto u = rgb(a), v = rgb(b);
        const auto channel = [&](uint8_t x, uint8_t y) {
            return uint8_t(std::lerp(float(x), float(y), daylight.day));
        };
        return Color{channel(u.r, v.r), channel(u.g, v.g), channel(u.b, v.b), 255};
    };
    box({10, 10, 880, 882}, 26, navy);
    r.gradient({18, 18, 864, 864}, water(0x14265a, 0x4ec7e9), water(0x16649a, 0x9cefdc));
    for (int i = 0; i < 76; ++i) {
        const float a = i * 1.714f + cityClock * .9f;
        float x = 28 + std::fmod(782.f + cityClock * 3.73f + i * 53.25f, 795.f);
        float y = 37 + std::fmod(i * 135.77f, 822.f) + 2 * std::sin(a);
        box({x, y, 13 + float(i % 11) * 2.1f, 3.2f}, 2, rgb(0xffffff, uint8_t(77 + 44 * std::sin(a))));
        if (i % 5 == 0) icon(Spark, x + 21, y - 7, 10 + 4 * std::sin(a), 0, rgb(0xfffdeb, 164));
    }
    models.city(r, g, f);
    cityWeather();
    auto project = [&](glm::vec3 p) {
        auto q = f.view.project(p);
        return Point{q.x, q.y};
    };
    const Rect safe{56, 128, 782, 529};
    const bool dice = g.phase == Phase::Rolled || g.phase == Phase::Rolling;
    int pointed =
        page() == Page::Board && !replaying() && safe.contains(mouse) ? director.pick(g, {mouse.x, mouse.y}) : -1;
    if (director.selected >= 0) pointed = director.selected;
    if (pointed >= g.size()) pointed = -1;
    if (!dice) {
        for (int i = 0; i < g.size(); ++i) {
            const bool focus = i == pointed;
            const auto q = project(plotPoint(i, g.size()) + glm::vec3(0, .33f, 0));
            if (!safe.contains(q) || focus) continue;
            if (g.city(i) && f.overview && director.magnification >= .95f) {
                const auto namePos = project(plotPoint(i, g.size(), 8.21f) + glm::vec3(0, .39f, 0));
                const auto badge = project(f.driver + glm::vec3(0, 1.56f, 0));
                if (Rect{60, 120, 724, 538}.contains(namePos) &&
                    std::hypot(namePos.x - badge.x, namePos.y - badge.y + 22) > 61.f) {
                    const float w = g.english ? 68.f : 44.f;
                    box({namePos.x - w / 2, namePos.y - 10, w, 20}, 8, rgb(0x0d2945, 224));
                    text(tileName(i), namePos.x, namePos.y - 1, 14, paper, .5f, w - 6);
                }
            }
            if (!g.city(i)) {
                icon(Dot, q.x, q.y, 28, 0, navy);
                icon(symbolFor(g.tiles[i].kind), q.x, q.y, 23);
            }
        }
        const auto driver = project(f.driver + glm::vec3(0, 1.56f, 0));
        if (safe.contains(driver) &&
            (f.overview || !director.follow || g.phase == Phase::Ready || g.phase == Phase::Trading)) {
            const float bounce = std::sin(cityClock * 4) * 3;
            icon(Dot, driver.x, driver.y - 22 + bounce, 48, 0, navy);
            icon(Dot, driver.x, driver.y - 22 + bounce, 42, 0, team[g.turn]);
            face(g.turn, driver.x, driver.y - 26 + bounce, 46);
            r.triangle({driver.x - 7, driver.y - 4 + bounce}, {driver.x + 7, driver.y - 4 + bounce},
                       {driver.x, driver.y + 7 + bounce}, navy);
        }
        if (f.building >= 0 && f.construction < 1) {
            const auto q = project(plotPoint(f.building, g.size()) + glm::vec3(0, 1.28f, 0));
            if (safe.contains(q)) particles(q, (f.construction - .29f) * 1.5f, 27);
        }
        if (g.phase == Phase::Ending && g.log.back().type == Event::BidWon) {
            icon(Crown, 450, 158, 67 * animation.value(3, 1), -8);
            particles({401, 192}, f.progress * 1.45f, 18);
            particles({499, 192}, f.progress * 1.45f, 18);
        }
        if (pointed >= 0) {
            const auto& d = g.deeds[pointed];
            const auto pos = project(plotPoint(pointed, g.size()) + glm::vec3(0, .42f, 0));
            if (safe.contains(pos)) {
                const float x = std::clamp(pos.x, 182.f, 718.f), y = std::clamp(pos.y - 75, 158.f, 571.f);
                const Rect label{x - 114, y - 29, 228, 63};
                box(label, 17, rgb(0x0c203c, 244));
                if (!replaying()) hit(label, Inspect, pointed);
                text(tileName(pointed) + "   >", x, y - 11, 17, gold, .5f, 206);
                auto value = g.city(pointed)
                                 ? d.owner < 0
                                       ? tr("地价  ", "Price  ") + cash(g.tiles[pointed].price)
                                       : name(d.owner) + "   " + tr("租金  ", "Rent  ") + cash(g.rent(pointed))
                                 : tr("查看详情", "Details");
                text(value, x, y + 14, 16, white, .5f, 205);
            }
        }
    }
    const auto tint = team[g.turn];
    frame({33, 32, 268, 70}, 23, paper, 4, tint);
    face(g.turn, 74, 61, 77);
    text(name(g.turn), 112, 51, 20, tint, 0, 160);
    text(observer()        ? tr("正在观战", "Spectating")
         : replaying()     ? tr("对局回放", "Replay")
         : mine()          ? tr("你的回合", "Your turn")
         : g.current().bot ? tr("电脑行动", "AI turn")
                           : tr("正在行动", "Playing"),
         112, 81, 16, grey, 0, 158);
    if (!replaying()) {
        const Label skies[]{
            {"自动昼夜", "Auto sky"}, {"晴天", "Day"}, {"夜景", "Night"}, {"阵雨", "Rain"}, {"飘雪", "Snow"}};
        button({319, 40, 148, 50}, skies[int(director.weather)](g.english), Daylight, paper, true, 0, 17);
        button({479, 40, 125, 50}, director.follow ? tr("跟随", "Follow") : tr("自由", "Free"), FollowCity,
               director.follow ? gold : paper, true, 0, 18);
        button({616, 40, 116, 50}, tr("房间", "Room"), Rooms, paper, true, 0, 17);
        button({744, 40, 117, 50}, tr("2D 棋盘", "2D board"), CityView, ink, true, 0, 17);
        button({804, 261, 57, 52}, "+", CityZoom, paper, true, 1, 26);
        button({804, 326, 57, 52}, "-", CityZoom, paper, true, -1, 26);
        button({804, 459, 57, 46}, highQuality ? tr("精细", "HQ") : tr("标准", "Std"), Quality,
               highQuality ? gold : paper, true, 0, 15);
        button({804, 391, 57, 54}, tr("复位", "Reset"), OrbitHome, paper, true, 0, 15);
        button({36, 284, 54, 53}, "<", RotateCity, paper, true, -1);
        button({36, 352, 54, 53}, ">", RotateCity, paper, true, 1);
        if (g.advanced) {
            button({36, 116, 209, 39}, std::string(headlines[g.news](g.english)) + "   >", ReadNews, ink, true, 0,
                   16);
        }
    }
    cityPanel();
}
void Table::cityPanel() {
    const auto phase = g.phase;
    const auto& current = g.current();
    const bool active = mine() && phase == Phase::Ready;
    const bool buying = phase == Phase::Offer && mine();
    const bool upgrade = g.deeds[g.position()].owner == g.turn;
    const bool canSkip = canStep() && (!online() || lan.owner()) && !replaying();
    const auto last = g.log.back();
    const int id = phase == Phase::Ending && last.type == Event::BidWon ? last.player : g.turn;
    const int target = (g.position() + g.steps) % g.size();
    const bool wait = current.prison || current.rest;
    std::string upper = tileName(g.position()) + "    " + std::string(routes[g.map](g.english)), main;
    switch (phase) {
    case Phase::Ready:
        upper = name(g.turn) + tr(" 停在", " at ") + tileName(g.position());
        main = wait       ? current.prison ? tr("服刑剩余 ", "Jail turns  ") + number(current.prison)
                                           : tr("停车休息", "Resting")
                     : g.guided ? tr("已指定 ", "Set to ") + number(g.guided) + tr(" 步", " steps")
               : active   ? tr("轮到你了", "Your turn")
                          : name(g.turn) + tr(" 准备出发", " is ready");
        break;
    case Phase::Rolling: main = tr("掷骰中…", "Rolling…"); break;
    case Phase::Rolled:
        upper = name(g.turn) + tr(" 掷出  ", " rolled  ") + number(g.dice[0]) + " + " + number(g.dice[1]);
        main = tr("前进 ", "Move ") + number(g.steps) + tr(" 格，前往", " spaces to ") + tileName(target);
        break;
    case Phase::Walking:
        upper = tr("目的地  ", "Destination  ") + tileName(target);
        main = tr("还剩 ", "Remaining  ") + number(g.steps) + tr(" 格", " spaces");
        break;
    case Phase::Arrived:
        main = name(g.turn) + tr(" 抵达", " arrived in ") + tileName(g.position());
        if (g.city(g.position()))
            upper = (g.deeds[g.position()].owner < 0 ? tr("地价  ", "Price  ") + cash(g.tiles[g.position()].price)
                                                     : tr("租金  ", "Rent  ") + cash(g.rent(g.position())));
        break;
    case Phase::Offer:
        upper = tileName(g.position()) + "   " + cash(g.priceToBuild(g.position())) + "    " +
                tr("租金 ", "Rent ") + cash(g.rent(g.position()) * (upgrade ? 3 : 1));
        main = buying ? upgrade ? tr("升级这座建筑？", "Upgrade this property?")
                                : tr("买下这座城市？", "Buy this property?")
                      : name(g.turn) + tr(" 正在考虑", " is thinking…");
        break;
    case Phase::Trading:
        upper = name(g.turn) + tr(" 调整资产", " manages assets");
        main = caption(last);
        break;
    case Phase::Ending:
        upper = last.type == Event::BidWon ? tr("拍卖成交", "Auction closed") : tr("回合结算", "Turn result");
        main = caption(last);
        break;
    case Phase::Defense: main = tr("正在选择租金减免", "Choosing rent protection"); break;
    case Phase::Lottery: main = tr("正在选号", "Choosing lottery numbers"); break;
    case Phase::Debt: main = tr("正在偿债", "Handling debt"); break;
    default: main = caption(last); break;
    }
    float base = replaying() ? 738.f : 676.f;
    frame({36, base, 827, 112}, 26, paper, 5);
    icon(Dot, 98, base + 54, 78, 0, team[id]);
    face(id, 98, base + 51, 84);
    float limit = buying ? 348.f : active || canSkip ? 424.f : 664.f;
    text(upper, 151, base + 30, 18, grey, 0, limit);
    text(main, 151, base + 71, 26, ink, 0, limit);
    if (replaying()) return;
    if (active) {
        if (current.prison && current.keys)
            button({457, base + 27, 144, 57}, tr("出狱卡", "Use pass"), Unlock, ice, true, 0, 18);
        button({620, base + 20, 218, 70}, wait ? tr("跳过回合", "Skip turn") : tr("掷骰子", "Roll dice"), Roll,
               gold, true, 0, 26);
    } else if (buying) {
        button({511, base + 26, 136, 60}, !upgrade && g.advanced ? tr("拍卖", "Auction") : tr("放弃", "Pass"),
               Pass, ice, true, 0, 19);
        button({662, base + 26, 173, 60},
               !g.canBuy() ? tr("现金不足", "Low funds")
               : upgrade   ? tr("升级", "Upgrade")
                           : tr("买地", "Buy"),
               Buy, gold, g.canBuy(), 0, 22);
    } else if (canSkip)
        button({617, base + 28, 217, 55},
               manual() ? tr("下一步   空格", "Next   Space") : tr("跳过等待", "Continue"), Proceed,
               manual() ? gold : ice, true, 0, 18);
    if (g.automatic() && !manual()) {
        box({157, base + 94, 427, 5}, 2, ice);
        if (elapsed > .03f) box({157, base + 94, 427 * std::min(1.f, elapsed / duration()), 5}, 2, team[id]);
    }
    if (g.advanced) {
        button({39, 808, 183, 50}, tr("道具   B", "Items   B"), Store, paper, true, 0, 18);
        button({234, 808, 183, 50}, tr("交易   T", "Deal   T"), Barter, paper, active && !g.offered, 0, 18);
        button({429, 808, 183, 50}, tr("经营   D", "Develop   D"), Develop, paper, true, 0, 18);
    } else
        text(tr("左键旋转    右键平移    滚轮缩放", "Drag to orbit   Right drag to pan   Scroll to zoom"), 326,
             830, 19, navy, .5f, 550);
    button({626, 808, 233, 50},
           online() ? (smart ? tr("AI 简看", "Brief AI") : tr("AI 全程", "Full AI"))
                    : tr("对局回放   V", "Replay   V"),
           online() ? SmartView : Replay, navy, online() ? lan.owner() : tape.size() > 1, 0, 18);
}
} // namespace rich
