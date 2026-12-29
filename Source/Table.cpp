#include "Table.hpp"
#include <algorithm>
#include <cmath>

namespace rich {
using enum Action;

Rect cell(int i, int size) {
    const int side = size / 4;
    const int col = i <= side ? side - i : i <= 2 * side ? 0 : i <= 3 * side ? i - 2 * side : side;
    const int row = i <= side ? side : i <= 2 * side ? 2 * side - i : i <= 3 * side ? 0 : i - 3 * side;
    const float pitch = 840.f / (side + 1);
    return {32 + std::round(pitch * col), 32 + std::round(pitch * row), std::round(pitch) - 4,
            std::round(pitch) - 9};
}

void Table::draw() {
    buttons.begin();
    r.begin(rgb(0xb2eafa));
    if (atTitle)
        menu();
    else {
        backdrop();
        if (cityMode)
            cityView();
        else
            boardView();
        side();
        if (!cityMode) effects();
    }
    if (replaying()) playbackBar();
    if (page() != Page::Board && page() != Page::Menu) {
        buttons.begin();
        const float t = std::min(1.f, pageTime * 6);
        r.fill({0, 0, 1400, 900}, rgb(0x061730, uint8_t(90 + 75 * t)));
        slide = std::round((1 - t) * (1 - t) * 18);
        dialog();
        slide = 0;
        if (page() == Page::Winner || (page() == Page::Result && prize > 0)) {
            const float clock = std::fmod(pageTime, 2.9f);
            particles({552, 381}, clock / 1.35f, 55, true);
            particles({874, 331}, (clock - .13f) / 1.35f, 55, true);
        }
    }
    if (saveFailed || tapeFull) {
        box({427, 10, 546, 40}, 16, red);
        text(tapeFull ? tr("回放存储已满", "Replay storage is full")
                      : tr("存档不可用，本局进度可能丢失", "Save unavailable. Progress may be lost."),
             700, 29, 18, white);
    }
}

void Table::boardView() {
    box({14, 14, 872, 878}, 39, rgb(0x091e33));
    box({18, 18, 864, 868}, 35, rgb(0x147f95));
    box({18, 18, 864, 858}, 35, rgb(0x8ce9e2));
    box({21, 22, 858, 852}, 32, rgb(0x34bdbb));
    box({27, 28, 846, 841}, 25, rgb(0x195165));
    const float edge = square(g.size() / 2 + 1).x;
    scenery(edge);
    for (int i = 0; i < g.size(); ++i) {
        tile(i);
        const auto b = square(i);
        if (g.barriers[i] >= 0) icon(Siren, b.x + 13, b.y + 18, 28);
        if (g.deeds[i].closed) icon(Bars, b.x + b.w - 13, b.y + 13, 28);
    }
    center();
    const Rect roomsButton{568, 153, 176, 47};
    const bool over = hot(roomsButton) && page() == Page::Board;
    hit(roomsButton, Rooms);
    frame(roomsButton, 21, over ? gold : paper, 4);
    icon(House, 596, 175, 29);
    text(online() ? tr("联机房间", "LAN room") : tr("地图与联机", "Maps & LAN"), 611, 174, 18, ink, 0, 118);
    actorBadge();
    if (!replaying()) controls();
    tokens();
}

int Table::occupancy(int i) const {
    return int(std::ranges::count_if(g.players, [&](const Player& p) { return !p.out && p.space == i; }));
}

void Table::tile(int i) {
    Rect b = square(i);
    const auto& d = g.deeds[i];
    const auto& t = g.tiles[i];
    const bool here = g.position() == i && !g.current().out;
    const int occupants = occupancy(i);
    hit(b, Inspect, i);
    b.y -= std::round(hover[i] * 4);
    const float x = b.x + b.w / 2, y = b.y, k = b.h / 96;
    const bool routeGlow = (g.phase == Phase::Walking || g.phase == Phase::Rolled) &&
                           (i + g.size() - g.position()) % g.size() <= g.steps;
    constexpr unsigned fills[]{0xffe679, 0xfffbee, 0xffcfe1, 0xe7d6ff, 0xffdf96, 0xd1deeb, 0xb0ece2,
                               0xffc4ae, 0xb3edff, 0xcdf8dd, 0xffea90, 0xffd8b8, 0xffc1d6, 0xd2eaff};
    Color surface = rgb(fills[int(t.kind)]);
    if (d.owner >= 0) surface = d.mortgaged ? rgb(0xd0d9dd) : rgb(0xf8f6e6);
    if (here)
        surface = rgb(0xffee91);
    else if (routeGlow && i == (g.position() + g.steps) % g.size())
        surface = rgb(0xffe592);
    frame(b, 14 * k, surface, 4 + hover[i] * 3,
          hover[i] > .55f ? white
          : here          ? gold
          : routeGlow     ? rgb(0x4bf9e0)
                          : navy);
    if (t.kind == Kind::City) {
        constexpr Color districts[]{rgb(0xa185f4), rgb(0x5ab9fb), rgb(0x43d39b), rgb(0xff786d)};
        const Color stripe = d.owner < 0 ? districts[i / (g.size() / 4)] : d.mortgaged ? grey : team[d.owner];
        const float h = std::round(24 * k);
        box({b.x + 3, y + 3, b.w - 6, h}, h / 2, stripe);
        r.fill({b.x + 3, y + 3 + h / 2, b.w - 6, h / 2}, stripe);
        r.fill({b.x + 3, y + h, b.w - 6, 3}, rgb(0x142a49, 38));
        if (d.owner >= 0) {
            if (!occupants) {
                if (d.mortgaged)
                    icon(Key, x - 26 * k, y + 12 * k, 22 * k);
                else
                    models.building(r, d.level, {x - 26 * k, y + 9 * k}, 41 * k, 0, d.use);
            }
            if (occupants < 3)
                text(d.mortgaged ? tr("抵押", "Loan") : "Lv." + number(d.level),
                     x + (occupants == 2 ? 0
                          : occupants    ? -19
                                         : 13) *
                             k,
                     y + 13 * k, int(16 * k + 1), white, .5f, occupants == 2 ? 33 * k : 54 * k);
        } else if (!occupants) {
            box({b.x + 11, y + 6, b.w - 22, 3}, 2, rgb(0xffffff, 102));
        }
        text(tileName(i), x, y + 45 * k, int(23 * k + 1), ink, .5f, b.w - 9);
        if (g.advanced && g.district(i, d.owner))
            icon(Spark, x + b.w * .377f, y + 41 * k, 13 * k, 0, rgb(0xe09100));
        const auto price = number(d.owner < 0 ? t.price : g.rent(i));
        const int font = int(17 * k + 2);
        const auto w = std::min(b.w - 27 * k, r.measure(price, {font, ink}).x);
        icon(Coin, x - w / 2 - 3 * k, y + 74 * k, 21 * k);
        text(price, x + 11 * k, y + 73 * k, font, grey, .5f, b.w - 27 * k);
    } else {
        if (!occupants) {
            if (t.kind == Kind::Ferry)
                r.image(g.map == 1 ? "train" : "boat", {x - 33 * k, y + 2 * k, 66 * k, 63 * k});
            else
                icon(symbolFor(t.kind), x, y + 34 * k, 55 * k);
        }
        text(tileName(i), x, y + 74 * k, int(20 * k + 1), ink, .5f, b.w - 8);
    }
}

void Table::center() {
    // Water glints stay behind all interactive controls.
    for (int i = 0; i < 10; ++i) {
        const float wave = std::sin(time * 2.2f + i * 5.7f);
        icon(Spark, 168.f + float(i * 173 % 561), 452.f + float(i * 113 % 249), 8 + wave * 5, 0,
             rgb(0xffffff, 158));
    }
    const auto phase = g.phase;
    if (phase == Phase::Offer) {
        const int i = g.position();
        const auto& d = g.deeds[i];
        const bool upgrade = d.owner == g.turn;
        slide = std::round(animation.value(2));
        frame({203, 469, 494, 241}, 27, paper, 7);
        models.building(r, upgrade ? std::min(maxLevel, d.level + 1) : 0, {256, 504 + slide}, 104,
                        -.51f + .25f * std::sin(time * 2), d.use);
        text(tileName(i), 307, 514, 33, ink, 0, 192);
        text(cash(g.priceToBuild(i)), 666, 514, 29, ink, 1);
        r.fill({233, 556 + slide, 434, 2}, rgb(0xe5dfce));
        text(upgrade ? tr("升级后租金", "Rent after upgrade") : tr("过路租金", "Rent per visit"), 239, 587, 21,
             grey, 0);
        auto next = cash(g.rent(i));
        if (upgrade) next += "  >  " + cash(g.rent(i) * 3);
        text(next, 665, 587, 22, green, 1);
        if (!mine())
            text(name(g.turn) + (upgrade ? tr("正在考虑升级", " is considering an upgrade")
                                         : tr("正在考虑购买", " is considering a purchase")),
                 450, 650, 23, team[g.turn]);
        else {
            button({231, 624, 150, 58}, g.advanced && !upgrade ? tr("进入拍卖", "Auction") : tr("放弃", "Pass"),
                   Pass, ice);
            button({395, 624, 275, 58},
                   d.mortgaged   ? tr("已抵押", "Mortgaged")
                   : !g.canBuy() ? tr("现金不足", "Need more cash")
                   : upgrade     ? tr("升级房产", "Upgrade")
                                 : tr("购买地块", "Buy property"),
                   Buy, gold, g.canBuy(), 0, 25);
        }
        slide = 0;
        if (!mine()) turnPanel();
        return;
    }
    const bool rolling = phase == Phase::Rolling;
    const bool ready = phase == Phase::Ready && mine();
    const bool waiting = ready && (g.current().prison || g.current().rest);
    const float t = rolling ? std::min(1.f, elapsed / duration()) : 1.f;
    if (!waiting && (ready || rolling || phase == Phase::Rolled || phase == Phase::Walking)) {
        models.roll(r, g.dice, t, time);
    } else if (waiting) {
        icon(g.current().prison ? Bars : Car, 450, 512, 92);
        if (g.current().prison && g.current().keys)
            button({333, 563, 234, 46}, tr("使用出狱卡", "Use jail pass"), Unlock, white);
    }
    if (phase == Phase::Arrived || phase == Phase::Ending || phase == Phase::Defense || phase == Phase::Auction ||
        phase == Phase::Debt || phase == Phase::Lottery) {
        if (g.city(g.position())) {
            const auto& d = g.deeds[g.position()];
            models.building(r, d.level, {450, 489}, 192, -.47f + std::sin(time) * .24f, d.use);
        } else
            icon(symbolFor(g.tiles[g.position()].kind), 450, 503, 132);
    }
    if (ready) {
        Rect b{303, waiting ? 628.f : 600.f, 294, 78};
        hit(b, Roll);
        const bool over = page() == Page::Board && hot(b);
        if (over) b.y -= 4;
        frame(b, 29, over ? rgb(0xffde54) : gold, over ? 12.f : 8.f);
        box({b.x + 20, b.y + 6, b.w - 40, 5}, 2, rgb(0xfff2a4));
        icon(Arrow, b.x + 37, b.y + 39, 25, 0, rgb(0xc47b16));
        icon(Arrow, b.x + b.w - 37, b.y + 39, 25, 180, rgb(0xc47b16));
        text(waiting ? tr("跳过回合", "Skip turn") : tr("掷骰子", "Roll dice"), 450, b.y + 36, 35, ink, .5f, 205,
             2);
        if (!waiting) {
            box({364, 706, 172, 34}, 16, rgb(0x075976));
            text(g.guided ? tr("已指定 ", "Set to ") + number(g.guided) + tr(" 步", " steps")
                          : tr("按空格掷骰", "Space to roll"),
                 450, 721, 16, white);
        }
    } else
        turnPanel();
}

void Table::tokens() {
    for (int order = 1; order <= g.count(); ++order) {
        const int id = (g.turn + order) % g.count();
        const auto& player = g.players[id];
        if (player.out) continue;
        const int pos = player.space;
        const auto anchor = [&](int space, float& size) {
            const Rect b = square(space);
            const bool city = g.city(space);
            const float k = b.h / 96;
            int index = 0, n = 1;
            for (int j = 0; j < g.count(); ++j)
                if (j != id && !g.players[j].out && g.players[j].space == space) {
                    ++n;
                    if (j < id) ++index;
                }
            const int cols = std::min(4, n);
            size = k * (n > 4   ? (city ? 21.f : 27.f)
                        : n > 2 ? 92.f / n
                        : city  ? (n == 1 ? 49.f : 38.f)
                                : (n == 1 ? 66.f : 52.f));
            const float spread = n == 2 && city && g.deeds[space].owner >= 0 ? 66.f : float(94 / cols);
            const float dx =
                n == 1 && g.deeds[space].owner >= 0 ? 26.f : (index % cols - (cols - 1) * .5f) * spread;
            const float dy = (city ? 11.f : 32.f) + (n > 4 ? (index >= 4 ? 1.f : -1.f) * (city ? 9 : 12) : 0);
            return Point{b.x + b.w / 2 + dx * k, b.y + dy * k - hover[space] * 4};
        };
        float size{};
        Point p = anchor(pos, size);
        const bool moving = id == g.turn && g.phase == Phase::Walking;
        float tilt = 0, jump = 0;
        if (moving) {
            const float t = animation.value(1);
            float other{};
            const auto next = anchor((pos + 1) % g.size(), other);
            p.x = std::lerp(p.x, next.x, t);
            p.y = std::lerp(p.y, next.y, t);
            jump = 4 * t * (1 - t) * 22;
            size = std::lerp(size, other, t) + jump * .47f;
            tilt = 12 * std::sin(6.28f * t);
        } else if (id == g.turn) {
            tilt = 3 * std::sin(time * 2.2f);
            jump = 4 * std::abs(std::sin(landTime * 17)) * landTime / .42f;
        }
        p.y = std::max(p.y, size / 2);
        r.image("pieces", {p.x - size * .35f, p.y + size * .26f, size * .7f, size * .18f}, rgb(0x092544, 91), 0,
                false, Rect{200, 0, 200, 200});
        p.y = std::max(p.y - jump, size / 2);
        face(id, p.x, p.y, size, tilt);
    }
}

void Table::side() {
    r.image("title", {891, 5, 230, 119});
    circleButton(1166, 71, g.muted ? Silent : Volume, Mute, g.muted);
    const Rect speed{1201, 46, 105, 49};
    const bool canChange = !online() || lan.owner();
    if (canChange) hit(speed, Speed);
    frame(speed, 20, g.pace == Pace::Fast ? gold : paper, 4, hot(speed) && canChange ? blue : ink);
    icon(SpeedIcon, 1224, 70, 21, 0, ink);
    text(paceLabel(), 1263, 69, 17, ink, .5f, 60);
    circleButton(1343, 71, Gear, Options);
    if (smart && canChange && !replaying() && !manual()) text(tr("AI 简看", "Brief AI"), 1254, 113, 15, ink);
    const Rect bar{909, 134, 462, 51};
    box(bar, 16, rgb(0xf6fbff, 245));
    icon(Calendar, 940, 159, 31);
    text(tr("第 ", "Day ") + number(g.day) + tr(" 天", ""), 963, 158, 19, ink, 0, 111);
    r.fill({1078, 147, 2, 24}, rgb(0xbfd7db));
    icon(TicketIcon, 1105, 159, 31);
    text(number(g.untilDraw) + tr(" 天后开奖", "d to draw"), 1126, 158, 18, grey, 0, 112);
    text(cash(g.jackpot), 1353, 158, 21, rgb(0xac5207), 1, 114);

    hit({907, 201, 465, 325}, Rank);
    if (g.count() == 2)
        for (int id = 0; id < 2; ++id) player(id);
    else
        standings();
    const Color fill[]{rgb(0xb2f4db), rgb(0xffdda3), rgb(0xffbfd3)};
    const std::string labels[]{tr("股票市场", "Stocks"), tr("我的资产", "Assets"), tr("大乐透", "Lottery")};
    constexpr int symbols[]{Chart, House, TicketIcon};
    constexpr Action actions[]{Market, Properties, Lotto};
    for (int i = 0; i < 3; ++i) {
        Rect b{907.f + 159 * i, 545, 147, 105};
        const bool active = mine() && g.canManage();
        const bool over = active && page() == Page::Board && hot(b);
        if (active) hit(b, actions[i]);
        if (over) b.y -= 4;
        frame(b, 20, active ? fill[i] : rgb(0xb7c8d4), over ? 10.f : 6.f, over ? white : navy);
        if (i == 1)
            models.building(r, 1, {b.x + 73, b.y + 34}, 67, over ? -.57f + .22f * std::sin(time * 3) : 0);
        else
            icon(symbols[i], b.x + 73, b.y + 36, 48, over ? -9 : 0);
        text(labels[i], b.x + 73, b.y + 79, 21, ink, .5f, 128);
    }
    feed(false);
}

void Table::player(int id) {
    const auto& p = g.players[id];
    const bool active = g.turn == id;
    const float y = id ? 373.f : 201.f;
    const Color pale = id ? rgb(0xffdfd8) : rgb(0xd7edff);
    if (active) box({903, y - 4, 473, 164}, 26, gold);
    frame({907, y, 465, 151}, 23, paper, 5, active ? gold : navy);
    box({915, y + 8, 111, 135}, 17, pale);
    icon(Dot, 971, y + 75, 99, 0, id ? rgb(0xf2a598) : rgb(0x9dccfa));
    face(id, 970, y + 74, 99, active ? std::sin(time * 1.9f) * 3 : 0);
    text(name(id), 1046, y + 28, 23, team[id], 0, 129);
    if (active) {
        box({1218, y + 12, 135, 35}, 16, gold);
        text(id != self() ? tr("行动中", "Playing") : tr("你的回合", "Your turn"), 1286, y + 28, 17, ink, .5f,
             124);
    } else {
        icon(Pin, 1250, y + 31, 22, 0, grey);
        text(tileName(p.space), 1350, y + 29, 17, grey, 1, 83);
    }
    icon(Coin, 1062, y + 72, 36);
    text(cash(p.cash), 1088, y + 69, 33, p.cash >= 0 ? ink : red, 0, amount[id] && flash > 0 ? 120.f : 250.f);
    r.fill({1046, y + 99, 304, 2}, rgb(0xebe5d9));
    icon(House, 1058, y + 123, 24);
    text(number(g.propertyCount(id)), 1078, y + 122, 18, grey, 0);
    icon(Chart, 1132, y + 123, 22);
    text(cash(g.investments(id)), 1151, y + 122, 18, grey, 0, 99);
    icon(Key, 1292, y + 123, 25);
    text(number(p.keys), 1311, y + 122, 18, grey, 0, 41);
    if (p.shields) {
        text(tr("免租 ", "Pass ") + number(p.shields), 970, y + 126, 15, green);
    }
    if (p.prison || p.rest) {
        box({917, y + 109, 108, 31}, 13, navy);
        text(p.prison ? tr("服刑 ", "Jail ") + number(p.prison) : tr("休息", "Rest"), 971, y + 123, 16, white);
    }
    if (amount[id] && flash > 0) {
        const bool gain = amount[id] > 0;
        const float top = y + 71 - (1.2f - flash) * 30;
        box({1214, top - 18, 140, 38}, 17, gain ? green : red);
        text((gain ? "+" : "") + cash(amount[id]), 1284, top, 20, white, .5f, 129);
        if (gain && amount[id] >= 1000) {
            for (int i = 0; i < 6; ++i) {
                const float t = 1.2f - flash;
                icon(Coin, 1250 + (i - 3) * 54 * t, top - 185 * t + 185 * t * t + 14 * std::sin(i * 4.f), 17,
                     260 * t);
            }
        }
    }
}

std::string Table::caption(const Entry& e) const {
    const auto who = name(e.player);
    const int i = e.index;
    const auto value = cash(e.amount);
    const auto where = [&] { return tileName(i); };
    const auto balls = [&] {
        return ticketText({int(e.amount / 10000), int(e.amount / 100 % 100), int(e.amount % 100)});
    };
    switch (e.type) {
    case Event::Start: return tr("新对局开始，每人获得 $15,000", "New game. $15,000 per player.");
    case Event::Roll: return who + tr("掷出 ", " rolled ") + number(i) + " + " + number(e.amount);
    case Event::Salary: return who + tr("经过起点  +", " passed Start  +") + value;
    case Event::Buy: return who + tr("买下了", " bought ") + where() + "  " + value;
    case Event::Upgrade: return who + tr("升级了", " upgraded ") + where();
    case Event::Pass: return who + tr("放弃了", " passed on ") + where();
    case Event::Rent: return who + tr("支付", " paid ") + where() + tr("租金 ", " rent  ") + value;
    case Event::Free: return where() + tr("已抵押，免租金", " is mortgaged. No rent.");
    case Event::Visit: return who + tr("前往监狱探访", " visited jail");
    case Event::Arrest: return who + tr("入狱，暂停两回合", " went to jail for two turns");
    case Event::Park: return who + tr("免费停车，休息一回合", " parked. Miss one turn.");
    case Event::Skip: return who + tr("暂停本回合", " skipped this turn");
    case Event::TicketBought: return who + tr("购买彩票  ", " picked  ") + balls();
    case Event::Draw: return tr("开奖号码  ", "Lottery draw  ") + balls();
    case Event::Prize: return who + tr("中奖  +", " won  +") + value;
    case Event::Card: return who + tr("抽到「", " drew ") + std::string(deck[i].title(g.english)) + tr("」", "");
    case Event::Travel: return who + tr("抵达", " reached ") + where();
    case Event::Cash: return who + tr("现金变动  ", " balance  ") + (e.amount > 0 ? "+" : "") + value;
    case Event::Key: return who + tr("获得出狱卡", " received a jail pass");
    case Event::UsedKey: return who + tr("使用出狱卡", " used a jail pass");
    case Event::Renovate: return who + tr("免费升级", " renovated ") + where();
    case Event::Pot: return tr("奖池增加至 ", "Jackpot now ") + value;
    case Event::Mortgage: return who + tr("抵押", " mortgaged ") + where() + "  +" + value;
    case Event::Redeem: return who + tr("赎回", " redeemed ") + where() + "  " + value;
    case Event::Sale: return who + tr("卖出", " sold ") + where() + "  +" + value;
    case Event::StockBuy:
    case Event::StockSell:
        return who + (e.type == Event::StockBuy ? tr("买入", " bought ") : tr("卖出", " sold ")) + stockName(i) +
               " × " + number(e.amount);
    case Event::Debt: return who + tr("资金缺口 ", " shortfall ") + value;
    case Event::Cleared: return who + tr("还清债务", " cleared the debt");
    case Event::Express: return who + tr("乘快线到对站", " took the express");
    case Event::Shield: return who + tr("获得一次免租", " gained a rent shield");
    case Event::Block: return who + tr("免除租金 ", " blocked rent ") + value;
    case Event::Interest: return who + tr("获得利息 ", " earned interest ") + value;
    case Event::Toll: return who + tr("支付路桥费 ", " paid toll ") + value;
    case Event::Payout: return who + tr("领取聚宝盆 ", " took the fund ") + value;
    case Event::Boost: return who + tr("加速前进三格", " advanced 3 more");
    case Event::Portfolio:
        return who + tr("调整资产  ", " adjusted assets  ") + (e.amount > 0 ? "+" : "") + value;
    case Event::AuctionOpened: return where() + tr("开拍  底价 ", " up for auction  ") + value;
    case Event::BidWon: return who + tr("竞得", " won ") + where() + "  " + value;
    case Event::Unsold: return where() + tr("流拍", " went unsold");
    case Event::Proposed: return who + tr("向", " offered a deal to ") + name(i) + tr("提出交易", "");
    case Event::Accepted: return who + tr("与", " traded with ") + name(i) + tr("成交", "");
    case Event::Countered: return name(i) + tr(" 提出还价  +", " counters  +") + value;
    case Event::Declined: return tr("交易未达成", "Deal declined");
    case Event::BoughtItem:
        return who + tr("购入", " bought ") + std::string(products[i].name(g.english)) + "  " + value;
    case Event::Guided: return who + tr("指定步数 ", " chose ") + number(e.amount);
    case Event::Placed: return who + tr("在", " blocked ") + where() + tr("放置路障", "");
    case Event::Stopped: return who + tr("被路障拦下", " hit a barricade");
    case Event::Discounted: return who + tr("支付半租 ", " paid half rent ") + value;
    case Event::Closed: return where() + tr("暂停营业", " closed for a visit");
    case Event::Takeover: return who + tr("收购", " acquired ") + where() + "  " + value;
    case Event::Zoned:
        return where() + tr("改建为", " is now ") + std::string(developments[size_t(e.amount)].name(g.english));
    case Event::Income: return who + tr("获得经营收入 ", " earned ") + value;
    case Event::News: return std::string(headlines[i](g.english));
    case Event::Perk: return who + tr("获得特性奖励 ", " collects ") + value;
    case Event::Stayed: return who + tr("停在", " stayed in ") + where();
    case Event::Limit: return name(i) + tr("赢得限时赛 ", " wins the sprint ") + value;
    case Event::Out: return who + tr("宣告破产", " went bankrupt");
    }
    return {};
}

void Table::feed(bool expanded) {
    if (expanded) {
        panel({286, 76, 828, 748}, tr("对局记录", "Game log"), Book);
        pagination(int(g.log.size()), 12, 755);
    } else {
        Rect b{907, 677, 465, 196};
        frame(b, 21, rgb(0xf6fbff), 4);
        icon(Book, 940, 709, 28);
        text(tr("对局记录", "Game log"), 966, 708, 20, ink, 0);
        text(tr("全部", "All"), 1321, 708, 16, grey, 1);
        icon(Arrow, 1339, 709, 17, 0, grey);
        hit(b, History);
        r.fill({932, 733, 415, 2}, rgb(0xd3e3e7));
    }
    const float x = expanded ? 331.f : 934.f;
    const int start = expanded ? offset : 0;
    int row = 0;
    for (int j = start; j < int(g.log.size()) && row < (expanded ? 12 : 4); ++j) {
        const auto& e = g.log[g.log.size() - 1 - j];
        if (!expanded && g.players[e.player].bot && (e.type == Event::StockBuy || e.type == Event::StockSell))
            continue;
        const int i = row++;
        const float y = expanded ? 198.f + i * 45 : 758.f + i * 30;
        if (expanded && i % 2 == 0) box({x - 15, y - 19, 766, 41}, 11, rgb(0xf3ebdc));
        icon(Dot, x + 4, y, 10, 0, e.type == Event::Start || e.type == Event::Draw ? gold : team[e.player]);
        text(tr("第 ", "D") + number(e.day) + tr(" 天", ""), x + 19, y - 1, expanded ? 18 : 15, grey, 0, 65);
        text(caption(e), x + (expanded ? 121 : 88), y - 1, expanded ? 21 : 17, expanded || !i ? ink : grey, 0,
             expanded ? 600.f : 329.f);
    }
}
} // namespace rich
