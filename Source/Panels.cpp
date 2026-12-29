#include "Table.hpp"
#include <algorithm>
#include <cmath>

namespace rich {
using enum Action;

void Table::dialog() {
    if (page() >= Page::Switchboard || page() == Page::Help) {
        familyView();
        return;
    }
    switch (page()) {
    case Page::TravelDesk: travelView(); break;
    case Page::Collection: collection(); break;
    case Page::Ranking: ranking(); break;
    case Page::Quit:
        frame({394, 298, 612, 304}, 27, paper, 9);
        text(tr("退出游戏？", "Quit game?"), 700, 379, 35);
        button({442, 472, 240, 59}, tr("返回", "Back"), Close, ice);
        button({714, 472, 240, 59}, tr("退出", "Quit"), Confirm, red);
        break;
    case Page::Shop:
    case Page::Auction:
    case Page::Negotiation:
    case Page::Business:
    case Page::Defense: marketView(); break;
    case Page::Bulletin: bulletin(); break;
    case Page::Editor: editorView(); break;
    case Page::Room: roomView(); break;
    case Page::Stocks: stocksView(); break;
    case Page::Assets: assetsView(); break;
    case Page::Lotto: lotteryView(); break;
    case Page::Result: resultView(); break;
    case Page::Card:
    case Page::Debt:
    case Page::Winner: eventView(); break;
    case Page::History: feed(true); break;
    case Page::Info: detailsView(); break;
    case Page::Board: break;
    default: optionsView(); break;
    }
}

void Table::panel(Rect b, std::string_view title, int sprite, bool close) {
    frame(b, 30, paper, 9);
    icon(sprite, b.x + 52, b.y + 43, 46, 0,
         sprite == Gear                                       ? blue
         : sprite == Pin || sprite == Book || sprite == Spark ? ink
                                                              : white);
    text(title, b.x + 88, b.y + 41, 30, ink, 0, b.w - 180);
    r.fill({b.x + 30, b.y + 81 + slide, b.w - 60, 2}, rgb(0xe1dac9));
    if (close) {
        const Rect area{b.x + b.w - 69, b.y + 19, 48, 48};
        hit(area, Close);
        icon(Dot, area.x + 24, area.y + 24, 46, 0, hot(area) ? red : ink);
        icon(Cross, area.x + 24, area.y + 24, 28);
    }
}

void Table::pagination(int count, int rows, float y) {
    if (count <= rows) return;
    button({567, y, 58, 39}, "<", Prev, ice, offset > 0);
    button({775, y, 58, 39}, ">", Next, ice, offset + rows < count);
    text(number(offset / rows + 1) + " / " + number((count + rows - 1) / rows), 700, y + 18, 19);
}

void Table::ranking() {
    panel({157, 70, 1086, 752}, tr("资产排行", "Standings"), Crown);
    const std::string rule = g.modern ? std::string(endings[int(g.rules.goal)](g.english))
                             : g.race ? tr("第 30 天按总资产结算", "Day 30 net worth wins")
                                      : tr("最后一名未破产的玩家获胜", "Last player standing wins");
    text(rule, 1134, 112, 18, grey, 1, 501);
    const Label columns[]{{"席位", "Player"},  {"现金", "Cash"},    {"股票", "Stocks"}, {"房产变现", "Deeds"},
                          {"总资产", "Total"}, {"免租", "Shields"}, {"出狱卡", "Keys"}};
    constexpr float cols[]{275, 508, 653, 788, 948, 1053, 1150};
    for (int i = 0; i < 7; ++i)
        if ((i != 2 || g.on(Module::Stocks)) && (i != 5 || g.on(Module::Items)))
            text(columns[i](g.english), cols[i], 196, 18, grey, i == 0 ? 0.f : i < 5 ? 1.f : .5f);
    std::vector<int> order;
    for (int i = 0; i < g.count(); ++i) order.push_back(i);
    std::ranges::stable_sort(order, [&](int a, int b) {
        if (g.players[a].out != g.players[b].out) return !g.players[a].out;
        return g.netWorth(a) > g.netWorth(b);
    });
    for (int j = 0; j < g.count(); ++j) {
        const int id = order[j];
        const auto& p = g.players[id];
        const float y = 249.f + j * 61;
        box({191, y - 27, 1018, 55}, 13,
            p.out    ? rgb(0xe4ded3)
            : j == 0 ? rgb(0xffe394)
            : j % 2  ? ice
                     : rgb(0xeaf2fa));
        text(number(j + 1), 211, y, 19);
        face(id, 249, y, 56);
        text(name(id), 282, g.skills ? y - 10 : y, 18, team[g.color(id)], 0, 98);
        if (g.skills) text(perks[g.actor(id)](g.english), 282, y + 13, 14, grey, 0, 117);
        const Money total = g.netWorth(id), held = g.investments(id);
        const Money values[]{p.cash, held, total - held - p.cash, total};
        for (int k = 0; k < 4; ++k)
            if (k != 1 || g.on(Module::Stocks))
                text(p.out ? (k == 3 ? tr("已出局", "Out") : "—") : cash(values[k]), cols[k + 1], y,
                     k == 3 ? 22 : 19, k == 3 ? green : ink, 1, 126);
        if (g.on(Module::Items)) text(number(p.shields), cols[5], y, 18);
        text(number(p.keys), cols[6], y, 18);
    }
    text(!g.on(Module::Stocks)
             ? tr("总资产为现金加上房产出售净额。", "Net worth equals cash plus net resale value.")
             : tr("总资产按现金、股票市值和房产出售净额计算。",
                  "Net worth includes cash, shares and the net resale value of deeds."),
         700, 766, 19, grey);
}

void Table::graph(int i, Rect b, Color color) {
    const auto& h = g.market[i].history;
    const auto [low, high] = std::ranges::minmax(h);
    const auto point = [&](int j) {
        return Point{b.x + j * b.w / (float(h.size()) - 1),
                     b.y + b.h * (high == low ? .5f : float(high - h[j]) / (high - low))};
    };
    const bool large = b.w > 100;
    if (large) {
        for (int j = 0; j < 5; ++j) r.fill({b.x, b.y + slide + j * b.h / 4, b.w, 1}, rgb(0xc9d6dc));
    }
    for (int j = 1; j < int(h.size()); ++j) {
        Point a = point(j - 1), c = point(j);
        const float width = large ? 2.f : 1.f;
        r.triangle({a.x, a.y + slide - width}, {a.x, a.y + slide + width}, {c.x, c.y + slide - width}, color);
        r.triangle({c.x, c.y + slide + width}, {a.x, a.y + slide + width}, {c.x, c.y + slide - width}, color);
        if (large) icon(Dot, c.x, c.y, 10, 0, color);
    }
}

void Table::stocksView() {
    panel({141, 63, 1118, 764}, tr("股票市场", "Stock market"), Chart);
    const auto& p = g.players[self()];
    text(tr("可用现金  ", "Cash  ") + cash(p.cash), 1164, 105, 24, p.cash < 0 ? red : green, 1);
    text(tr("公司", "Company"), 194, 177, 17, grey, 0);
    text(tr("股价", "Price"), 464, 177, 17, grey, 1);
    text(tr("走势", "Trend"), 550, 177, 17, grey);
    text(tr("持有", "Shares"), 703, 177, 17, grey, 1);
    const auto change = [&](int i) {
        const auto& h = g.market[i].history;
        return h.back() - h[h.size() - 2];
    };
    for (int i = 0; i < stocks; ++i) {
        const Rect b{174, 199.f + 49 * i, 552, 47};
        hit(b, SelectStock, i);
        const bool chosen = stock == i;
        const Color tint = change(i) < 0 ? red : change(i) > 0 ? green : grey;
        if (chosen || hot(b) || i % 2 == 0) box(b, 11, chosen ? rgb(0xffe693) : hot(b) ? ice : rgb(0xf0ede4));
        text(stockName(i), 194, b.y + 22, 20, ink, 0, 178);
        text(cash(g.market[i].price()), 464, b.y + 22, 20, tint, 1, 90);
        graph(i, {505, b.y + 12, 90, 23}, tint);
        text(number(p.shares[i]), 703, b.y + 22, 19, p.shares[i] ? ink : grey, 1, 96);
    }
    const auto price = g.market[stock].price();
    const auto delta = change(stock);
    const Color tint = delta < 0 ? red : delta > 0 ? green : grey;
    box({753, 173, 467, 617}, 21, rgb(0xe9f2f4));
    text(stockName(stock), 785, 212, 26, ink, 0, 259);
    text(cash(price), 1187, 213, 28, ink, 1, 139);
    text(tr("波动率 ", "Volatility ") + number(listings[stock].volatility) + "%", 785, 252, 18, grey, 0);
    text(tr("今日 ", "Today ") + (delta > 0 ? "+" : "") + number(delta), 1187, 252, 18, tint, 1);
    const auto& history = g.market[stock].history;
    const auto [low, high] = std::ranges::minmax(history);
    text(number(high), 837, 292, 15, grey, 1, 57);
    if (high != low) text(number(low), 837, 405, 15, grey, 1, 57);
    graph(stock, {855, 292, 330, 113}, tint);
    text(tr("近 ", "Last ") + number(history.size()) + tr(" 个报价", " prices"), 785, 435, 16, grey, 0);
    text(tr("持仓 ", "Held ") + cash(price * p.shares[stock]), 1187, 435, 17, ink, 1, 225);
    constexpr int steps[]{1, 10, 100};
    for (int k = 0; k < 3; ++k)
        button({781.f + 139 * k, 474, 131, 43}, tr("每次 ", "Step ") + number(steps[k]), Step,
               increment == steps[k] ? gold : white, true, steps[k], 17);
    button({781, 540, 66, 50}, "-", Fewer, white, quantity > 1, 0, 27);
    button({1124, 540, 66, 50}, "+", More, white, quantity < maxShares, 0, 27);
    text(number(quantity) + tr(" 股", " shares"), 987, 561, 25, ink, .5f, 258);
    text(tr("交易额 ", "Total ") + cash(quantity * price), 987, 620, 21, grey, .5f, 399);
    const bool buy = g.phase != Phase::Debt && p.cash >= price && p.shares[stock] < maxShares;
    const auto owned = p.shares[stock];
    button({781, 650, 199, 39}, tr("最大买入", "Max buy"), All, white, buy, 0, 16);
    button({991, 650, 199, 39}, tr("全部持股", "All held"), All, white, owned > 0, 1, 16);
    button({781, 706, 199, 58}, tr("买入", "Buy"), BuyShares, green,
           buy && quantity * price <= p.cash && quantity + owned <= maxShares);
    button({991, 706, 199, 58}, tr("卖出", "Sell"), SellShares, red, owned >= quantity);
}

void Table::assetsView() {
    panel({180, 73, 1040, 745}, tr("我的资产", "My assets"), House);
    const auto& p = g.players[self()];
    const auto total = g.netWorth(self());
    const auto assets = g.investments(self());
    const std::string labels[]{tr("可用现金", "Cash"),
                               g.on(Module::Stocks) ? tr("股票市值", "Stocks") : tr("地产数量", "Properties"),
                               tr("房产变现价", "Deed resale"), tr("变现总额", "Net worth")};
    const Money values[]{p.cash, assets, total - assets - p.cash, total};
    for (int i = 0; i < 4; ++i) {
        const float x = 327.f + 248 * i;
        box({x - 113, 180, 225, 93}, 15, i == 3 ? rgb(0xffe798) : rgb(0xe7f0f2));
        text(labels[i], x, 204, 17, grey);
        text(i == 1 && !g.on(Module::Stocks) ? number(g.propertyCount(self())) : cash(values[i]), x, 241, 24,
             values[i] < 0 ? red : ink, .5f, 207);
    }
    const int count = g.propertyCount(self());
    if (!count) {
        icon(House, 700, 432, 123);
        text(tr("还没有房产", "No properties yet"), 700, 535, 30);
        text(tr("停在无主城市时可以购买地块", "Land on an unowned city to buy it."), 700, 587, 21, grey);
        button({568, 669, 264, 57}, tr("返回", "Back"), Close);
        return;
    }
    text(tr("城市", "City"), 233, 309, 17, grey, 0);
    text(tr("等级", "Level"), 445, 309, 17, grey);
    text(tr("租金", "Rent"), 618, 309, 17, grey, 1);
    text(tr("抵押或赎回", "Mortgage / redeem"), 796, 309, 17, grey);
    text(tr("出售到手", "Net sale"), 1055, 309, 17, grey);
    int row = -offset;
    for (int i = 0; i < g.size(); ++i) {
        const auto& d = g.deeds[i];
        if (d.owner != self()) continue;
        const int line = row++;
        if (line < 0 || line >= 7) continue;
        const float y = 354.f + 56 * line;
        if (line % 2 == 0) box({213, y - 24, 974, 52}, 12, rgb(0xf1ecdf));
        text(tileName(i), 233, y, 20, ink, 0, 160);
        text("Lv." + number(d.level), 445, y, 20);
        text(d.mortgaged ? tr("已抵押", "Mortgaged") : cash(g.rent(i)), 618, y, 20, d.mortgaged ? grey : green, 1,
             128);
        const int price = g.tiles[i].price;
        const int cost = d.mortgaged ? price * 3 / 5 : price / 2;
        const auto label = d.mortgaged ? tr("赎回  -", "Redeem  -") : tr("抵押  +", "Mortgage  +");
        button({670, y - 21, 252, 41}, label + cash(cost), Mortgage, ice, !d.mortgaged || p.cash >= cost, i, 18);
        button({944, y - 21, 223, 41}, tr("出售  +", "Sell  +") + cash(g.salePrice(i)), Sell, gold, true, i, 18);
    }
    pagination(count, 7, 736);
    if (count <= 7)
        text(tr("抵押可获得地价的 50%，赎回需要 60%。抵押期间免租。",
                "Mortgage for 50% of land price. Redeem for 60%. No rent while mortgaged."),
             700, 759, 18, grey);
}
void Table::lotteryView() {
    panel({291, 63, 818, 767}, tr("大乐透", "Lottery"), TicketIcon);
    const auto& p = g.players[self()];
    text(tr("现金  ", "Cash  ") + cash(p.cash), 1011, 105, 21, green, 1);
    box({324, 167, 752, 111}, 18, rgb(0xffdf90));
    icon(Crown, 386, 217, 64);
    text(tr("本期奖池", "Jackpot"), 439, 195, 18, grey, 0);
    text(cash(g.jackpot), 439, 239, 33, ink, 0, 310);
    text(number(g.untilDraw) + tr(" 天后开奖", " days to draw"), 1047, 202, 22, ink, 1);
    const auto last = g.lastDraw == Ticket{} ? tr("暂无", "Pending") : ticketText(g.lastDraw);
    text(tr("上期  ", "Last draw  ") + last, 1047, 244, 18, grey, 1);
    text(tr("任选三个不同号码，每注 ", "Pick three numbers for ") + cash(g.ticketPrice()), 700, 313, 22);
    for (int i = 0; i < 10; ++i) {
        const int n = i + 1;
        const float x = 376.f + 72 * i;
        const bool marked = std::ranges::find(picks, n) != picks.end();
        const Rect b{x - 30, 345, 60, 60};
        const bool enabled = marked || !validTicket(picks);
        if (enabled) hit(b, Number, n);
        icon(Dot, x, 378, 60, 0, enabled && hot(b) ? blue : ink);
        icon(Dot, x, 375, 55, 0, marked ? rgb(0xff83a0) : enabled ? white : rgb(0xe1e6e6));
        text(number(n), x, 373, 24, enabled ? ink : grey);
    }
    button({367, 438, 200, 57}, tr("机选", "Quick pick"), Pick, ice);
    button({587, 438, 445, 57}, tr("购买一注  ", "Buy ticket  ") + cash(g.ticketPrice()), Purchase, gold,
           validTicket(picks) && p.cash >= g.ticketPrice() && p.tickets.size() < ticketLimit);
    text(tr("中一个返 $300，两个得 $1,500，三个赢得奖池",
            "Win $300 for one match, $1,500 for two, or the jackpot for three."),
         700, 536, 18, grey, .5f, 730);
    r.fill({329, 566 + slide, 743, 2}, rgb(0xe1dac9));
    text(tr("我的彩票  ", "My tickets  ") + number(Money(p.tickets.size())), 348, 601, 21, ink, 0);
    text(g.phase == Phase::Lottery ? tr("关闭后结束回合", "Close to end turn")
                                   : tr("每七天开奖", "Draw every seven days"),
         1049, 601, 17, grey, 1);
    if (p.tickets.empty()) text(tr("本期还没有购票", "No tickets for this draw"), 700, 687, 22, grey);
    for (int i = 0; i < 3 && i + offset < int(p.tickets.size()); ++i) {
        const float y = 649.f + i * 40;
        box({350, y - 17, 700, 36}, 12, rgb(0xffe3e8));
        text("#" + number(Money(p.tickets.size()) - i - offset), 385, y, 18, grey, 0);
        text(ticketText(p.tickets[p.tickets.size() - 1 - i - offset]), 700, y, 20, ink);
        icon(TicketIcon, 1012, y, 33);
    }
    pagination(int(p.tickets.size()), 3, 761);
}

void Table::resultView() {
    panel({355, 158, 690, 582}, tr("大乐透开奖", "Lottery draw"), TicketIcon);
    text(tr("本期中奖号码", "Winning numbers"), 700, 289, 22, grey);
    for (int i = 0; i < 3; ++i) {
        const float x = 588.f + 112 * i;
        const float old = slide;
        const float u = std::clamp((pageTime - .08f * i) * 3, 0.f, 1.f);
        slide -= std::round(23 * (1 - u) * std::cos(u * 10));
        icon(Dot, x, 379, 98, 0, ink);
        icon(Dot, x, 377, 89, 0, gold);
        icon(Spark, x - 24, 353, 13);
        text(number(g.lastDraw[i]), x, 374, 37);
        slide = old;
    }
    text(tr("已购 ", "Tickets  ") + number(issued) + tr(" 注，单注最多命中 ", "      Best match  ") +
             number(bestMatch) + tr(" 个", " / 3"),
         700, 475, 20, grey);
    const std::string title = bestMatch == 3   ? tr("头奖！", "Jackpot! ")
                              : bestMatch == 0 ? tr("本期未中奖", "No matches this week")
                                               : tr("本期奖金  ", "You won  ");
    text(title + (prize ? cash(prize) : ""), 700, 550, 36, prize ? green : ink, .5f, 605);
    button({527, 628, 346, 65}, tr("继续游戏", "Continue"), Close);
}

void Table::eventView() {
    if (page() == Page::Card) {
        const bool fate = g.card < perDeck;
        const auto& card = deck[g.card];
        const float t = std::min(1.f, elapsed / .64f);
        if (t < .96f) {
            models.card(r, fate, t, slide);
            return;
        }
        const int symbol = fate ? Orb : Question;
        const Color color = fate ? rgb(0xdbc7ff) : rgb(0xffdc75);
        frame({398, 167, 604, 556}, 29, paper, 9);
        for (int i : {-1, 1})
            for (int j : {-1, 1}) icon(Spark, 700 + i * 259.f, 444 + j * 233.f, 32, 0, color);
        const auto title = name(g.turn) + (fate ? tr("的命运卡", " drew Fate") : tr("的机会卡", " drew Chance"));
        box({581, 200, 238, 46}, 22, color);
        text(title, 700, 221, 21);
        icon(symbol, 700, 339, 134, -6);
        text(card.title(g.english), 700, 464, 37, ink, .5f, 553);
        auto detail = std::string(card.detail(g.english));
        if (g.target >= 0) detail += tileName(g.target);
        text(detail, 700, 534, 23, grey, .5f, 546);
        if (mine())
            button({518, 608, 364, 71}, tr("收下卡片", "Apply card"), Flip, color, true, 0, 25);
        else
            button({518, 608, 364, 71},
                   g.current().bot && (!online() || lan.owner()) ? tr("继续", "Continue")
                                                                 : tr("返回棋盘", "Back to board"),
                   Flip, color);
        particles({700, 334}, (elapsed - .59f) / .87f, 24);
        return;
    }
    if (page() == Page::Debt) {
        panel({339, 180, 722, 547}, tr("资金不足", "Cash shortfall"), Coin, false);
        text(tr("还需筹集", "Amount still needed"), 700, 314, 22, grey);
        text(cash(-g.current().cash), 700, 380, 52, red);
        text(tr("可变现资产  ", "Liquid assets  ") + cash(g.netWorth(self()) - g.current().cash), 700, 447, 23);
        text(!g.on(Module::Stocks) ? tr("抵押或出售地产后自动还款", "Mortgage or sell a property to settle.")
                                   : tr("出售股票、抵押或卖出房产后自动还款",
                                        "Sell shares or mortgage or sell a property to settle."),
             700, 507, 20, grey);
        button({379, 557, 310, 63}, tr("处理房产", "Properties"), Properties, gold, g.propertyCount(self()) > 0);
        if (g.on(Module::Stocks))
            button({711, 557, 310, 63}, tr("卖出股票", "Sell shares"), Market, ice, g.investments(self()) > 0);
        button({591, 646, 218, 47}, g.assisted() ? tr("申请援助", "Get help") : tr("宣告破产", "Concede"),
               Forfeit, white, true, 0, 19);
        return;
    }
    frame({385, 130, 630, 629}, 32, paper, 10);
    icon(Crown, 700, 208, 104, -9);
    face(g.champion, 700, 341, 210);
    text(!observer() && (!g.hotSeat() || online()) && g.champion == self()
             ? tr("你赢了！", "You won!")
             : name(g.champion) + tr("获胜！", " wins!"),
         700, 501, 44);
    text(tr("第 ", "Day ") + number(g.day) + tr(" 天      总资产 ", "      Net worth ") +
             cash(g.netWorth(g.champion)),
         700, 566, 22, grey);
    if (online())
        button({531, 629, 338, 76}, tr("退出房间", "Leave room"), Confirm, gold, true, 0, 28);
    else {
        button({443, 629, 224, 76}, tr("主菜单", "Main menu"), Home, ice);
        button({682, 629, 274, 76}, tr("再来一局", "Play again"), Confirm, gold, true, 0, 26);
    }
}

void Table::detailsView() {
    const auto& t = g.tiles[selected];
    const auto& d = g.deeds[selected];

    panel({399, 199, 602, 502}, tileName(selected), symbolFor(t.kind));
    if (t.kind == Kind::City) {
        const auto owner = d.owner == -1 ? tr("待售", "For sale") : name(d.owner) + "    Lv." + number(d.level);
        text(owner, 800, 335, 29, d.owner == -1 ? ink : team[g.color(d.owner)], .5f, 315);
        if (g.on(Module::Development) && d.owner >= 0)
            text(std::string(developments[int(d.use)].name(g.english)) +
                     (d.closed                        ? tr("   停业", "   Closed")
                      : g.district(selected, d.owner) ? tr("   街区加成", "   District bonus")
                                                      : ""),
                 800, 371, 17, green, .5f, 314);
        if (g.modern) {
            const int group = g.setId(selected);
            box({431, 508, 179, 31}, 12, team[group % 8]);
            text(tr("街区 ", "Set ") + number(group + 1), 520, 523, 16, white, .5f, 146);
            if (!g.on(Module::Development) || d.owner < 0) {
                std::string same;
                for (int j = 0; j < g.size(); ++j)
                    if (j != selected && g.setId(j) == group) same += (same.empty() ? "" : " / ") + tileName(j);
                text(d.owner >= 0 && g.district(selected, d.owner) ? tr("街区租金 +25%", "Set rent +25%")
                                                                   : tr("同组  ", "Set  ") + same,
                     800, 370, 17, green, .5f, 313);
            }
        }
        models.building(r, d.level, {518, 405 + slide}, 196, -.6f + time * .51f,
                        g.modern && d.level == maxLevel && d.use == Use::Home ? Use::Hotel : d.use);
        const std::string labels[]{tr("地价", "Land price"), tr("租金", "Rent"), tr("升级后租金", "Next rent")};
        const std::string values[]{cash(t.price),
                                   d.mortgaged ? tr("已抵押", "Mortgaged") : cash(g.rent(selected)),
                                   d.level < maxLevel && !d.mortgaged ? cash(3 * g.rent(selected)) : "—"};
        for (int j = 0; j < 3; ++j) {
            text(labels[j], 641, 406.f + 57 * j, 20, grey, 0, 149);
            text(values[j], 937, 406.f + 57 * j, 23, ink, 1);
        }
    } else {
        icon(symbolFor(t.kind), 700, 383, 126);
        const Label rules[]{
            {"每次经过起点领取 $2,000 工资", "Collect $2,000 whenever you pass Start."},
            {"", ""},
            {"可选三个号码购买一注彩票", "Choose three numbers to buy a ticket."},
            {"抽取一张命运卡", "Draw a Fate card."},
            {"抽取一张机会卡", "Draw a Chance card."},
            {"路过探访，无需服刑", "Just visiting. No penalty."},
            {"免费停车，下一回合休息", "Park here and miss your next turn."},
            {"直接入狱，暂停两回合", "Go to jail and miss two turns."},
            {"直达对站，越过起点照领工资", "Ride to the opposite station. Collect salary if passing Start."},
            {"获得一次免租，可叠加，付租时自动使用", "Gain one automatic rent shield. Shields stack."},
            {"领取现金的 10%，最少 $300，最多 $2,000", "Earn 10% interest, from $300 to $2,000."},
            {"支付 $600 到聚宝盆", "Pay $600 to the common fund."},
            {"领取全部路桥费和 $500 奖励", "Collect the common fund plus $500."},
            {"立即再前进三格并结算落点", "Move three more spaces and resolve your landing."}};
        if (t.kind == Kind::Toll || t.kind == Kind::Pool)
            text(tr("聚宝盆 ", "Fund ") + cash(g.fund), 700, 551, 20, green);
        const auto rule = t.kind == Kind::Ferry && g.traffic()
                              ? tr("交通网络已启用，请在站点换乘", "Use the marked transport stops to transfer.")
                          : t.kind == Kind::Start && g.hasPlan()
                              ? tr("主路经过时领工资  ", "Road salary  ") + cash(g.journey.map->plan.payday)
                              : std::string(rules[int(t.kind)](g.english));
        text(rule, 700, 506, 23, grey, .5f, 534);
    }
    if (g.traffic()) {
        const int branch = g.on(Module::Branches) ? g.journey.map->branch(selected) : -1;
        const auto next = branch >= 0 ? tr("  支路通往 ", "   Branch to ") + tileName(branch) : "";
        text((g.on(Module::Transport) ? hubName(selected) : tileName(selected)) + next, 700, 559, 17, green, .5f,
             520);
    }
    button({562, 590, 276, 65}, tr("返回棋盘", "Back to board"), Close);
}

void Table::optionsView() {
    if (page() == Page::Settings) {
        panel({370, 122, 660, atTitle ? 615.f : 659.f}, tr("游戏设置", "Settings"), Gear);
        const Rect muteButton{772, 142, 169, 45};
        hit(muteButton, Mute);
        box(muteButton, 17, g.muted ? rgb(0xffccbb) : hot(muteButton) ? gold : ice);
        icon(g.muted ? Silent : Volume, 797, 164, 25, 0, ink);
        text(g.muted ? tr("已静音", "Muted") : tr("声音开启", "Sound on"), 824, 163, 17, ink, 0, 109);

        text(tr("语言", "Language"), 417, 247, 22, ink, 0);
        button({640, 222, 343, 49}, g.english ? "简体中文" : "English", Language, ice);
        const auto levelRow = [&](float y, int level, Action control, std::string_view label, Color color) {
            text(label, 417, y, 21, ink, 0, 132);
            text(number(level * 10) + "%", 605, y, 18, g.muted ? grey : ink, 1);
            button({640, y - 21, 50, 42}, "-", control, white, level > 0, -1, 27);
            button({933, y - 21, 50, 42}, "+", control, white, level < 10, 1, 24);
            for (int n = 0; n < 10; ++n) {
                Rect area{700.f + 22 * n, y - 19, 22, 38};
                hit(area, control, n + 1 - level);
                const Color fill = hot(area) ? gold : n < level ? (g.muted ? grey : color) : rgb(0xd5e2e7);
                box({area.x + 3, y - 12, 17, 26}, 6, fill);
            }
        };
        levelRow(312, musicLevel, MusicLevel, tr("背景音乐", "Music"), blue);
        levelRow(373, effectLevel, EffectLevel, tr("操作与事件", "Effects"), green);
        button({772, 505, 148, 55}, smart ? tr("AI 简看", "Brief AI") : tr("AI 全程", "Full AI"), SmartView,
               smart ? gold : ice, !online() || lan.owner(), 0, 18);
        text(tr("回合速度", "Turn speed"), 417, 433, 21, ink, 0);
        button({839, 410, 144, 45}, highQuality ? tr("精细画质", "High") : tr("标准画质", "Standard"), Quality,
               highQuality ? gold : ice, true, 0, 17);
        button({640, 410, 183, 45}, paceLabel(), Speed, ice, !online() || lan.owner());
        const Label hints[]{{"放慢掷骰和移动，留出时间查看每步结果", "Longer rolls, moves and result pauses"},
                            {"以适中速度自动推进回合", "Automatic turns at a moderate pace"},
                            {"加快动画与等待，适合多人对局", "Shorter waits and faster animation"},
                            {"动画自动播放，关键步骤按空格继续", "Press Space at each decision and result"}};
        text(online() && !lan.owner() ? tr("由房主控制回合节奏", "The host controls the pace")
                                      : std::string(hints[int(g.pace)](g.english)),
             700, 479, 17, grey, .5f, 560);
        button({479, 505, 277, 55}, tr("游戏百科", "Game guide"), Help, white);
        button({390, atTitle ? 676.f : 731.f, 184, 40},
               largeText ? tr("大字  开", "Large  On") : tr("大字  关", "Large  Off"), TextScale,
               largeText ? gold : ice, true, 0, 16);
        button({585, atTitle ? 676.f : 731.f, 212, 40},
               narrator ? tr("语音播报  开", "Speech  On") : tr("语音播报  关", "Speech  Off"), Narrate,
               narrator ? gold : ice, true, 0, 16);
        button({808, atTitle ? 676.f : 731.f, 192, 40},
               firstTips ? tr("操作提示  开", "Hints  On") : tr("操作提示  关", "Hints  Off"), Tips,
               firstTips ? gold : ice, true, 0, 16);
        if (!atTitle)
            button({479, 579, 441, 55}, online() ? tr("联机房间", "LAN room") : tr("返回主菜单", "Main menu"),
                   online() ? Rooms : Home, rgb(0xffd4a5));
        button({479, atTitle ? 600.f : 657.f, 441, 65},
               atTitle ? tr("返回主菜单", "Back to menu") : tr("继续游戏", "Resume"), Close);
    } else {
        const bool quit = page() == Page::Forfeit;
        frame({390, 279, 620, 336}, 28, paper, 8);
        text(quit && g.assisted() ? tr("放弃资产并获得援助？", "Give up assets for aid?")
             : quit               ? tr("确认破产？", "Concede this game?")
                                  : tr("重新开始？", "Start a new game?"),
             700, 349, 33);
        text(quit && g.assisted()
                 ? tr("交回地产和投资后，带 $4,000 继续游戏", "Return assets and continue with $4,000.")
             : quit ? tr("你会退出本局竞争", "You will be eliminated.")
                    : std::string(routes[route](g.english)) + "    " + number(seats) +
                          tr(" 人，新局将覆盖进度", " seats. Replaces the solo save."),
             700, 427, 22, grey, .5f, 560);
        button({434, 502, 251, 61}, tr("取消", "Cancel"), Close, ice);
        button({711, 502, 251, 61}, tr("确认", "Confirm"), Confirm, red);
    }
}
} // namespace rich
