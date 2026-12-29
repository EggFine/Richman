#include "Table.hpp"
#include <algorithm>
#include <cmath>

namespace rich {
using enum Action;

void Table::draw() {
    buttons.begin();
    r.begin(rgb(0xb2eafa));
    if (page() == Page::Exercise) {
        lessonView();
        focusBorder();
        return;
    }
    if (atTitle)
        menu();
    else {
        backdrop();
        cityView();
        if (deciding() && !replaying())
            routing();
        else
            side();
    }
    if (replaying()) playbackBar();
    if (page() != Page::Board && page() != Page::Menu) {
        buttons.begin();
        const float t = std::min(1.f, pageTime * 6);
        r.fill({0, 0, 1400, 900}, rgb(0x061730, uint8_t(90 + 75 * t)));
        slide = std::round((1 - t) * (1 - t) * 18);
        dialog();
        slide = 0;
        if (!replaying() && g.modern) {
            switch (page()) {
            case Page::Stocks:
            case Page::Assets:
            case Page::Lotto:
            case Page::Card:
            case Page::Auction:
            case Page::Negotiation:
            case Page::Business:
            case Page::Shop:
            case Page::Defense:
            case Page::Bulletin:
            case Page::TravelDesk:
            case Page::Info:
            case Page::Ranking:
            case Page::Debt: helpButton(1249, 5); break;
            default: break;
            }
        }
        if (page() == Page::Winner || (page() == Page::Result && prize > 0)) {
            const float clock = std::fmod(pageTime, 2.9f);
            particles({552, 381}, clock / 1.35f, 55, true);
            particles({874, 331}, (clock - .13f) / 1.35f, 55, true);
        }
    }
    focusBorder();
    if (saveFailed || tapeFull) {
        box({427, 10, 546, 40}, 16, red);
        text(tapeFull ? tr("回放存储已满", "Replay storage is full")
                      : tr("存档不可用，本局进度可能丢失", "Save unavailable. Progress may be lost."),
             700, 29, 18, white);
    }
}

void Table::side() {
    if (g.modern && !replaying()) {
        familySide();
        return;
    }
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
    text(name(id), 1046, y + 28, 23, team[g.color(id)], 0, 129);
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
    case Event::RouteChosen: return who + tr(" 经由", " via ") + where() + (e.amount ? "  -" + value : "");
    case Event::TicketIssued: return who + tr(" 获取登机资格", " has a boarding pass");
    case Event::Depart: return who + tr(" 飞往", " flies to ") + where() + "  " + value;
    case Event::NextPort: return who + tr(" 抵达", " arrives at ") + where();
    case Event::Loaded: return who + tr(" 接单前往", " ships to ") + where() + "  -" + value;
    case Event::Delivered: return who + tr(" 交货赚得 ", " delivers for ") + value;
    case Event::Expired: return who + tr(" 货单超时，损失押金 ", " missed delivery  ") + value;
    case Event::Tender: return hubName(i) + tr(" 经营权开拍", " licence up for bid");
    case Event::Licensed: return who + tr(" 竞得", " won ") + hubName(i) + "  " + value;
    case Event::Commission: return who + tr(" 取得分成 ", " earns fees ") + value;
    case Event::TransitNews: return std::string(trafficNews[i](g.english));
    case Event::Rescued: return who + tr(" 获得援助 ", " received help ") + value;
    case Event::Extension: return who + tr(" 货单延长一回合", " deadline extended");
    case Event::Start:
        return tr("新对局开始，每人获得 ", "Starting cash  ") +
               cash(g.hasPlan() ? g.journey.map->plan.startCash : 15000);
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
    case Event::Limit: return name(i) + tr(" 赢得比赛 ", " wins the game ") + value;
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
        icon(Dot, x + 4, y, 10, 0,
             e.type == Event::Start || e.type == Event::Draw ? gold : team[g.color(e.player)]);
        text(tr("第 ", "D") + number(e.day) + tr(" 天", ""), x + 19, y - 1, expanded ? 18 : 15, grey, 0, 65);
        text(caption(e), x + (expanded ? 121 : 88), y - 1, expanded ? 21 : 17, expanded || !i ? ink : grey, 0,
             expanded ? 600.f : 329.f);
    }
}
} // namespace rich
