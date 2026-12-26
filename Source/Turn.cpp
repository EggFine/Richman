#include "Table.hpp"
#include <algorithm>
#include <cmath>

namespace rich {
using enum Action;

void Table::actorBadge() {
    const float x = square(g.size() / 2 + 1).x + 13;
    const auto tint = team[g.turn];
    frame({x, 151, 262, 58}, 24, paper, 4, tint);
    face(g.turn, x + 33, 176, 72);
    text(mine() ? tr("玩家 ", "Player ") + number(g.turn + 1) : name(g.turn), x + 69, 178, 21, tint, 0, 100);
    const auto label = observer()        ? tr("观战", "Watch")
                       : mine()          ? tr("你的回合", "Your turn")
                       : g.current().bot ? ("AI " + number(g.turn + 1))
                                         : tr("行动中", "Playing");
    box({x + 171, 163, 80, 32}, 13, tint);
    text(label, x + 211, 178, 15, white, .5f, 73);
    if (g.map || g.race) {
        const auto info = std::string(routes[g.map](g.english)) + (g.race ? "   " + number(g.day) + "/30" : "");
        box({x + 12, 219, 166, 31}, 13, rgb(0x16476f, 222));
        text(info, x + 95, 233, 16, white, .5f, 152);
    }
}

void Table::turnPanel() {
    const bool control = !online() || lan.owner();
    const auto phase = g.phase;
    const bool pause = manual() && canStep();
    const bool offer = phase == Phase::Offer;
    const float t = std::clamp(elapsed / duration(), 0.f, 1.f);
    const bool sold = phase == Phase::Ending && g.log.back().type == Event::BidWon;
    const int focus = sold ? g.log.back().player : g.turn;
    const Color tint = team[focus];
    if (!offer) {
        std::string heading = name(g.turn), message;
        const int target = (g.position() + g.steps) % g.size();
        if (phase == Phase::Ready) {
            message = tr("轮到", "Up next  ") + name(g.turn) + tr("了", "");
            heading = tr("当前停在", "Currently at ") + tileName(g.position());
            if (g.skills) heading += "     " + std::string(perks[g.turn](g.english));
            if (g.current().rest) heading = tr("本回合停车休息", "Resting this turn");
            if (g.current().prison) heading = tr("服刑剩余 ", "Jail turns left  ") + number(g.current().prison);
        } else if (phase == Phase::Trading) {
            const auto& e = g.log.back();
            if (e.type == Event::Portfolio) {
                heading += e.index ? tr("交易了 ", " traded ") + number(e.index) + tr(" 只股票", " stocks")
                                   : tr("赎回了房产", " redeemed property");
                message = tr("现金变化  ", "Cash change  ") + (e.amount > 0 ? "+" : "") + cash(e.amount);
            } else
                message = caption(e);
        } else if (phase == Phase::Rolling) {
            message = tr("掷骰中…", "Rolling…");
        } else if (phase == Phase::Rolled) {
            heading += tr("掷出了 ", " rolled ") + number(g.dice[0]) + " + " + number(g.dice[1]);
            message = tr("前进 ", "Move ") + number(g.steps) + tr(" 格，前往", " to ") + tileName(target);
        } else if (phase == Phase::Walking) {
            heading += tr("前往", " travels to ") + tileName(target);
            message = tr("还剩 ", "Remaining  ") + number(g.steps) + tr(" 格", " spaces");
        } else if (phase == Phase::Arrived) {
            heading += tr("抵达", " arrived at ") + tileName(g.position());
            const auto& d = g.deeds[g.position()];
            if (g.city(g.position())) {
                message =
                    d.owner < 0         ? tr("地价  ", "Land price  ") + cash(g.tiles[g.position()].price)
                    : d.owner == g.turn ? tr("自有房产", "Own property")
                    : d.mortgaged       ? tr("抵押免租", "No rent due")
                    : d.closed          ? tr("停业中，本次免租", "Closed, no rent due")
                    : g.advanced && !g.current().bot && (g.current().shields || g.current().stock(Item::Discount))
                        ? tr("可选择租金减免", "Rent protection available")
                    : g.current().shields ? tr("免租保险生效", "Rent shield active")
                                          : tr("应付租金  ", "Rent due  ") + cash(g.due());
            } else
                message = tileName(g.position());
        } else if (phase == Phase::Defense)
            message = tr("正在选择租金减免", "Choosing rent protection");
        else if (phase == Phase::Auction || phase == Phase::Deal)
            message = caption(g.log.back());
        else if (phase == Phase::Debt)
            message = tr("正在偿债", "Settling debt");
        else if (phase == Phase::Lottery)
            message = tr("正在选号", "Choosing numbers");
        else if (phase == Phase::Ending) {
            heading = sold ? tr("拍卖成交", "Auction winner") : tr("回合结算", "Turn result");
            message = caption(g.log.back());
        } else
            message = tileName(g.position());

        // Keep the actor in the same place from the handoff through settlement.
        const bool spotlight = phase == Phase::Ready;
        if (spotlight) {
            const float bounce = std::sin(std::min(t * 2, 1.f) * 3.14159f);
            icon(Dot, 450, 502, 159, 0, rgb(0xffffff, 192));
            face(g.turn, 450, 493 - 6 * bounce, 170 + 18 * bounce, -5 * bounce);
        }
        if (phase == Phase::Trading) {
            icon(Dot, 450, 503, 152, 0, paper);
            icon(g.log.back().type == Event::UsedKey ? Key : Chart, 451, 502, 101);
        }
        frame({191, 587, 518, 103}, 26, paper, 5);
        if (spotlight) {
            text(heading, 450, 612, 18, grey, .5f, 474);
            text(message, 450, 650, 28, tint, .5f, 464);
        } else {
            icon(Dot, 249, 635, 76, 0, tint);
            face(focus, 249, 631, 83);
            text(heading, 304, 613, 19, tint, 0, 381);
            text(message, 304, 653, 26, ink, 0, 381);
        }
    }

    if (replaying() || !g.automatic()) return;
    if (!pause) {
        const float y = offer ? 685.f : 676.f;
        const float x = phase == Phase::Ready || offer ? 278.f : 307.f;
        box({x, y, 344, 5}, 2, rgb(0xd6e2df));
        if (t > .02f) box({x, y, 344 * t, 5}, 2, tint);
    }
    if (!canStep()) return;
    const Rect next{329, offer ? 721.f : 709.f, 242, 36};
    if (pause || control) {
        if (control) hit(next, Proceed);
        box(next, 18, pause ? gold : hot(next) ? ink : rgb(0x0a5871, 223));
        const auto label =
            pause ? (control ? tr("下一步   空格", "Next   Space") : tr("等待房主继续", "Waiting for host"))
                  : tr("空格跳过等待", "Space to continue");
        text(label, 450, next.y + 17, 16, pause ? ink : white, .5f, 219);
    }
}

} // namespace rich
