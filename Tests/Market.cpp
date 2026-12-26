#include "Lan.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <limits>
using namespace rich;
#define CHECK(x)                                                                                                 \
    do {                                                                                                         \
        if (!(x)) throw std::runtime_error(std::to_string(__LINE__) + ": " #x);                                  \
    } while (false)

namespace {
void restored(const Game& g) {
    const auto save = g.save();
    const auto publicSave = g.save(true);
    const auto full = Game::load(save);
    auto view = Game::load(publicSave, true);
    if (!full || !view)
        throw std::runtime_error("Invalid state, day " + std::to_string(g.day) + ", phase " +
                                 std::to_string(int(g.phase)) + "\n" + save);
    CHECK(full->save() == save && view->save(true) == publicSave);
}
void auction() {
    Game g(1, 0, 8, 8, false, true);
    g.phase = Phase::Offer;
    g.players[0].space = 5;
    g.players[4].cash = 300;
    CHECK(g.choose(false));
    CHECK(g.phase == Phase::Auction && g.reserve() == 900 && !g.canBid(4));
    CHECK(!g.bid(7, 899) && !g.bid(3, 15001) && !g.bid(-1, 900) && !g.bid(8, 900));
    CHECK(g.bid(0, 1701) && !g.bid(0, 3000));
    restored(g);
    CHECK(!Game::load(g.save(true)));
    auto view = Game::load(g.save(true), true);
    CHECK(view && view->auction.bids[0] == sealed && view->auction.bids[1] == pending);
    CHECK(g.bid(7, 1701) && g.bid(2, 1701) && g.bid(1, 900));
    g.expire();
    CHECK(g.deeds[5].owner == 2 && g.players[2].cash == 15000 - 1701 && g.players[0].cash == 15000);
    CHECK(g.phase == Phase::Ending && !g.bid(1, 3500));
    restored(g);
    g.phase = Phase::Offer;
    g.players[0].space = 6;
    CHECK(g.choose(false));
    g.expire();
    CHECK(g.deeds[6].owner == -1 && g.log.back().type == Event::Unsold);
    g.phase = Phase::Offer;
    CHECK(g.choose(false));
    g.takeOver(1);
    CHECK(!g.canBid(1));
    restored(g);
}
void barter() {
    Game g(2, 0, 3, 3, false, true, true);
    g.deeds[1] = {0, 2};
    g.deeds[6] = {1, 3};
    g.players[1].add(Item::Key, 1);
    CHECK(!g.propose({0, 1, 6}) && !g.propose({1, 1, -1}) && !g.propose({1, 1, 6, 0, -100}));
    CHECK(!g.propose({1, 1, 6, std::numeric_limits<Money>::min()}));
    g.deeds[6].mortgaged = true;
    CHECK(!g.propose({1, 1, 6}));
    g.deeds[6].mortgaged = false;
    CHECK(g.propose({1, 1, 6, 2700, -(int(Item::Key) + 1)}));
    restored(g);
    CHECK(!g.respond(0, true) && !g.respond(2, false) && !g.roll() && !g.shop(0));
    g.deeds[6].closed = true;
    CHECK(!g.respond(1, true) && g.current().cash == 15000 && g.deeds[1].owner == 0);
    g.deeds[6].closed = false;
    CHECK(g.respond(1, true) && g.current().cash == 12300 && g.players[1].cash == 17700);
    CHECK(g.current().keys == 1 && !g.players[1].keys && g.deeds[6].owner == 0 && g.deeds[6].level == 3 &&
          g.deeds[1].owner == 1);
    CHECK(!g.propose({1, 6, 1}));
    restored(g);
    g.offered = false;
    CHECK(g.propose({1, 6, 1}));
    g.takeOver(0);
    CHECK(g.phase == Phase::Ready && g.deeds[6].owner == 0);
    restored(g);
}
void tools() {
    Game g(3, 0, 3, 3, false, true, true);
    CHECK(g.priceOf(0) == 960 && g.shop(0) && !g.use(0, 1) && !g.use(0, 13));
    CHECK(g.use(0, 12) && g.guided == 12 && g.current().stock(Item::Dice) == 0);
    restored(g);
    CHECK(g.shop(1) && !g.use(1, 2) && g.roll() && g.steps == 12 && g.dice[0] == 6 && g.dice[1] == 6);
    g.barriers[3] = 1;
    for (int n = 0; n < 16 && g.phase != Phase::Arrived; ++n) g.advance();
    CHECK(g.position() == 3 && g.barriers[3] == -1 && g.log.back().type == Event::Stopped);
    g.deeds[3] = {1, 2};
    g.players[0].add(Item::Discount, 1);
    g.players[0].shields = 1;
    g.advance();
    CHECK(g.phase == Phase::Defense);
    restored(g);
    const auto balance = g.current().cash, rent = g.due();
    CHECK(!g.defend(1, 1) && !g.defend(0, 4) && g.defend(0, 1) && g.current().cash == balance - rent / 2);
    CHECK(g.current().shields == 1 && g.current().stock(Item::Discount) == 0 &&
          g.players[1].cash == 15000 + rent / 2);
    g.phase = Phase::Ready;
    g.dice = {};
    g.usedItem = false;
    CHECK(g.shop(int(Item::Seal)) && g.use(int(Item::Seal), 3) && g.rent(3) == 0);
    g.phase = Phase::Arrived;
    g.advance();
    CHECK(g.phase == Phase::Ending && g.rent(3) == rent && g.current().shields == 1);
    g.phase = Phase::Ready;
    g.usedItem = false;
    const auto old = g.players[1].cash;
    CHECK(g.shop(int(Item::Takeover)) && g.use(int(Item::Takeover), 3));
    CHECK(g.players[1].cash == old + 4050 && g.deeds[3].owner == 0);
    g.usedItem = false;
    CHECK(g.use(int(Item::Barrier), 3) && g.barriers[6] == 0);
    restored(g);
}
void economy() {
    Game g(3, 0, 4, 4, true, true);
    auto order = g.layout;
    std::swap(order[1], order[3]);
    CHECK(g.setLayout(order) && g.tiles[1].price == 900);
    std::swap(order[0], order[5]);
    CHECK(!g.setLayout(order));
    order = g.layout;
    order[3] = order[1];
    CHECK(!g.setLayout(order));
    g.deeds[1] = {0, 0};
    g.deeds[3] = {0, 0};
    CHECK(g.rent(3) == 75 && g.develop(3, int(Use::Hotel)) && !g.develop(1, int(Use::Bank)));
    CHECK(g.rent(3) == 112);
    g.news = 2;
    CHECK(g.rent(3) == 150);
    g.deeds[1].use = Use::Landmark;
    CHECK(g.rent(3) == 187);
    g.deeds[1].use = Use::Bank;
    g.turn = 3;
    g.phase = Phase::Ending;
    auto cashBefore = g.players[0].cash;
    g.advance();
    CHECK(g.turn == 0 && g.day == 2 && g.current().cash == cashBefore + 100);
    CHECK(!g.zoned && g.develop(1, int(Use::Factory)));
    restored(g);
    g.day = 5;
    g.phase = Phase::Ending;
    g.turn = 3;
    g.advance();
    CHECK(g.day == 6 && g.news != 2);
    g.guided = 13;
    CHECK(!Game::load(g.save()));
}
void decisions() {
    Game g(71, 0, 3, 3, true, true, true);
    g.deeds[5] = {1, 0};
    CHECK(g.propose({1, -1, 5, 1300}));
    const auto original = g.decision;
    CHECK(!g.counter(0, 100) && !g.counter(2, 100) && !g.counter(1, 1000000));
    CHECK(applyOrder(g, 1, {Move::Counter, 0, 200, {}, original}));
    CHECK(g.countered && g.responding() == 0 && !g.counter(1, 50) && !g.respond(1, true));
    CHECK(!applyOrder(g, 0, {Move::Answer, 1, 0, {}, original}));
    restored(g);
    CHECK(g.respond(0, true) && g.current().cash == 13500 && g.players[1].cash == 16500);
    Game ai(13, 0, 3, 1, true, true, true);
    ai.deeds[5] = {1, 0};
    CHECK(ai.propose({1, -1, 5, 1400}));
    ai.advance();
    CHECK(ai.countered && ai.deal.cash == 1650 && !ai.automatic());
    restored(ai);
    CHECK(ai.respond(0, true));
    ai.difficulty = 2;
    ai.turn = 1;
    ai.day = 5;
    ai.offered = false;
    ai.deeds[3] = {1, 0};
    ai.advance();
    CHECK(ai.phase == Phase::Deal && ai.responding() == 0 && ai.deal.want == 5);
    restored(ai);
    CHECK(ai.counter(0, 100));
    CHECK(ai.automatic());
    ai.advance();
    CHECK(ai.phase == Phase::Trading && ai.deeds[5].owner == 1);
    const auto risk = ai.riskReserve(2);
    ai.deeds[6] = {0, 5};
    CHECK(ai.riskReserve(2) > risk);
    auto data = Game(17, 0, 3, 1, false, true, true).save();
    data[8] = '4';
    auto tail = data.find("-1 -1 -1 0 0 0 1\n");
    CHECK(tail != std::string::npos);
    data.replace(tail, std::string_view("-1 -1 -1 0 0 0 1\n").size(), "-1 -1 -1 0 0\n");
    auto old = Game::load(data);
    CHECK(old && old->advanced && old->skills && old->difficulty == 1);
}
void seasons() {
    for (unsigned seed = 1; seed <= 9; ++seed) {
        Game g(seed, seed % 3, 2 + int(seed % 7), 1, true, true, true);
        for (int k = 0; k < 12000 && g.phase != Phase::Over; ++k) {
            if (k % 23 == 0 || g.phase >= Phase::Auction) restored(g);
            if (g.automatic()) {
                g.advance();
                continue;
            }
            switch (g.phase) {
            case Phase::Ready:
                if (g.day % 4 == 0 && !g.current().rest && !g.current().prison && g.shop(0)) CHECK(g.use(0, 3));
                CHECK(g.roll());
                break;
            case Phase::Offer: CHECK(g.choose(g.day % 2 == 0 && g.canBuy())); break;
            case Phase::Auction: CHECK(g.bid(0, g.day % 2 == 0 ? 0 : g.reserve())); break;
            case Phase::Deal: CHECK(g.respond(g.responding(), false)); break;
            case Phase::Card: CHECK(g.flip()); break;
            case Phase::Lottery: CHECK(g.closeLottery()); break;
            case Phase::Defense: g.expire(); break;
            case Phase::Debt: CHECK(g.concede()); break;
            default: throw std::runtime_error("stalled");
            }
        }
        CHECK(g.phase == Phase::Over && g.champion >= 0);
        restored(g);
    }
}
} // namespace
int main() try {
    auction();
    barter();
    tools();
    economy();
    decisions();
    seasons();
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << "\n";
    return 1;
}
