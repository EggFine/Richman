#include "Table.hpp"
#include <algorithm>
#include <cmath>

namespace rich {
using enum Action;
namespace {
constexpr int itemIcon[]{Die + 4, Siren, TicketIcon, Orb, Key, Bars, House};
}

void Table::controls() {
    const bool active = mine() && g.phase == Phase::Ready;
    const auto& p = g.players[self()];
    const bool management = g.advanced;
    const std::string label[]{
        tr("道具", "Items"), tr("交易", "Deal"), tr("经营", "Develop"), tr("3D 城市", "3D city"),
        online() ? (smart ? tr("全程", "Full") : tr("简看", "Brief")) : tr("回放", "Replay")};
    const int icons[]{TicketIcon, Coin, House, Car, SpeedIcon};
    const Action actions[]{Store, Barter, Develop, CityView, online() ? SmartView : Replay};
    const int first = management ? 0 : 3;
    for (int i = first; i < 5; ++i) {
        const bool enabled = i == 1   ? active && !g.offered
                             : i == 4 ? (online() ? lan.owner() : tape.size() > 1)
                                      : true;
        Rect b{management ? 157.f + i * 118 : 502.f + (i - first) * 121, management ? 260.f : 218.f, 111, 41};
        if (enabled) hit(b, actions[i]);
        const bool over = enabled && page() == Page::Board && hot(b);
        frame(b, 14, !enabled ? rgb(0xc3d0da) : over ? gold : paper, 3);
        icon(icons[i], b.x + 23, b.y + 20, 25, 0, i == 4 ? blue : white);
        text(label[i], b.x + 70, b.y + 19, 17, enabled ? ink : grey, .5f, 68);
    }
    if (management) {
        const auto news = std::string(headlines[g.news](g.english));
        const Rect headline{375, 221, 178, 30};
        hit(headline, ReadNews);
        box(headline, 13, hot(headline) ? blue : ink);
        text(news + "  >", 464, 235, 16, gold, .5f, 163);
        if (active && p.shields > 0) {
            box({582, 222, 139, 30}, 14, green);
            text(tr("免租 ", "Shields  ") + number(p.shields), 651, 235, 16, white);
        }
    }
}

int Table::cycleDeed(int owner, int from, int direction, bool allowNone) const {
    if (owner < 0 || owner >= g.count()) return -1;
    for (int j = 0; j <= g.size(); ++j) {
        from = (from + 1 + direction + g.size() + 1) % (g.size() + 1) - 1;
        if (from == -1) {
            if (allowNone) return -1;
            continue;
        }
        const auto& d = g.deeds[from];
        if (d.owner == owner && (!allowNone || (!d.closed && !d.mortgaged))) return from;
    }
    return -1;
}

void Table::openMarket(Page next) {
    if (next == Page::Negotiation) {
        if (!mine() || g.phase != Phase::Ready || !g.advanced || g.offered) return;
        draft = {};
        for (int i = 1; i < g.count(); ++i)
            if (!g.players[(g.turn + i) % g.count()].out) {
                draft.peer = (g.turn + i) % g.count();
                break;
            }
        draft.give = cycleDeed(self(), -1, 1, true);
        draft.want = cycleDeed(draft.peer, -1, 1, true);
    }
    if (next == Page::Business) property = cycleDeed(self(), -1, 1, false);
    if (next == Page::Shop) setProduct(0);
    show(next);
}

void Table::setProduct(int index) {
    product = index;
    aim = index == int(Item::Barrier) ? 3 : 6;
    if (index == int(Item::Seal) || index == int(Item::Takeover)) {
        aim = -1;
        for (int i = 0; i < g.size(); ++i) {
            const auto& d = g.deeds[i];
            if (d.owner >= 0 && d.owner != self() && !d.mortgaged && !d.closed) {
                aim = i;
                break;
            }
        }
    }
}

void Table::submit(Order order) {
    if (observer()) return;
    const auto before = g;
    order.decision = g.decision;
    if (lan.sendOrder(g, order)) {
        changed(before);
        lan.publish(g);
    }
}

void Table::marketAction(Action a, int v) {
    switch (a) {
    case OpenCollection: show(Page::Collection); break;
    case CollectionItem:
        specimen = v;
        azimuth = -.65f;
        break;
    case CollectionMode:
        architecture = v == 1;
        specimen = 0;
        azimuth = -.65f;
        break;
    case CollectionLight: nightPreview = !nightPreview; break;
    case CollectionLevel: sampleLevel = std::clamp(sampleLevel + v, 0, maxLevel); break;
    case Store: openMarket(Page::Shop); break;
    case Barter: openMarket(Page::Negotiation); break;
    case Develop: openMarket(Page::Business); break;
    case ReadNews: show(Page::Bulletin); break;
    case CityView: toggleCity(); break;
    case CityPlot: cityFocus(v); break;
    case FollowCity:
        director.follow = !director.follow;
        director.selected = -1;
        if (!director.follow) director.rig.goal = director.rig.current;
        break;
    case OrbitHome: director.reset(); break;
    case Daylight: director.weather = Conditions((int(director.weather) + 1) % 5); break;
    case RotateCity: director.rig.goal.yaw += v * .32f; break;
    case CityZoom: director.zoom(v > 0 ? 1.19f : 1 / 1.19f); break;
    case BidValue:
        bidAmount = std::clamp<Money>(v == 0   ? g.reserve()
                                      : v == 1 ? g.tiles[g.position()].price
                                      : v == 2 ? g.players[self()].cash
                                               : bidAmount + v,
                                      g.reserve(), std::max(g.reserve(), g.players[self()].cash));
        break;
    case AuctionBid: submit({Move::Bid, 0, v ? std::max(bidAmount, g.reserve()) : 0}); break;
    case ViewChoice:
        preferCity = !preferCity;
        saveView();
        break;
    case Difficulty: challenge = (challenge + 1) % 3; break;
    case Counter: submit({Move::Counter, 0, v}); break;
    case Respond: submit({Move::Answer, v}); break;
    case DefenseChoice: submit({Move::Defend, v}); break;
    case ChoosePeer:
        draft.peer = v;
        draft.want = cycleDeed(v, -1, 1, true);
        draft.item = 0;
        break;
    case OfferPart:
        if (v == 0) draft.give = cycleDeed(self(), draft.give, 1, true);
        if (v == 1) draft.want = cycleDeed(draft.peer, draft.want, 1, true);
        if (v == 2) {
            for (int k = 0; k < 2 * itemCount + 1; ++k) {
                draft.item = draft.item == itemCount ? -itemCount : draft.item + 1;
                if (!draft.item ||
                    g.players[draft.item > 0 ? self() : draft.peer].stock(Item(std::abs(draft.item) - 1)) > 0)
                    break;
            }
        }
        break;
    case OfferMoney:
        draft.cash =
            std::clamp<Money>(v == 0 ? 0 : draft.cash + v, -g.players[draft.peer].cash, g.current().cash);
        break;
    case SendDeal: submit({Move::Propose, draft.peer, draft.cash, {draft.give, draft.want, draft.item}}); break;
    case ProductRow: setProduct(v); break;
    case BuyItem: submit({Move::Shop, product}); break;
    case UseItem:
        if (product == int(Item::Key))
            submit({Move::Unlock});
        else
            submit({Move::UseItem, product, 0, {aim}});
        break;
    case Aim:
        if (product == int(Item::Dice) || product == int(Item::Barrier))
            aim = std::clamp(aim + v, product == int(Item::Dice) ? 2 : 1, 12);
        else
            for (int n = 0, i = aim; n < g.size(); ++n) {
                i = (i + v + g.size()) % g.size();
                const auto& d = g.deeds[i];
                if (d.owner >= 0 && d.owner != self() && !d.closed && !d.mortgaged) {
                    aim = i;
                    break;
                }
            }
        break;
    case DeedCycle: property = cycleDeed(self(), property, v, false); break;
    case Zone: submit({Move::Develop, property, 0, {v}}); break;
    case Quality:
        highQuality = !highQuality;
        director.frame.highQuality = highQuality;
        saveView();
        break;
    case SmartView:
        if (!online() || lan.owner()) smart = !smart;
        break;
    case RulesMode: mode = (mode + 1) % 3; break;
    case WatchRoom: lan.join(ip, preferredPort, true, pin); break;
    case Rejoin: lan.reconnect(); break;
    case EditCode:
        pinEntry = !pinEntry;
        editing = false;
        break;
    case Discover:
        if (!rooms.empty()) {
            ip = rooms[roomIndex++ % rooms.size()];
            pinEntry = editing = false;
        } else if (!beacon) {
            beacon = std::make_unique<be::net::Beacon>();
            beacon->listen(gamePort + 1);
        }
        break;
    case EditBoard:
        swapFrom = -1;
        show(Page::Editor);
        break;
    case LayoutCell:
        if (swapFrom < 0)
            swapFrom = v;
        else {
            std::swap(blueprint[v], blueprint[swapFrom]);
            swapFrom = -1;
        }
        break;
    case ResetLayout:
        for (int j = 0; j < int(blueprint.size()); ++j) blueprint[j] = j;
        swapFrom = -1;
        break;
    default: break;
    }
}
void Table::bulletin() {
    panel({243, 79, 914, 740}, tr("城市快报", "City bulletin"), Book);
    const Label effectsByNews[]{
        {"全城按常规租金、建造费结算。", "Standard rents and upgrade fees."},
        {"快线站相邻的城市租金增加 50%。", "Rents next to an express station rise 50%."},
        {"酒店收取基础租金的两倍。", "Hotels charge double base rent."},
        {"升级费用增加 20%，首次购入不涨价。", "Upgrade fees rise 20%. First purchases are unchanged."},
        {"新闻发布时，全部股票下调 20%。", "All shares fell 20% at the announcement."},
        {"岛屿及酒店租金降低 25%，股价也会波动。", "Island and hotel rents fall 25%. Stocks react."}};
    text(tr("距离下期  ", "Next update in  ") + number(5 - (g.day - 1) % 5) + tr(" 天", " days"), 1055, 122, 19,
         grey, 1);
    for (int i = 0; i < 6; ++i) {
        const float y = 186.f + i * 79;
        const bool current = i == g.news;
        box({281, y, 838, 66}, 16, current ? ink : rgb(0xe8f0f4));
        icon(current ? Spark : Dot, 314, y + 33, current ? 31.f : 10.f, 0, current ? gold : grey);
        text(headlines[i](g.english), 349, y + 33, 21, current ? gold : ink, 0, 198);
        text(effectsByNews[i](g.english), 547, y + 33, 18, current ? white : grey, 0, 545);
    }
    text(tr("同侧持有两处及以上未抵押地产，街区租金提高 25%。",
            "Own two active deeds on one side to raise rents there by 25%."),
         700, 695, 19, green, .5f, 840);
    button({514, 734, 372, 54}, tr("返回棋盘", "Back to board"), Close);
}

void Table::marketView() {
    switch (page()) {
    case Page::Auction: auctionView(); break;
    case Page::Negotiation: dealView(); break;
    case Page::Defense: defenseView(); break;
    case Page::Business: businessView(); break;
    default: shopView(); break;
    }
    if (online() && (g.phase == Phase::Auction || g.phase == Phase::Deal || g.phase == Phase::Defense)) {
        box({610, 35, 180, 40}, 16, ink);
        text(tr("剩余 ", "Remaining ") + number(std::max(0, 45 - int(decisionTime))) + " s", 700, 54, 19, gold);
    }
}

void Table::auctionView() {
    const int i = g.position();
    const auto cashOnHand = g.players[self()].cash;
    const bool eligible = !observer() && g.canBid(self());
    const Money offer = std::max(g.reserve(), bidAmount);
    panel({246, 86, 908, 716}, tr("密封拍卖", "Sealed auction"), Crown, false);
    text(tr("每人一次，最高价成交", "One bid each. Highest wins."), 1112, 127, 20, grey, 1);
    box({281, 187, 838, 162}, 20, rgb(0xe3f2ef));
    models.building(r, 0, {381, 254 + slide}, 188, -.55f + .35f * std::sin(time));
    text(tileName(i), 488, 229, 33, ink, 0);
    text(tr("原价  ", "List  ") + cash(g.tiles[i].price) + "     " + tr("租金  ", "Rent  ") + cash(g.rent(i)),
         488, 297, 20, grey, 0, 352);
    text(tr("起拍价", "Reserve"), 1075, 223, 20, grey, 1);
    text(cash(g.reserve()), 1075, 283, 35, green, 1);
    for (int j = 0; j < g.count(); ++j) {
        const float x = 700 + (j - (g.count() - 1) * .5f) * 100;
        face(j, x, 400, 65);
        text(name(j), x, 443, 16, team[j], .5f, 93);
        text(g.players[j].out               ? tr("出局", "Out")
             : g.auction.bids[j] == pending ? tr("考虑中", "Thinking")
                                            : tr("已封标", "Sealed"),
             x, 470, 15, g.auction.bids[j] == pending ? grey : green);
    }
    if (eligible) {
        text(tr("可用  ", "Cash  ") + cash(cashOnHand), 700, 519, 18, grey);
        text(cash(offer), 700, 569, 32, ink, .5f, 228);
        button({293, 544, 118, 51}, tr("底价", "Min"), BidValue, ice, true, 0, 18);
        button({428, 544, 124, 51}, "- 100", BidValue, white, offer > g.reserve(), -100);
        button({848, 544, 124, 51}, "+ 100", BidValue, white, offer < cashOnHand, 100);
        button({989, 544, 118, 51}, tr("原价", "List"), BidValue, ice, true, 1, 18);
        button({350, 635, 246, 68}, tr("不竞拍", "Pass"), AuctionBid, ice);
        button({622, 635, 428, 68}, tr("封标  ", "Seal bid  ") + cash(offer), AuctionBid, gold,
               offer <= cashOnHand, 1, 24);
    } else {
        text(observer() ? tr("正在观战", "Spectating") : tr("等待其他玩家封标", "Waiting for the other bidders"),
             700, 602, 26);
    }
    text(tr("同价由下一席起依次优先，只有中标者付款", "Ties start at the next seat. Only the winner pays."), 700,
         753, 18, grey);
}

void Table::defenseView() {
    const int i = g.position();
    const auto cost = g.due();
    panel({353, 167, 694, 559}, tr("过路费", "Rent due"), House, false);
    models.building(r, g.deeds[i].level, {520, 382 + slide}, 221, -.52f + .30f * std::sin(time), g.deeds[i].use);
    text(tileName(i), 828, 330, 32);
    text(name(g.deeds[i].owner), 828, 386, 21, team[g.deeds[i].owner]);
    text(cash(cost), 828, 450, 32, red);
    const int half = g.current().stock(Item::Discount);
    text(tr("折租卡 ", "Half rent ") + number(half) + tr("      免租卡 ", "      Shields ") +
             number(g.current().shields),
         700, 523, 19, grey);
    button({382, 591, 195, 64}, tr("全额 ", "Pay ") + cash(cost), DefenseChoice, white, true, 0, 18);
    button({597, 591, 208, 64}, tr("减半 ", "Half ") + cash(cost / 2), DefenseChoice, ice, half > 0, 1, 18);
    button({824, 591, 193, 64}, tr("使用免租卡", "Use shield"), DefenseChoice, gold, g.current().shields > 0, 2,
           19);
}

void Table::dealView() {
    const bool writing = g.phase != Phase::Deal;
    const auto& offer = writing ? draft : g.deal;
    const int peer = offer.peer;
    panel({211, 63, 978, 768}, writing ? tr("发起交易", "Make an offer") : tr("交易提案", "Trade offer"), Coin,
          writing);
    if (peer < 0 || peer >= g.count()) return;
    if (writing) {
        int index = 0;
        for (int i = 0; i < g.count(); ++i) {
            if (i == g.turn || g.players[i].out) continue;
            button({245.f + index++ * 131, 161, 120, 48}, name(i), ChoosePeer, i == peer ? team[i] : ice, true, i,
                   17);
        }
    } else
        text(tr("确认后同时交割，抵押或停业的地产无法交易",
                "Settlement is simultaneous. Only active deeds can be exchanged."),
             700, 183, 19, grey);
    for (int i = 0; i < 2; ++i) {
        const int seat = i ? peer : g.turn;
        const int lot = i ? offer.want : offer.give;
        const float x = i ? 717.f : 245.f;
        const Money paying = i ? -offer.cash : offer.cash;
        const int card = i ? -offer.item : offer.item;
        box({x, 238, 438, 290}, 22, rgb(0xe7f0f4));
        face(seat, x + 54, 288, 75);
        text(name(seat) + tr("  交付", " gives"), x + 103, 274, 25, team[seat], 0, 300);
        text(tr("持有现金  ", "Cash on hand  ") + cash(g.players[seat].cash), x + 103, 311, 17, grey, 0, 300);
        const auto title =
            lot < 0 ? tr("无地产", "No property") : tileName(lot) + "  Lv." + number(g.deeds[lot].level);
        if (writing)
            button({x + 24, 349, 390, 57}, title + tr("     切换", "     Change"), OfferPart, white, true, i, 19);
        else
            text(title, x + 219, 375, 24);
        icon(TicketIcon, x + 49, 446, 33);
        text(card > 0 ? products[card - 1].name(g.english) : tr("无道具", "No item"), x + 80, 446, 20, ink, 0);
        icon(Coin, x + 49, 494, 32);
        text(cash(std::max<Money>(0, paying)), x + 80, 494, 21, ink, 0);
        if (lot >= 0)
            models.building(r, g.deeds[lot].level, {x + 342, 465 + slide}, 108, -.48f, g.deeds[lot].use);
    }
    if (writing) {
        button({246, 559, 210, 52}, tr("切换道具", "Cycle item"), OfferPart, ice, true, 2, 19);
        const int adjustments[]{-1000, -100, 0, 100, 1000};
        for (int i = 0; i < 5; ++i) {
            int v = adjustments[i];
            button({476.f + i * 139, 559, 123, 52}, v == 0 ? tr("清零", "Reset") : (v > 0 ? "+" : "") + number(v),
                   OfferMoney, white, true, v, 19);
        }
        text(tr("负数向对方收款，正数付给对方。双方各需提供至少一项。",
                "Minus requests cash, plus offers cash. Each party must give something."),
             700, 657, 19, grey);
        button({433, 708, 534, 70}, tr("发送提案  每回合一次", "Send offer  (once per turn)"), SendDeal, gold,
               g.validDeal(offer), 0, 23);
    } else {
        const int responder = g.responding();
        const bool bot = g.players[responder].bot;
        text(g.countered
                 ? name(peer) + tr(" 要求增加补偿，请确认新金额", " requests more. Review the revised offer.")
                 : name(responder) + tr(" 正在评估这份提案", " is reviewing the offer"),
             700, 584, 22, ink, .5f, 860);
        if (!observer() && self() == responder && !bot) {
            if (!g.countered) {
                for (int v : {100, 500}) {
                    auto adjusted = g.deal;
                    adjusted.cash += v;
                    button({v == 100 ? 390.f : 712.f, 615, 299, 47}, tr("还价  多收 ", "Ask for ") + cash(v),
                           Counter, white, g.validDeal(adjusted), v, 18);
                }
            }
            button({382, 692, 292, 65}, tr("拒绝", "Decline"), Respond, ice);
            button({712, 692, 292, 65}, tr("接受交易", "Accept"), Respond, gold, true, 1);
        } else {
            if (!observer() && self() == (g.countered ? peer : g.turn))
                button({385, 682, 289, 70}, tr("撤回提案", "Withdraw"), Respond, ice);
            if (bot && manual() && (!online() || lan.owner()))
                button({712, 682, 292, 70}, tr("继续", "Continue"), Proceed);
        }
    }
}

void Table::businessView() {
    panel({217, 72, 966, 752}, tr("地产经营", "Development"), House);
    if (property < 0 || g.deeds[property].owner != self()) {
        text(tr("购入一块地产后可在这里改造", "Buy a property to develop it here."), 700, 427, 27, grey);
        return;
    }
    const auto& d = g.deeds[property];
    button({260, 211, 76, 64}, "<", DeedCycle, ice, true, -1);
    button({1064, 211, 76, 64}, ">", DeedCycle, ice, true, 1);
    models.building(r, d.level, {448, 257 + slide}, 162, -.45f + .28f * std::sin(time), d.use);
    text(tileName(property) + "   " + std::string(developments[int(d.use)].name(g.english)), 566, 205, 30, ink, 0,
         459);
    text(tr("租金  ", "Rent  ") + cash(g.rent(property)) + "      " + tr("现金  ", "Cash  ") +
             cash(g.players[self()].cash),
         566, 261, 21, green, 0, 464);
    text(d.closed      ? tr("暂停营业", "Closed")
         : d.mortgaged ? tr("抵押中", "Mortgaged")
         : g.district(property, self())
             ? tr("街区连片  +25%", "District  +25%")
             : tr("同一街区再买一处可提高租金", "Buy a second property on this side for bonus rent."),
         566, 304, 17, grey, 0, 451);
    for (int i = 0; i < int(developments.size()); ++i) {
        const auto& option = developments[i];
        const float x = 254.f + 453 * (i % 2), y = 360.f + 126 * (i / 2);
        const bool current = i == int(d.use);
        const bool available = mine() && g.phase == Phase::Ready && !d.mortgaged && !d.closed && !g.zoned &&
                               !current && g.current().cash >= option.cost;
        box({x, y, 438, 111}, 18, current ? rgb(0xd5f5dc) : rgb(0xe7f0f4));
        text(option.name(g.english), x + 22, y + 33, 23, current ? green : ink, 0);
        text(option.description(g.english), x + 22, y + 79, 17, grey, 0, 392);
        button({x + 253, y + 11, 167, 43}, current ? tr("当前用途", "Current") : cash(option.cost), Zone, gold,
               available, i, 18);
    }
    text(g.zoned ? tr("本回合已改造", "Already developed this turn")
                 : tr("掷骰前可改造一次。更换用途不退还改造费。",
                      "Develop once before rolling. Fees are non-refundable."),
         700, 768, 18, grey);
}

void Table::shopView() {
    const auto& p = g.players[self()];
    const bool ready = mine() && g.phase == Phase::Ready;
    panel({182, 60, 1036, 780}, tr("道具商店", "Item shop"), TicketIcon);
    text(tr("现金  ", "Cash  ") + cash(p.cash), 1097, 103, 23, green, 1);
    for (int i = 0; i < itemCount; ++i) {
        Rect row{215, 165.f + i * 89, 409, 76};
        hit(row, ProductRow, i);
        box(row, 17, i == product ? ink : hot(row) ? rgb(0xffeab1) : rgb(0xe4edf3));
        icon(itemIcon[i], 258, row.y + 38, 48);
        text(products[i].name(g.english), 302, row.y + 37, 21, i == product ? paper : ink, 0, 163);
        text(cash(products[i].price * (g.skills && self() == 0 ? 8 : 10) / 10), 541, row.y + 37, 19,
             i == product ? gold : green, 1);
        text("x" + number(p.stock(Item(i))), 603, row.y + 37, 18, i == product ? ice : grey, 1);
    }
    box({651, 165, 532, 360}, 22, rgb(0xe3f2ef));
    const auto item = Item(product);
    const auto& goods = products[product];
    icon(itemIcon[product], 917, 257 + 4 * std::sin(time * 2), 125, 7 * std::sin(time));
    text(goods.name(g.english), 917, 361, 32);
    text(goods.description(g.english), 917, 418, 20, grey, .5f, 484);
    text(tr("背包  ", "In bag  ") + number(p.stock(item)) + " / 9", 917, 478, 19, green);
    const bool steps = item == Item::Dice || item == Item::Barrier;
    const bool deed = item == Item::Seal || item == Item::Takeover;
    const bool jailPass = item == Item::Key;
    if (steps || deed) {
        button({655, 560, 68, 52}, "<", Aim, ice, true, -1);
        button({1111, 560, 68, 52}, ">", Aim, ice, true, 1);
        const auto title =
            steps     ? number(aim) + tr(" 步  ", " steps  ") + tileName((p.space + aim) % g.size())
            : aim < 0 ? tr("无可用目标", "No eligible deed")
                      : tileName(aim) + (item == Item::Takeover
                                             ? "  " + cash(g.tiles[aim].price * (g.deeds[aim].level + 1) * 3 / 2)
                                             : "");
        text(title, 917, 584, 22, ink, .5f, 351);
    } else
        text(jailPass ? tr("入狱时可用", "Available in jailPass")
                      : tr("付租时可以选择使用", "Use when rent is due"),
             917, 586, 21, grey);
    const int price = goods.price * (g.skills && self() == 0 ? 8 : 10) / 10;
    button({655, 651, 258, 68}, tr("购买  ", "Buy  ") + cash(price), BuyItem, gold,
           ready && p.cash >= price && p.stock(item) < 9, 0, 21);
    const bool target = deed                    ? aim >= 0 && (item != Item::Takeover ||
                                            p.cash >= g.tiles[aim].price * (g.deeds[aim].level + 1) * 3 / 2)
                        : item == Item::Barrier ? g.barriers[(p.space + aim) % g.size()] < 0
                                                : item == Item::Dice && !p.prison && !p.rest;
    button({933, 651, 246, 68}, tr("立即使用", "Use item"), UseItem, blue,
           ready && p.stock(item) > 0 && (jailPass ? p.prison > 0 : target && !g.usedItem));
    text(g.usedItem ? tr("本回合已使用道具", "Item used this turn")
         : g.skills ? perks[self()](g.english)
                    : tr("掷骰前可主动使用一次", "Use one active item before rolling."),
         917, 767, 19, grey, .5f, 480);
}
} // namespace rich
