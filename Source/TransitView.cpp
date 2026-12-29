#include "Table.hpp"
#include <algorithm>
#include <cmath>

namespace rich {
using enum Action;
namespace {
constexpr Color routeColors[]{rgb(0xffbb35), rgb(0x10aa78), rgb(0x2896fa),
                              rgb(0xef6449), rgb(0x7051bf), rgb(0x8e5aef)};
constexpr std::string_view codes[]{"", "M", "A", "P", "W", "+"};
constexpr Label alertText[]{
    {"所有公路与空港正常开放", "Regular service on all roads and flights"},
    {"地铁加开一站直达线，票价 $300", "Extra metro stops at the next platform for $300"},
    {"机场营业收入增加，酒店租金提高 25%", "Airport income rises. Hotels charge 25% more."},
    {"轮渡和航班停运，现有货单延长一回合", "Air and ferry routes suspended. Open orders gain a turn."},
    {"一个城区的支路临时关闭，主路照常通行", "One branch is closed today. Main roads remain open."},
    {"展区租金提高 25%", "Rents in the exhibition district rise 25%"},
    {"机票和船票涨价 50%", "Air and ferry fares rise 50%"}};
} // namespace
std::string Table::hubName(int node) const {
    if (node < 0 || node >= g.size()) return {};
    const auto place = g.city(node) ? tileName(node) : std::string(districts[node / (g.size() / 4)](g.english));
    return place + "  " + std::string(facilities[int(g.hub(node))](g.english));
}
void Table::travelKey(SDL_Keycode k) {
    if (!mine()) {
        if ((k == SDLK_SPACE || k == SDLK_RETURN) && canStep()) act(Proceed);
        return;
    }
    const int n = k >= SDLK_1 && k <= SDLK_4 ? int(k - SDLK_1) : -1;
    if (g.phase == Phase::Dock) {
        act(TakeOrder, n);
        return;
    }
    if (g.phase == Phase::Junction) {
        const auto options = g.options();
        if (n < int(options.size())) act(PickRide, int(options[std::max(0, n)].ride));
    }
}
void Table::travelAction(Action action, int value) {
    switch (action) {
    case TrackEdit:
        if (route != bayMap) transitEnabled = !transitEnabled;
        break;
    case Travel:
        if (g.hasPlan()) {
            deskTab = !g.on(Module::Transport) ? 3 : value ? 1 : 0;
            deskPage = 0;
            show(Page::TravelDesk);
        }
        break;
    case DeskTab:
        deskTab = value;
        deskPage = 0;
        break;
    case DeskPage: deskPage = std::max(0, deskPage + value); break;
    case PickRide: submit({Move::Route, value}); break;
    case TakeOrder: submit({Move::Freight, value}); break;
    case TakeFlight: submit({Move::Flight, value}); break;
    case LeaseBid: submit({Move::License, value}); break;
    default: editorAction(action, value); break;
    }
}

void Table::transitLabels() {
    const auto& f = director.frame;
    if (!g.on(Module::Transport) && !f.strategic) return;
    const auto project = [&](int node, float distance, float lift) {
        return glm::vec2(f.view.project(plotPoint(node, g.size(), distance) + glm::vec3(0, lift, 0)));
    };
    be::scene::Labels labels({53, f.wide ? 108.f : 155.f, f.wide ? 870.f : 742.f, f.wide ? 602.f : 506.f});
    const auto tag = [&](glm::vec2 pos, const std::string& line, float width, Color fill, Color fg,
                         int rows = 1) {
        auto area = labels.place(pos, {width, 23}, rows);
        if (!area) return;
        box({area->x, area->y, area->w, area->h}, 9, fill);
        text(line, area->x + width * .5f, area->y + 11, 14, fg, .5f, width - 7);
    };
    if (f.strategic) {
        if (g.on(Module::Transport)) labels.reserve({149, f.wide ? 686.f : 633.f, 584, 31});
        const auto marker = glm::vec2(f.view.project(f.driver + glm::vec3(0, .3f, 0)));
        if (labels.reserve({marker.x - 20, marker.y - 20, 40, 40})) {
            icon(Dot, marker.x, marker.y, 40, 0, team[g.color(g.turn)]);
            face(g.turn, marker.x, marker.y - 2, 40);
        }
        if (g.phase == Phase::Junction) {
            const auto opt = g.options();
            for (int j = 0; j < int(opt.size()); ++j) {
                auto o = opt[j];
                tag(project(o.landing, 7.32f, .31f), number(j + 1) + "  " + tileName(o.landing),
                    g.english ? 96.f : 79.f, routeColors[int(o.ride)], navy, 2);
            }
        }
        const auto cargo = g.players[self()].cargo;
        if (cargo.type >= 0) tag(project(cargo.goal, 7.32f, .34f), tr("交货", "Deliver"), 68, gold, ink);
        for (int i = 0; i < g.size(); ++i) {
            const auto& d = g.deeds[i];
            if (d.owner < 0) continue;
            auto spot = project(i, 7.32f, .29f);
            tag(spot, cash(g.rent(i)), 56, team[g.color(d.owner)], white);
        }
        for (int i = 0; i < g.size(); ++i) {
            if (g.deeds[i].owner >= 0) continue;
            const auto spot = project(i, 7.32f, .29f);
            if (g.city(i))
                tag(spot, tileName(i), g.english ? 61.f : 44.f, navy, paper, 0);
            else if (labels.reserve({spot.x - 11, spot.y - 11, 22, 22}))
                icon(symbolFor(g.tiles[i].kind), spot.x, spot.y, 22);
        }
    }
    if (!g.on(Module::Transport)) return;
    if (!f.strategic && f.overview && g.on(Module::Districts)) {
        for (int k = 0; k < 4; ++k) {
            const int index = k * (g.size() / 4) + (g.map == bayMap ? 6 : g.size() / 8);
            const auto p = project(index, 6.52f, 1.08f);
            tag(p, std::string(districts[k](g.english)) + "  " + number(g.activity(k)), g.english ? 116.f : 95.f,
                ink, gold);
        }
    }
    for (int i = 0; i < g.size(); ++i) {
        const auto hub = g.hub(i);
        if (hub == Hub::None || (hub == Hub::Depot && !g.on(Module::Freight) && !g.on(Module::Licences)) ||
            (hub == Hub::Exchange && !g.on(Module::Licences)))
            continue;
        if (!f.strategic && f.overview && (hub == Hub::Depot || hub == Hub::Exchange)) continue;
        const auto p = project(i, 8.98f, .33f);
        if (!labels.reserve({p.x - 12, p.y - 12, 24, 24})) continue;
        const int owner = g.journey.leases[i].owner;
        icon(Dot, p.x, p.y, 24, 0,
             owner >= 0            ? team[g.color(owner)]
             : hub == Hub::Port    ? rgb(0xb34b23)
             : hub == Hub::Metro   ? rgb(0x1549a1)
             : hub == Hub::Airport ? rgb(0x7241ac)
                                   : ink);
        text(codes[int(hub)], p.x, p.y, 14, hub == Hub::Metro ? ice : hub == Hub::Port ? gold : white);
    }
    if (f.strategic) {
        box({144, f.wide ? 688.f : 635.f, 603, 35}, 16, rgb(0x0a2944, 226));
        text(!g.on(Module::Freight) && !g.on(Module::Licences)
                 ? tr("M 地铁     A 机场     P 港口", "M Metro      A Air      P Port")
                 : tr("M 地铁     A 机场     P 港口     W 仓库     + 商圈    彩色地块显示租金",
                      "M Metro    A Air    P Port    W Depot    + Shops    Owned plots show rent"),
             445, f.wide ? 704.f : 651.f, 16, white, .5f, 580);
    }
}

void Table::routing() {
    const bool dock = g.phase == Phase::Dock;
    const bool control = mine();
    frame({905, 24, 473, 852}, 26, paper, 6);
    icon(dock ? TicketIcon : Pin, 951, 75, 53);
    text(dock ? tr("港口货运", "Freight desk") : tr("路线选择", "Choose a route"), 991, 73, 28, ink, 0, 334);
    box({928, 122, 425, 96}, 18, ink);
    face(g.turn, 968, 168, 70);
    text(name(g.turn) + "   " + tileName(g.position()), 1010, 150, 21, gold, 0, 323);
    text(tr("剩余 ", "Left ") + number(g.steps) + tr(" 步     现金 ", " steps     Cash ") +
             cash(g.current().cash),
         1010, 188, 17, white, 0, 321);
    if (dock) {
        for (int i = 0; i < 4; ++i) {
            const float y = 236.f + 113 * i;
            const auto& order = freight[i];
            const auto destination = g.journey.map->goal(g.position(), i);
            const bool available = control && g.current().cash >= order.bond;
            const Rect row{929, y, 424, 101};
            if (available) hit(row, TakeOrder, i);
            box(row, 16, available && hot(row) ? gold : rgb(0xe4eff2));
            text(number(i + 1) + "  " + std::string(order.name(g.english)), 948, y + 22, 20, ink, 0, 258);
            text("+" + cash(order.reward), 1333, y + 22, 20, green, 1);
            const auto distance = g.journey.map->roads.shortest(g.position(), destination, 3);
            text(tr("送往  ", "Deliver to  ") + hubName(destination) + "    " + number(distance->cost) +
                     tr(" 格起", " steps min."),
                 948, y + 53, 17, ink, 0, 386);
            text(tr("押金 ", "Bond ") + cash(order.bond) + "     " + number(order.turns) +
                     tr(" 回合内送达", " turns"),
                 948, y + 80, 16, available ? grey : red, 0, 385);
        }
        button({933, 704, 418, 57}, tr("不接单    P", "Skip order    P"), TakeOrder, ice, control, -1, 19);
    } else {
        const auto list = g.options();
        for (int i = 0; i < int(list.size()); ++i) {
            const auto& o = list[i];
            const float y = 243.f + 151.f * i;
            const Rect row{928, y, 426, 137};
            const auto tint = routeColors[int(o.ride)];
            if (control) hit(row, PickRide, int(o.ride));
            if (hot(row)) previewRoute = i;
            box(row, 18, hot(row) && control ? rgb(0xffe7af) : rgb(0xe6eff4));
            box({row.x + 10, y + 12, 7, 112}, 3, tint);
            text(number(i + 1) + "   " + std::string(services[int(o.ride)](g.english)), 961, y + 27, 22, ink, 0,
                 223);
            text(o.cost ? cash(o.cost) : tr("免费", "Free"), 1331, y + 26, 18, green, 1, 114);
            const auto& d = g.deeds[o.landing];
            const auto landing = d.owner < 0 && g.city(o.landing)
                                     ? tr("   可购 ", "   Buy ") + cash(g.tiles[o.landing].price)
                                 : d.owner == g.turn ? tr("   自有", "   Yours")
                                 : d.owner < 0       ? ""
                                                     : "   " + name(d.owner);
            text(tr("落点  ", "Land  ") + tileName(o.landing) + landing, 961, y + 68, 20, ink, 0, 365);
            if (o.ride == Ride::Metro || o.ride == Ride::Express || o.ride == Ride::Boat)
                text(tr("经 ", "via ") + tileName(o.next), 1333, y + 106, 15, grey, 1, 132);
            text(tr("预计收支  ", "Est. net  ") + (o.known > 0 ? "+" : "") + cash(o.known), 961, y + 106, 18,
                 o.known < 0 ? red : green, 0, 227);
        }
        text(tr("按后续走主路估算，不含自愿消费和随机事件", "Assumes main roads, before purchases or cards."),
             1141, 731, 16, grey, .5f, 412);
    }
    text(control ? tr("点击选项或按数字键", "Click an option or press its number")
                 : tr("等待行动者选择", "Waiting for player"),
         1141, 794, 19, ink);
    if (g.modern) button({37, 115, 146, 42}, tr("帮助  F1", "Help  F1"), HowTo, ice, true, currentTopic(), 18);
    if (online())
        text(tr("剩余 ", "Time left ") + number(std::max(0, 45 - int(decisionTime))) + " s", 1141, 837, 19, red);
    else if (canStep() && manual())
        button({975, 816, 331, 38}, tr("继续   空格", "Next   Space"), Proceed, gold, true, 0, 16);
    frame({36, 693, 827, 144}, 24, paper, 5);
    text(dock ? tr("途经指定仓库即交货", "Pass the marked depot to deliver")
              : tr("选一条路线继续前进", "Pick your next route"),
         450, 733, 26, ink);
    text(dock ? tr("交货返押金并领取奖励，超时损失押金。每人限一单。",
                   "The bond is returned on delivery and lost on timeout. One order at a time.")
         : !g.on(Module::Transport)
             ? tr("预览落点和预计收支，按数字键选路。", "Compare landing spots and choose a route.")
             : tr("每回合可搭乘一次公共交通。地铁用 1 步，渡轮用完剩余步数。",
                  "One public ride per turn. Metro costs one step, ferries use all remaining steps."),
         450, 787, 18, grey, .5f, 780);
}
void Table::travelView() {
    panel({145, 48, 1110, 804},
          g.on(Module::Transport) ? tr("交通中心", "Transport") : tr("城区经济", "Districts"), Car);
    const Label tabs[]{
        {"线路", "Routes"}, {"机场购票", "Flights"}, {"经营权", "Concessions"}, {"城区经济", "Districts"}};
    int slot = 0;
    for (int i = 0; i < 4; ++i) {
        if (!g.on(i == 3 ? Module::Districts : i == 2 ? Module::Licences : Module::Transport)) continue;
        const auto label = i == 0 && g.on(Module::Freight) ? tr("线路与货单", "Routes and orders")
                                                           : std::string(tabs[i](g.english));
        button({188.f + slot++ * 258, 151, 243, 55}, label, DeskTab, deskTab == i ? gold : ice, true, i, 19);
    }
    const auto& p = g.players[self()];
    const auto& net = *g.journey.map;
    if (deskTab == 0) {
        box({191, 240, 1017, 99}, 18, ink);
        const auto event = g.bulletin();
        const auto region = event == Bulletin::Expo || event == Bulletin::Works
                                ? "    " + std::string(districts[(g.day - 1) % 4](g.english))
                                : "";
        text(std::string(trafficNews[int(event)](g.english)) + region, 218, 269, 23, gold, 0, 687);
        if (g.on(Module::Economy))
            text(tr("下次变更  ", "Next change  ") + number(3 - (g.day - 1) % 3) + tr(" 天", " d"), 1180, 270, 17,
                 ice, 1);
        text(alertText[int(g.bulletin())](g.english), 218, 308, 18, white, 0, 956);
        for (int j = 0; j < 4; ++j) {
            const float y = 359.f + j * 76;
            const int port = net.docks[j];
            box({191, y, 1017, 65}, 14, rgb(0xe7f0f2));
            text(districts[j](g.english), 212, y + 31, 19, ink, 0, 201);
            text(hubName(port) + "  >  " + hubName(net.link(port, Ride::Boat)), 429, y + 31, 19, ink, 0, 327);
            text(g.sailing(port) ? tr("可开船", "Sailing") : tr("停航", "Closed"), 794, y + 31, 18,
                 g.sailing(port) ? green : red, 0);
            if (g.on(Module::Districts))
                text(tr("发展等级  ", "District level  ") + number(g.activity(j)), 1183, y + 31, 18, grey, 1);
        }
        const auto& c = p.cargo;
        if (g.on(Module::Freight))
            text(c.type < 0
                     ? tr("驶经港口即可选货单，经过指定仓库完成运输。",
                          "Take an order at a port. Pass its depot to deliver.")
                     : std::string(freight[c.type].name(g.english)) + "   >   " + hubName(c.goal) + "     " +
                           number(c.remaining) + tr(" 回合   ", " turns   ") + "+" + cash(freight[c.type].reward),
                 700, 706, 23, ink, .5f, 978);
        text(tr("地铁 $300 用 1 步。渡轮用完剩余步数。部分航线只在奇数日开放。",
                "Metro $300 for one step. Ferry uses all remaining steps. Some routes run on odd days."),
             700, 776, 18, grey, .5f, 1000);
    } else if (deskTab == 1) {
        text(p.boarding < 0
                 ? tr("经过机场后，下回合掷骰前可以购票。", "Pass an airport. Book before your next roll.")
                 : tr("出发  ", "From  ") + hubName(p.boarding),
             700, 278, 24);
        for (int node : net.airports) {
            const auto it = std::ranges::find(net.airports, node) - net.airports.begin();
            const float y = 346.f + 119 * int(it);
            const int price = g.fare(node);
            box({188, y, 1020, 95}, 19, rgb(0xe4eff2));
            text(hubName(node), 232, y + 46, 23, ink, 0, 315);
            const auto basic = net.link(p.boarding, Ride::Flight) == node;
            text(node == p.boarding ? tr("出发地", "Origin")
                 : basic            ? tr("经济舱", "Economy")
                                    : tr("头等舱", "First class"),
                 582, y + 46, 21, grey, 0);
            button({805, y + 15, 370, 65},
                   price >= 0 ? tr("购票  ", "Book  ") + cash(price) : tr("不可用", "Unavailable"), TakeFlight,
                   gold, mine() && g.phase == Phase::Ready && price >= 0 && price <= p.cash, node, 20);
        }
        text(tr("落地后正常掷骰，本回合不能再换乘。", "Roll after landing. No further transfer this turn."), 700,
             757, 20, grey);
    } else if (deskTab == 3) {
        constexpr Label focus[]{{"港口物流", "Shipping"},
                                {"制造业", "Manufacturing"},
                                {"商业与金融", "Commerce"},
                                {"度假旅游", "Tourism"}};
        for (int k = 0; k < 4; ++k) {
            const float x = 187.f + (k % 2) * 520, y = 229.f + (k / 2) * 235;
            box({x, y, 502, 217}, 19, rgb(0xe5f0f3));
            text(districts[k](g.english), x + 23, y + 31, 24, team[k], 0, 269);
            text(focus[k](g.english), x + 480, y + 31, 16, grey, 1, 191);
            int count = 0, industry = 0, commercial = 0;
            for (int n = k * g.size() / 4; n < (k + 1) * g.size() / 4; ++n) {
                const auto& d = g.deeds[n];
                if (d.owner < 0 || d.closed || d.mortgaged) continue;
                ++count;
                industry += d.use == Use::Factory;
                commercial += d.use == Use::Hotel || d.use == Use::Shop;
            }
            for (int n = 0; n < 12; ++n)
                box({x + 23 + n * 38, y + 65, 33, 11}, 5, n < g.journey.volume[k] ? team[k] : rgb(0xb6d3da));
            text(tr("发展 ", "Level ") + number(g.activity(k)) + "/3   " + tr("营业地产 ", "Open ") +
                     number(count) + tr("   工厂 ", "    Plants ") + number(industry) +
                     tr("   商旅 ", "    Retail ") + number(commercial),
                 x + 23, y + 106, 18, ink, 0, 457);
            text(tr("商场过路收入  ", "Mall income  ") + cash(120 + g.activity(k) * 30), x + 23, y + 147, 18, ink,
                 0, 454);
            text(industry && commercial ? tr("每座工厂每日供货  +", "Daily supply per plant  +") +
                                              cash(50 * std::min(commercial, 3) + g.activity(k) * 25)
                                        : tr("建造工厂与商场或酒店，开启供货。",
                                             "Pair a factory with a mall or hotel to supply it."),
                 x + 23, y + 186, 17, green, 0, 452);
        }
        text(tr("地铁与轮渡 +1，抵达机场 +2，交货 +3，每日供货 +1。每四点提升一级。",
                "Metro or ferry +1, air +2, delivery +3, supply +1. Four points per level."),
             700, 722, 18, grey, .5f, 1008);
        text(tr("供货带动仓库收益。建筑与产业会随城区发展而变化。",
                "Supply generates depot fees. Districts grow as activity increases."),
             700, 778, 19, green, .5f, 989);
    } else {
        std::vector<int> rights;
        for (int i = 0; i < g.size(); ++i)
            if (g.quote(i)) rights.push_back(i);
        for (int j = 0; j < 6 && deskPage * 6 + j < int(rights.size()); ++j) {
            const int node = rights[deskPage * 6 + j];
            const auto& lease = g.journey.leases[node];
            const float y = 230.f + j * 75;
            box({188, y, 1024, 66}, 13, rgb(0xe8eff3));
            text(hubName(node), 213, y + 32, 19, ink, 0, 295);
            text(lease.owner < 0 ? tr("可以竞拍", "Available")
                                 : name(lease.owner) + "   " + number(lease.until - g.day) +
                                       tr(" 天   ", " d   ") + cash(lease.paid),
                 536, y + 32, 18, grey, 0, 333);
            button({900, y + 9, 284, 46},
                   lease.owner >= 0 ? tr("经营中", "Licensed") : tr("起拍 ", "Open ") + cash(g.quote(node)),
                   LeaseBid, gold, mine() && g.eligible(node), node, 18);
        }
        button({468, 696, 118, 42}, "<", DeskPage, ice, deskPage > 0, -1);
        text(number(deskPage + 1) + " / " + number((int(rights.size()) + 5) / 6), 700, 716, 21);
        button({814, 696, 118, 42}, ">", DeskPage, ice, (deskPage + 1) * 6 < int(rights.size()), 1);
        text(tr("掷骰前每回合可发起一次。持有上限两处，经营七天，最多收取底价四倍。",
                "One auction before rolling. Two licences at most. Seven days, capped at four times reserve."),
             700, 790, 17, grey, .5f, 995);
    }
}
void Table::editorAction(Action action, int v) {
    if (page() != Page::Editor) return;
    const int count = int(blueprint.size());
    editorNotice.clear();
    switch (action) {
    case EditRoutes:
        editSide = v;
        swapFrom = -1;
        break;
    case SwapStation:
        if (v < 0 || v >= count) break;
        if (swapFrom < 0)
            swapFrom = v;
        else {
            if (swapFrom / (count / 4) != v / (count / 4))
                editorNotice = tr("只能在同一区内互换站点", "Only swap stops within a district");
            else {
                auto proposal = routePlan;
                std::swap(proposal.hubFrom[swapFrom], proposal.hubFrom[v]);
                if (proposal.valid(count)) routePlan = proposal;
            }
            swapFrom = -1;
        }
        break;
    case RouteEdit: {
        auto& n = routePlan.exits[v / 2];
        n = std::clamp(n + (v % 2 ? 1 : -1), count == 64 ? 7 : 4, count == 64 ? 10 : count / 4 - 1);
        break;
    }
    case PathBend: {
        auto& n = routePlan.bends[v];
        n = n == 2 ? -2 : n + 1;
        break;
    }
    case ReverseRoute: routePlan.reverse = !routePlan.reverse; break;
    case ChangeCash:
        routePlan.startCash = routePlan.startCash == 20000 ? 10000 : routePlan.startCash + 5000;
        break;
    case ChangeSalary: routePlan.payday = routePlan.payday == 2500 ? 1500 : routePlan.payday + 500; break;
    case ShareMap: {
        const auto code = encodePlan(route, blueprint, routePlan);
        editorNotice = SDL_SetClipboardText(code.c_str()) ? tr("地图码已复制", "Map code copied")
                                                          : tr("剪贴板不可用", "Clipboard unavailable");
        break;
    }
    case PasteMap: {
        std::unique_ptr<char, decltype(&SDL_free)> data(SDL_GetClipboardText(), SDL_free);
        const bool ok = data && decodePlan(data.get(), route, blueprint, routePlan);
        if (ok) swapFrom = -1;
        editorNotice =
            ok ? tr("地图和规则已导入", "Imported the map and rules")
               : tr("地图码无效或地图不同，保留原设置", "Invalid code or different board. Layout unchanged.");
        break;
    }
    default: break;
    }
}
void Table::editStations() {
    const int total = int(blueprint.size()), side = total / 4;
    const TransportMap net(total, routePlan);
    text(tr("点击同一区的两个路边格，互换交通设施。灰色为固定位置。",
            "Swap two stops in one district. Grey spaces are fixed."),
         700, 161, 20, grey);
    const float step = 500.f / ((total + 7) / 8);
    for (int i = 0; i < total; ++i) {
        const bool movable = i % side >= 2 && (total != 64 || i % side < 12);
        const int type = int(net.hubs[i]);
        const Rect b{110.f + (i % 8) * 148, 193.f + i / 8 * step, 140, step - 6};
        if (movable) hit(b, SwapStation, i);
        box(b, 13, i == swapFrom ? gold : !movable ? rgb(0xe4e2dc) : hot(b) ? ice : type ? rgb(0xc3efea) : white);
        text(number(i + 1) + "  " + std::string(maps[route][blueprint[i]].name(g.english)), b.x + 70,
             b.y + b.h * .29f, 16, team[i / side], .5f, 130);
        text(facilities[type](g.english), b.x + 70, b.y + b.h * .71f, 17, movable && type ? green : grey, .5f,
             124);
    }
    text(editorNotice.empty() ? tr("每区的站点数量不变。线路会按新位置重新连接。",
                                   "Routes reconnect in stop order. District totals stay fixed.")
                              : editorNotice,
         692, 710, 17, grey);
    button({113, 740, 260, 59}, tr("复制地图码", "Copy map"), ShareMap, white);
    button({398, 740, 260, 59}, tr("导入地图码", "Paste map"), PasteMap, white);
    button({723, 740, 248, 59}, tr("恢复默认", "Reset"), ResetLayout, ice);
    button({999, 740, 282, 59}, tr("完成", "Done"), Close);
}
void Table::editRoutes() {
    const int total = int(blueprint.size());
    const TransportMap network(total, routePlan);
    text(tr("调节各区支路的出口与弯度。主路和特殊格固定，开局时自动同步。",
            "Set branch exits and curves. The host shares the validated network."),
         700, 162, 20, grey, .5f, 1151);
    const int side = total / 4;
    for (int region = 0; region < 4; ++region) {
        const float y = 206.f + 104 * region;
        const int exit = region * side + routePlan.exits[region];
        const bool open = network.roads.connected(3);
        box({112, y, 1176, 91}, 19, open ? rgb(0xe2f2ef) : rgb(0xffcdc8));
        text(districts[region](g.english), 132, y + 24, 21, team[region], 0, 236);
        text(tr("出口  ", "Exit  ") + number(exit + 1) + "  " +
                 std::string(maps[route][blueprint[exit]].name(g.english)),
             132, y + 62, 17, ink, 0, 260);
        const float start = 420.f, step = 476.f / (side - 1);
        const float end = start + step * routePlan.exits[region];
        be::scene::Curve arc({start + step, y + 58, 0}, {start + step, y + 9 - routePlan.bends[region] * 6, 0},
                             {end, y + 9 - routePlan.bends[region] * 6, 0}, {end, y + 58, 0});
        for (int j = 1; j <= 24; ++j) {
            auto a = arc.progress((j - 1) / 24.f).position, b = arc.progress(j / 24.f).position;
            r.line({a.x, a.y + slide}, {b.x, b.y + slide}, green);
        }
        for (int j = 0; j < side; ++j) {
            const float x = start + step * j;
            if (j) box({x - step, y + 56, step, 4}, 1, grey);
            icon(Dot, x, y + 58, (j == 1 || j == routePlan.exits[region]) ? 18.f : 10.f, 0,
                 j == 1                         ? gold
                 : j == routePlan.exits[region] ? green
                                                : blue);
        }
        const int low = total == 64 ? 7 : 4, high = total == 64 ? 10 : side - 1;
        button({941, y + 21, 61, 47}, "-", RouteEdit, white, routePlan.exits[region] > low, region * 2);
        button({1016, y + 21, 61, 47}, "+", RouteEdit, white, routePlan.exits[region] < high, region * 2 + 1);
        button({1091, y + 21, 173, 47}, tr("弯度 ", "Bend ") + number(routePlan.bends[region]), PathBend, ice,
               true, region, 18);
    }
    button({115, 642, 320, 54}, tr("初始 ", "Cash ") + cash(routePlan.startCash), ChangeCash, white, true, 0, 18);
    button({455, 642, 314, 54}, tr("工资 ", "Salary ") + cash(routePlan.payday), ChangeSalary, white, true, 0,
           18);
    button({791, 642, 491, 54},
           routePlan.reverse ? tr("线路方向    逆向", "Reverse services")
                             : tr("线路方向    顺向", "Forward services"),
           ReverseRoute, ice, true, 0, 19);
    button({115, 739, 244, 57}, tr("复制地图码", "Copy map code"), ShareMap, white, true, 0, 19);
    button({376, 739, 237, 57}, tr("导入地图码", "Paste code"), PasteMap, white, true, 0, 19);
    button({752, 739, 240, 57}, tr("恢复默认", "Restore"), ResetLayout, ice);
    button({1007, 739, 267, 57}, tr("完成", "Done"), Close);
    text(editorNotice.empty()
             ? tr("开启交通网络时使用这组规则。导入只接受当前地图的有效编码。",
                  "These rules apply with transport enabled. Import a code for the current board.")
             : editorNotice,
         700, 818, 16, green, .5f, 1140);
}
} // namespace rich
