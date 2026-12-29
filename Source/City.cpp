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
    if (id == bayMap) {
        transitEnabled = true;
        mode = std::max(mode, 1);
    }
    routePlan = RoutePlan::standard(int(maps[id].size()));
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
        decodePlan(be::readFile(path, 2048), route, blueprint, routePlan);
    } catch (const std::exception&) {
        saveFailed = true;
    }
}
void Table::storeMap() {
    if (file.empty() || !Game(1, route).setLayout(blueprint)) return;
    const auto data = encodePlan(route, blueprint, routePlan);
    try {
        be::writeFileReplacing(file.parent_path() / ("route-" + std::to_string(route) + ".txt"), data);
    } catch (const std::exception&) {
        saveFailed = true;
    }
}

void Table::editorView() {
    panel({73, 42, 1254, 808}, tr("自定义路线", "Route editor"), Pin);
    const auto tiles = maps[route];
    button({904, 65, 218, 44}, tr("站点位置", "Stations"), EditRoutes, editSide == 1 ? gold : ice, true, 1, 18);
    button({456, 65, 201, 44}, tr("城市位置", "Cities"), EditRoutes, editSide < 0 ? gold : ice, true, -1, 18);
    button({670, 65, 217, 44}, tr("道路与规则", "Roads & rules"), EditRoutes, editSide == 0 ? gold : ice, true, 0,
           18);
    if (editSide == 1) {
        editStations();
        return;
    }
    if (editSide >= 0) {
        editRoutes();
        return;
    }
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
        text(tile.name(g.english), b.x + 72, b.y + b.h * .69f, 20, movable ? ink : grey, .5f, 132);
    }
    button({110, 737, 235, 65}, tr("复制地图码", "Copy map code"), ShareMap, white, true, 0, 19);
    button({363, 737, 224, 65}, tr("导入地图码", "Paste map"), PasteMap, white, true, 0, 19);
    if (!editorNotice.empty()) text(editorNotice, 700, 822, 15, green, .5f, 1040);
    button({723, 737, 253, 65}, tr("恢复默认", "Restore default"), ResetLayout, ice);
    button({1004, 737, 283, 65}, tr("完成", "Done"), Close);
}

void Table::saveView() {
    if (file.empty()) return;
    constexpr const char* modes[]{"3D", "Free", "Map"};
    try {
        be::writeFileReplacing(file.parent_path() / "view.txt",
                               std::string(modes[initialCamera]) + (highQuality ? " HQ" : " Std"));
    } catch (const std::exception&) {
        saveFailed = true;
    }
}
void Table::cameraMode(int id) {
    director.follow = id == 0;
    director.strategy = id == 2;
    director.selected = -1;
    director.magnification = 1;
    dragX = -1;
    if (id == 1) director.rig.goal = director.rig.current;
    if (id == 0) director.rig.goal.yaw = -.47f;
    buttons.reset();
}
void Table::toggleCity() {
    cameraMode((camera() + 1) % 3);
    if (!replaying()) {
        initialCamera = camera();
        saveView();
    }
}
void Table::pan(Point delta) {
    if (page() == Page::Board && !replaying()) director.pan({delta.x, delta.y});
}
void Table::cityFocus(int index) {
    director.selected = index;
    if (index < 0 || index >= g.size()) return;
    sound(Cue::Select, .68f);
    if (director.strategy && !deciding()) {
        selected = index;
        show(Page::Info);
    }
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
    box({10, 10, f.wide ? 1016.f : 880.f, 882}, 26, navy);
    r.gradient({18, 18, f.wide ? 1000.f : 864.f, 864}, water(0x14265a, 0x4ec7e9), water(0x16649a, 0x9cefdc));
    for (int i = 0; i < 76; ++i) {
        const float a = i * 1.714f + cityClock * .9f;
        float x = 28 + std::fmod(782.f + cityClock * 3.73f + i * 53.25f, 795.f);
        float y = 37 + std::fmod(i * 135.77f, 822.f) + 2 * std::sin(a);
        box({x, y, 13 + float(i % 11) * 2.1f, 3.2f}, 2, rgb(0xffffff, uint8_t(77 + 44 * std::sin(a))));
        if (i % 5 == 0) icon(Spark, x + 21, y - 7, 10 + 4 * std::sin(a), 0, rgb(0xfffdeb, 164));
    }
    director.frame.preview = previewRoute;
    if (f.subterranean) r.gradient({18, 18, f.wide ? 1000.f : 864.f, 864}, rgb(0x0d1b38), rgb(0x185570));
    models.city(r, g, f);
    if (!f.subterranean) cityWeather();
    auto project = [&](glm::vec3 p) {
        auto q = f.view.project(p);
        return Point{q.x, q.y};
    };
    const Rect safe{56, 128, f.wide ? 916.f : 782.f, f.wide ? 600.f : 529.f};
    const bool dice = g.phase == Phase::Rolled || g.phase == Phase::Rolling;
    int pointed =
        page() == Page::Board && !replaying() && safe.contains(mouse) ? director.pick(g, {mouse.x, mouse.y}) : -1;
    if (director.selected >= 0) pointed = director.selected;
    if (pointed >= g.size()) pointed = -1;
    if (!dice && !f.strategic && !g.inTransit()) {
        for (int i = 0; i < g.size(); ++i) {
            const bool focus = i == pointed;
            const auto q = project(plotPoint(i, g.size()) + glm::vec3(0, .33f, 0));
            if (!safe.contains(q) || focus) continue;
            if (g.city(i) && !g.traffic() && f.overview && director.magnification >= .95f) {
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
            icon(Dot, driver.x, driver.y - 22 + bounce, 42, 0, team[g.color(g.turn)]);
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
            const auto pos = plotCenter(pointed);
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
    if (!dice && !g.inTransit()) transitLabels();
    if (g.inTransit()) {
        const int from = g.phase == Phase::Flying ? g.current().boarding : g.position();
        box({153, 116, 594, 86}, 20, rgb(0x0a2440, 236));
        const auto c = g.journey.ride == Ride::Boat ? gold
                       : g.phase == Phase::Flying   ? rgb(0xf2cbff)
                                                    : rgb(0x59e7ee);
        text(hubName(from), 179, 144, 18, white, 0, 220);
        text(services[int(g.journey.ride)](g.english), 450, 144, 18, c, .5f, 111);
        text(hubName(g.nextSpace()), 720, 144, 18, white, 1, 214);
        box({186, 176, 526, 6}, 3, grey);
        const float pct = std::clamp(f.movement, 0.f, 1.f);
        if (pct > .002f) box({186, 176, 526 * pct, 6}, 3, c);
        icon(Dot, 186, 179, 14, 0, c);
        icon(Dot, 712, 179, 14, 0, white);
        icon(Dot, 186 + 526 * pct, 179, 23, 0, c);
        icon(Arrow, 186 + 526 * pct, 179, 14, 0, ink);
    }
    const auto tint = team[g.color(g.turn)];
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
        button({479, 40, 125, 50}, tr("房间", "Room"), Rooms, paper, true, 0, 17);
        button({616, 40, 245, 50},
               camera() == 2   ? tr("策略俯视  C", "Strategy   C")
               : camera() == 1 ? tr("自由视角  C", "Free   C")
                               : tr("电影跟随  C", "Follow   C"),
               CityView, ink, true, 0, 17);
        if ((g.on(Module::Transport) || g.on(Module::Districts)) && !deciding() && !g.inTransit()) {
            button({258, 116, 168, 39},
                   g.on(Module::Transport) ? tr("交通中心  Y", "Transport  Y")
                                           : tr("城区经济  Y", "Districts  Y"),
                   Travel, gold, true, 0, 16);
            const auto& player = g.players[self()];
            const auto& cargo = player.cargo;
            if (cargo.type >= 0 || player.boarding >= 0) {
                const auto label = cargo.type >= 0 ? tr("送到 ", "To ") + tileName(cargo.goal) + "  " +
                                                         number(cargo.remaining) + tr(" 回合", " turns")
                                                   : tr("登机资格已就绪", "Boarding pass ready");
                button({443, 116, 296, 39}, label, Travel, green, true, 0, 16);
            }
        }
        button({f.wide ? 933.f : 804.f, 261, 57, 52}, "+", CityZoom, paper, true, 1, 26);
        button({f.wide ? 933.f : 804.f, 326, 57, 52}, "-", CityZoom, paper, true, -1, 26);
        button({f.wide ? 933.f : 804.f, 459, 57, 46}, highQuality ? tr("精细", "HQ") : tr("标准", "Std"), Quality,
               highQuality ? gold : paper, true, 0, 15);
        button({f.wide ? 933.f : 804.f, 391, 57, 54}, tr("复位", "Reset"), OrbitHome, paper, true, 0, 15);
        if (!director.strategy && !deciding()) button({36, 284, 54, 53}, "<", RotateCity, paper, true, -1);
        if (!director.strategy && !deciding()) button({36, 352, 54, 53}, ">", RotateCity, paper, true, 1);
        if (g.on(Module::Economy) && !g.inTransit()) {
            button({36, 116, 209, 39}, std::string(headlines[g.news](g.english)) + "   >", ReadNews, ink, true, 0,
                   16);
        }
    }
    if (!deciding() || replaying()) cityPanel();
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
    const int target = g.destination();
    const bool wait = current.prison || current.rest;
    std::string upper = tileName(g.position()) + "    " + std::string(routes[g.map](g.english)), main;
    switch (phase) {
    case Phase::Ready:
        upper = name(g.turn) + tr(" 停在", " at ") + tileName(g.position());
        if (g.traffic()) upper += "    " + std::string(districts[g.journey.map->region(g.position())](g.english));
        main = wait       ? current.prison ? tr("服刑剩余 ", "Jail turns  ") + number(current.prison)
                                           : tr("停车休息", "Resting")
                     : g.guided ? tr("已指定 ", "Set to ") + number(g.guided) + tr(" 步", " steps")
               : active   ? tr("轮到你了", "Your turn")
                          : name(g.turn) + tr(" 准备出发", " is ready");
        break;
    case Phase::Rolling: main = tr("掷骰中…", "Rolling…"); break;
    case Phase::Rolled:
        upper = name(g.turn) + tr(" 掷出  ", " rolled  ") + number(g.dice[0]) + " + " + number(g.dice[1]);
        main = tr("前进 ", "Move ") + number(g.steps) +
               (g.traffic() ? tr(" 格   主路到", "   via road to ") : tr(" 格，前往", " spaces to ")) +
               tileName(target);
        break;
    case Phase::Flying:
        upper = tr("空中航线  ", "Flight  ") + hubName(g.current().boarding);
        main = tr("飞往 ", "Flying to ") + hubName(g.nextSpace());
        break;
    case Phase::Junction: main = tr("选择路线", "Choose a route"); break;
    case Phase::Dock: main = tr("港口货运", "Freight desk"); break;
    case Phase::Walking:
        if (g.inTransit()) {
            upper = std::string(services[int(g.journey.ride)](g.english)) + tr("    目的地  ", "   To  ") +
                    hubName(g.nextSpace());
            main = g.journey.ride == Ride::Boat  ? tr("渡轮航行中", "Crossing the bay")
                   : elapsed < .85f              ? tr("列车进站", "Boarding")
                   : elapsed > duration() * .78f ? tr("抵达站台", "Arriving")
                                                 : tr("地铁行驶中", "In the tunnel");
            break;
        }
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
    const bool simple = g.modern && !replaying();
    float base = simple ? 741.f : replaying() ? 738.f : 676.f;
    if (simple && buying) {
        Game preview = g;
        auto& deed = preview.deeds[g.position()];
        deed.owner = g.turn;
        if (upgrade && deed.upgradable()) ++deed.level;
        const auto cost = g.priceToBuild(g.position());
        upper = tileName(g.position()) + "   " + tr("花费 ", "Cost ") + cash(cost) + "   " +
                tr("租金 ", "Rent ") + cash(preview.rent(g.position()));
        main = tr("余额  ", "Balance  ") + cash(current.cash - cost);
        if (!g.canBuy()) main = tr("现金不足，可以放弃", "Low funds. You can pass.");
        const int left = g.missing(g.position(), g.turn);
        auto message = left ? tr("集齐同色地块，租金增加 25%", "Collect the set for 25% more rent")
                            : tr("集齐同色街区，租金已含 25% 加成", "Full set. Includes a 25% rent bonus");
        if (left == 1)
            for (int j = 0; j < g.size(); ++j)
                if (j != g.position() && g.setId(j) == g.setId(g.position()) && g.deeds[j].owner != g.turn) {
                    message = tr("还差 ", "Also collect ") + tileName(j) +
                              tr("，集齐后租金增加 25%", " for 25% more rent");
                    break;
                }
        box({38, 677, 823, 50}, 18, ink);
        icon(Dot, 73, 702, 26, 0, team[g.setId(g.position()) % 8]);
        text(tr("街区 ", "Set ") + number(g.setId(g.position()) + 1) + "    " + message, 102, 702, 20, paper, 0,
             738);
    }
    frame({36, base, 827, 112}, 26, paper, 5);
    icon(Dot, 98, base + 54, 78, 0, team[g.color(id)]);
    face(id, 98, base + 51, 84);
    float limit = buying ? 348.f : active || canSkip ? 424.f : 664.f;
    text(upper, 151, base + 30, 18, grey, 0, limit);
    text(main, 151, base + 71, 26, ink, 0, limit);
    if (replaying()) return;
    if (active) {
        if (g.traffic() && current.boarding >= 0 && !current.prison && !current.rest && !g.journey.used)
            button({447, base + 27, 155, 57}, tr("乘机", "Fly"), Travel, ice, true, 1, 18);
        if (current.prison && current.keys)
            button({457, base + 27, 144, 57}, tr("出狱卡", "Use pass"), Unlock, ice, true, 0, 18);
        button({620, base + 20, 218, 70}, wait ? tr("跳过回合", "Skip turn") : tr("掷骰子", "Roll dice"), Roll,
               gold, true, 0, 26);
    } else if (buying) {
        button({511, base + 26, 136, 60},
               !upgrade && g.on(Module::Auctions) ? tr("拍卖", "Auction") : tr("放弃", "Pass"), Pass, ice, true,
               0, 19);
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
        if (elapsed > .03f)
            box({157, base + 94, 427 * std::min(1.f, elapsed / duration()), 5}, 2, team[g.color(id)]);
    }
    if (simple) {
        button({883, base + 3, 112, 47}, tr("帮助", "Help"), HowTo, ice, true, currentTopic(), 18);
        button({883, base + 62, 112, 47}, tr("更多", "More"), Shelf, white, true, 0, 18);
        return;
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
