#include "Table.hpp"
#include <algorithm>
#include <bit>
namespace rich {
using enum Action;
namespace {
constexpr int symbols[]{Die + 4,    Spark, Crown, Car,   Pin,  Arrow,   Chart,
                        TicketIcon, House, Car,   Crown, Bars, Calendar};
}
void Table::familySide() {
    frame({1039, 14, 345, 871}, 26, paper, 4);
    text(tr("第 ", "Round ") + number(g.day) + (g.limit() ? " / " + number(g.limit()) : "") + tr(" 轮", ""), 1064,
         60, 22, ink, 0, 160);
    circleButton(1275, 61, g.muted ? Silent : Volume, Mute, g.muted);
    circleButton(1343, 61, Gear, Options);
    text(endings[int(g.rules.goal)](g.english), 1211, 118, 18, grey, .5f, 306);
    r.fill({1060, 150, 302, 2}, rgb(0xd9ded8));
    const float h = g.count() <= 4 ? 97.f : g.count() <= 6 ? 73.f : 58.f;
    const int focus = g.turn;
    for (int i = 0; i < g.count(); ++i) {
        const auto& p = g.players[i];
        float y = 166.f + i * h;
        Rect b{1054, y, 315, h - 6};
        const auto color = team[g.color(i)];
        box(b, 14, p.out ? rgb(0xdde1dd) : i == focus ? rgb(0xffe28a) : rgb(0xe7f2f6));
        box({1059, y + 10, 6, h - 26}, 3, color);
        hit(b, Rank);
        const bool compact = h < 70;
        float base = y + (h - 6) * .5f;
        face(i, 1095, base, compact ? 47.f : 61.f);
        text(name(i), 1128, base - (compact ? 0 : 13), 19, ink, 0, compact ? 101.f : 114.f);
        text(p.out ? tr("出局", "Out") : cash(p.cash), 1355, base - (compact ? 0 : 13), 19,
             p.cash < 0 ? red : ink, 1, compact ? 108.f : 109.f);
        if (!compact) {
            text(p.bot        ? tr("电脑", "AI")
                 : i == focus ? tr("本回合", "Playing")
                              : tr("玩家", "Player"),
                 1129, base + 17, 15, grey, 0, 80);
            text(tr("地产  ", "Deeds  ") + number(g.propertyCount(i)), 1354, base + 17, 16, grey, 1, 143);
        }
    }
    if (g.count() <= 4) {
        float top = 166 + h * g.count() + 8;
        if (g.count() <= 3) {
            const float y = top + 19;
            text(tr("本轮提示", "Quick tip"), 1070, y, 18, green, 0);
            const auto note =
                g.phase == Phase::Offer  ? tr("看好余额，再决定是否购买。", "Check the remaining cash first.")
                : g.phase == Phase::Card ? tr("翻开卡片，看会发生什么。", "Flip the card for a surprise.")
                : g.current().bot        ? tr("看看对手停在哪里。", "Watch where the other car stops.")
                : g.on(Module::Lottery)
                    ? tr("开奖倒计时 ", "Draw in ") + number(g.untilDraw) + tr(" 轮", " rounds")
                : g.rules.flags     ? tr("点击更多，打开本局玩法。", "Open More for your active features.")
                : g.position() == 0 ? tr("掷骰出发，停在空地就能买。", "Roll to land on a free property.")
                                    : tr("集齐同色地块，租金加 25%。", "Complete a set for 25% more rent.");
            text(firstTips ? note : std::string(routes[g.map](g.english)), 1070, y + 42, 18, ink, 0, 277);
            top += 112;
        }
        if (top < 557) {
            text(tr("最近动态", "Latest"), 1070, top + 16, 17, grey, 0);
            text(caption(g.log.back()), 1070, top + 49, 18, ink, 0, 277);
        }
    }
    const bool canManage = mine() && g.canManage();
    button({1059, 638, 305, 62}, tr("我的地产    A", "My properties   A"), Properties, gold, canManage, 0, 21);
    button({1059, 718, 146, 54}, tr("排行榜", "Standings"), Rank, ice, true, 0, 18);
    button({1219, 718, 145, 54}, tr("记录", "History"), History, ice, true, 0, 18);
    button({1059, 793, 146, 58}, paceLabel(), Speed, white, !online() || lan.owner(), 0, 18);
    button({1219, 793, 145, 58}, tr("百科", "Guide"), Help, white, true, 0, 18);
}
void Table::quickShelf() {
    struct OptionRow {
        Action a;
        Label name;
        bool enabled;
    };
    const bool ready = mine() && g.phase == Phase::Ready;
    const bool manage = mine() && g.canManage();
    const OptionRow entries[]{{Store, {"道具商店   B", "Items   B"}, ready},
                              {Barter, {"玩家交易   T", "Trade   T"}, ready && !g.offered},
                              {Develop, {"商业经营   D", "Develop   D"}, ready},
                              {Market, {"股票市场   S", "Stocks   S"}, manage},
                              {Lotto, {"彩票   L", "Lottery   L"}, manage},
                              {Travel,
                               {g.on(Module::Transport) ? "交通中心   Y" : "城区经济   Y",
                                g.on(Module::Transport) ? "Transport   Y" : "Districts   Y"},
                               true},
                              {ReadNews, {"城市快报", "Bulletin"}, true},
                              {History, {"对局记录   H", "History   H"}, true},
                              {Rank, {"资产排行   Tab", "Standings   Tab"}, true},
                              {Rooms, {"联机房间   N", "LAN room   N"}, true},
                              {Replay, {"对局回放   V", "Replay   V"}, tape.size() > 1},
                              {Options, {"游戏设置", "Settings"}, true},
                              {Help, {"游戏百科", "Game guide"}, true}};
    const int count = int(std::ranges::count_if(
        entries, [&](const auto& item) { return gate(item.a) && (item.a != Replay || !online()); }));
    const int rows = (count + 2) / 3;
    const float h = 225.f + rows * 93, top = (900 - h) * .5f;
    panel({203, top, 994, h}, tr("更多操作", "More actions"), Gear);
    int n = 0;
    for (const auto& entry : entries) {
        if (!gate(entry.a) || (entry.a == Replay && online())) continue;
        button({249.f + 304 * (n % 3), top + 116 + 93 * (n / 3), 287, 70}, entry.name(g.english), entry.a,
               n % 2 ? ice : white, entry.enabled, 0, 21);
        ++n;
    }
    text(tr("这里只显示本局可用的玩法。部分操作需要等到自己掷骰前。",
            "Only active features are shown. Some actions require your turn before rolling."),
         700, top + h - 56, 19, grey, .5f, 875);
}
void Table::switchesView() {
    panel({81, 29, 1238, 833}, tr("自选玩法", "Customize rules"), Gear);
    const auto active = settings.preset();
    text(tr("已选  ", "Enabled  ") + number(std::popcount(settings.flags)) + " / 13", 1199, 70, 19, green, 1,
         233);
    for (int i = 0; i < 4; ++i)
        button({127.f + 290 * i, 133, 270, 59}, playsets[i](g.english), ChoosePreset, active == i ? gold : ice,
               true, i, 21);
    const auto grid = be::ui::flow({128, 226, 1145, 496}, baseTopic, 346, 14, 3);
    for (int i = 0; i < baseTopic; ++i) {
        auto b = grid.at(i);
        const bool enabled = settings.has(Module(i));
        const auto& info = topic(i);
        Rect control{b.x, b.y, b.w - 60, b.h};
        box({b.x, b.y, b.w, b.h}, 17, enabled ? rgb(0xc8f5dc) : hot(control) ? ice : rgb(0xe7f1f4));
        hit(control, ToggleModule, i);
        icon(symbols[i], b.x + 35, b.y + 27, 34, 0, ink);
        text(info.title(g.english), b.x + 65, b.y + 27, 20, ink, 0, b.w - 212);
        box({b.x + b.w - 137, b.y + 12, 69, 32}, 15, enabled ? green : grey);
        text(enabled ? tr("开", "On") : tr("关", "Off"), b.x + b.w - 103, b.y + 28, 17, white);
        text(info.purpose(g.english), b.x + 18, b.y + 64, 16, grey, 0, b.w - 86);
        button({b.x + b.w - 55, b.y + 18, 44, 44}, "?", HowTo, white, true, i, 21);
    }
    button({908, 759, 349, 65}, tr("完成选择", "Done"), Close, gold);
    text(tr("只想掷骰、买地和收租？选择经典家庭即可。点击问号了解操作。",
            "Select Family for the basic game. Click ? for instructions and practice."),
         133, 792, 19, grey, 0, 750);
}
} // namespace rich
