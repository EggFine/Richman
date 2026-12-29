#include "Lesson.hpp"
#include "Lan.hpp"
#include <algorithm>
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <set>
using namespace rich;
#define CHECK(x)                                                                                                 \
    do {                                                                                                         \
        if (!(x)) throw std::runtime_error(std::to_string(__LINE__) + " " + #x);                                 \
    } while (false)
namespace {
void restore(const Game& g) {
    for (bool network : {false, true}) {
        auto state = g.save(network);
        auto copy = Game::load(state, network);
        if (!copy || copy->save(network) != state)
            throw std::runtime_error("save failed map=" + std::to_string(g.map) +
                                     " flags=" + std::to_string(g.rules.flags) +
                                     " phase=" + std::to_string(int(g.phase)) + " day=" + std::to_string(g.day));
    }
}
Game match(Flags flags = 0, int map = 0, int n = 2) {
    Game g(91, map, n, n);
    Family rules;
    rules.flags = flags;
    rules.goal = Goal::Short;
    CHECK(g.configure(rules));
    return g;
}
void core() {
    for (int i = 0; i < 4; ++i) {
        auto g = match(0, i);
        CHECK(!g.traffic() && !g.skills && !g.rules.flags && g.limit() == 15);
        std::set<int> visited;
        for (int j = 0; j < g.size(); ++j) {
            int node = g.forward(0, j);
            CHECK(visited.insert(node).second && g.forward(node, -j) == 0);
            CHECK(g.tiles[node].kind != Kind::Lotto);
            if (g.city(node)) CHECK(g.groupSize(node) >= 2 && g.groupSize(node) <= 3);
            g.players[0].space = node;
            g.steps = 5;
            CHECK(g.options().size() == 1);
        }
        g.steps = 0;
        CHECK(!g.shop(0) && !g.develop(1, 1) && !g.trade(0, 1) && !g.buyTicket({1, 2, 3}) && !g.tender(2));
        g.players[0].space = 1;
        g.phase = Phase::Offer;
        CHECK(g.choose(false) && g.phase == Phase::Ending);
        restore(g);
    }
    auto g = match();
    g.deeds[1].owner = 0;
    CHECK(!g.district(1, 0));
    g.deeds[3].owner = 0;
    CHECK(g.rent(1) == 75 && g.district(3, 0));
    g.deeds[3].mortgaged = true;
    CHECK(g.rent(1) == 60);
    g.deeds[3].mortgaged = false;
    CHECK(!g.propose({1, 1, -1, -100, 0}));
    CHECK(!validNickname("123456789") && validNickname("小蓝") && !validNickname("x\ny"));
    g.rules.styles[0].nickname = "小蓝";
    g.rules.styles[1].nickname = "A \"B\"";
    std::swap(g.rules.styles[0].actor, g.rules.styles[1].actor);
    restore(g);
    auto invalid = g;
    invalid.rules.styles[0].color = invalid.rules.styles[1].color;
    CHECK(!Game::load(invalid.save()));
    invalid = g;
    invalid.rules.flags = bit(Module::Freight);
    CHECK(!Game::load(invalid.save()));
    CHECK(g.rules.valid(2));
    g.rules.goal = Goal::Friendly;
    g.players[1].cash = -300;
    g.turn = 1;
    g.phase = Phase::Debt;
    CHECK(g.concede() && g.active() == 2 && g.current().cash == 4000);
    restore(g);
    g.day = 15;
    g.advance();
    CHECK(g.phase == Phase::Over && g.champion == 0);
    restore(g);
    g = match();
    g.rules.goal = Goal::Wealth;
    g.players[1].cash = 40001;
    g.phase = Phase::Ending;
    g.advance();
    CHECK(g.phase == Phase::Over && g.champion == 1);
    restore(g);
    auto d = match(bit(Module::Trading));
    d.deeds[3].owner = 1;
    CHECK(d.propose({1, -1, 3, 1000, 0}) && d.localSeat() == 1);
    CHECK(d.counter(1, 100) && d.localSeat() == 0 && d.respond(0, true) && d.deeds[3].owner == 0);
    restore(d);
    for (Flags mask = 0; mask <= Switches::all; ++mask) {
        CHECK(modules.valid(modules.include(mask)));
        for (int j = 0; j < baseTopic; ++j) CHECK(modules.valid(modules.exclude(mask, bit(Module(j)))));
    }
}
void season() {
    for (int test = 0; test < 22; ++test) {
        const auto flags = test < baseTopic ? modules.include(bit(Module(test)))
                           : test < 17      ? presets[test - 13]
                           : test == 17     ? Switches::all
                                            : 0;
        int n = test < 13 ? 3 : 8;
        auto g = match(flags, test % 4, n);
        g.rules.goal = test == 17 ? Goal::Friendly : Goal::Short;
        for (int i = 1; i < n; ++i) g.players[i].bot = i % 2 != 0;
        for (int steps = 0; steps < 10000 && g.phase != Phase::Over; ++steps) {
            if (!(steps % 83) || g.phase == Phase::Deal || g.phase == Phase::Dock || g.phase == Phase::Auction)
                restore(g);
            if (g.automatic()) {
                g.advance();
                continue;
            }
            const int here = g.localSeat();
            CHECK(!g.players[here].bot);
            auto cmd = [&](Move m, int v = 0) { return applyOrder(g, here, {m, v, 0, {}, g.decision}); };
            switch (g.phase) {
            case Phase::Ready: CHECK(cmd(Move::Roll)); break;
            case Phase::Offer: CHECK(cmd(g.canBuy() && (g.day % 2) ? Move::Buy : Move::Pass)); break;
            case Phase::Card: CHECK(cmd(Move::Flip)); break;
            case Phase::Lottery: CHECK(g.on(Module::Lottery) && cmd(Move::LeaveLotto)); break;
            case Phase::Dock: CHECK(g.on(Module::Freight) && cmd(Move::Freight, -1)); break;
            case Phase::Junction: CHECK(g.traffic() && cmd(Move::Route, int(g.options().back().ride))); break;
            case Phase::Defense: CHECK(cmd(Move::Defend)); break;
            case Phase::Deal: CHECK(cmd(Move::Answer)); break;
            case Phase::Auction: CHECK(cmd(Move::Bid)); break;
            case Phase::Debt: CHECK(cmd(Move::Concede)); break;
            default: throw std::runtime_error("unhandled human action");
            }
        }
        CHECK(g.phase == Phase::Over && g.champion >= 0);
        if (g.assisted()) CHECK(g.active() == n);
        if (!flags) {
            for (const auto& p : g.players) CHECK(p.cargo.type < 0 && p.tickets.empty() && !p.shields);
            for (const auto& e : g.log)
                CHECK(e.type != Event::StockBuy && e.type != Event::News && e.type != Event::TransitNews &&
                      e.type != Event::Draw && e.type != Event::AuctionOpened);
        }
        restore(g);
    }
}
void labs() {
    for (int i = 0; i < topics; ++i) {
        CHECK(!topic(i).title(false).empty() && !topic(i).action(true).empty());
        for (bool automatic : {false, true}) {
            Lesson l(i, automatic, automatic);
            for (int j = 0; j < 1600 && (!l.guide.done() || l.moving); ++j) {
                if (!automatic && !l.moving) {
                    if (l.hasChoice()) {
                        CHECK(!l.select(1 - l.solution()) && l.retry);
                        CHECK(l.select(l.solution()) && !l.retry);
                    }
                    l.apply();
                }
                l.update(.1f);
            }
            auto& g = l.game;
            CHECK(!l.moving && l.guide.done());
            if (i == tutorial)
                CHECK(g.phase == Phase::Over && g.deeds[3].owner == 0 && g.deeds[3].level == 1 && l.assets &&
                      g.champion == 0);
            if (i == cards) CHECK(!g.current().prison && !g.current().keys);
            if (i == estates) CHECK(g.district(3, 0) && g.deeds[3].level == 1);
            if (i == victory) CHECK(g.active() == 2 && g.players[0].cash == 4000);
            if (i == controls) CHECK(g.turn == 1 && g.position() == 3);
            if (i == int(Module::Items)) CHECK(g.position() == 5);
            if (i == int(Module::Abilities)) CHECK(g.current().cash == 17400);
            if (i == int(Module::Auctions)) CHECK(g.deeds[3].owner == 0 && g.players[0].cash == 14360);
            if (i == int(Module::Trading)) CHECK(g.deeds[3].owner == 0 && g.players[0].cash == 14000);
            if (i == int(Module::Transport)) CHECK(g.current().cash == 13300 && g.position() == 19);
            if (i == int(Module::Branches)) CHECK(g.position() == 15);
            if (i == int(Module::Stocks)) CHECK(g.current().cash == 15200);
            if (i == int(Module::Lottery)) CHECK(g.untilDraw == 7 && g.lastDraw[0]);
            if (i == int(Module::Development)) CHECK(g.deeds[3].use == Use::Shop && g.players[0].cash == 14570);
            if (i == int(Module::Freight)) CHECK(g.players[0].cash == 15800);
            if (i == int(Module::Licences)) CHECK(g.journey.leases[2].owner == 0);
            if (i == int(Module::Districts)) CHECK(g.activity(0) == 1);
            if (i == int(Module::Economy)) CHECK(g.news != 0);
        }
    }
}
} // namespace
int main() try {
    core();
    labs();
    season();
    std::cout << "Family rules, 8192 masks, 36 lessons and 22 seasons passed.\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
