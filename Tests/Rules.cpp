#include "Game.hpp"

#include <iostream>
#include <sstream>
#include <limits>
#include <stdexcept>

using namespace rich;
#define CHECK(condition)                                                                                         \
    do {                                                                                                         \
        if (!(condition)) throw std::runtime_error("line " + std::to_string(__LINE__) + " failed: " #condition); \
    } while (false)

namespace {
void land(Game& game, int i) {
    game.players[game.turn].space = (i + spaces - 1) % spaces;
    game.dice = {1, 1};
    game.steps = 1;
    game.phase = Phase::Walking;
    game.advance();
    CHECK(game.phase == Phase::Arrived);
    game.advance();
}

Game restore(const Game& g) {
    auto s = g.save();
    auto other = Game::load(s);
    CHECK(other && other->save() == s);
    return *other;
}

void property() {
    Game game(5);
    CHECK(!game.choose(true) && !game.mortgage(5) && !game.sell(-1));
    land(game, 0);
    CHECK(game.current().cash == 17000);
    land(game, 1);
    CHECK(game.phase == Phase::Offer && !game.roll());
    CHECK(game.choose(true) && game.current().cash == 16200);
    for (int i = 1; i <= 5; ++i) {
        land(game, 1);
        CHECK(game.choose(true) && game.deeds[1].level == i);
    }
    land(game, 1);
    CHECK(game.rent(1) == 60 * 243 && !game.choose(true));
    game.phase = Phase::Ready;
    CHECK(game.mortgage(1) && game.rent(1) == 0 && game.current().cash == 12600);
    CHECK(game.mortgage(1) && game.rent(1) == 14580 && game.current().cash == 12120);
    CHECK(game.mortgage(1) && game.salePrice(1) == 3360);
    CHECK(game.sell(1) && game.current().cash == 15880 && game.deeds[1].owner == -1);
    CHECK(!game.sell(1));
    game.deeds[8] = {1, 1, false};
    land(game, 8);
    CHECK(game.current().cash == 15400 && game.players[1].cash == 15480);
    land(game, 14);
    CHECK(game.current().rest == 1);
    game.phase = Phase::Ready;
    CHECK(game.roll() && game.phase == Phase::Ending && game.current().rest == 0);
    land(game, 7);
    CHECK(game.current().prison == 0);
    land(game, 21);
    CHECK(game.current().prison == 2 && game.position() == jail);
    game.phase = Phase::Ready;
    CHECK(!game.useKey() && game.roll() && game.current().prison == 1);
    game.players[0].keys = 1;
    game.phase = Phase::Ready;
    CHECK(game.useKey() && game.current().prison == 0 && game.current().keys == 0);
}

void finance() {
    Game game(13);
    CHECK(!game.trade(-1, 0) && !game.trade(stocks, 1) && !game.trade(0, -1));
    CHECK(!game.trade(1, std::numeric_limits<Money>::min()));
    CHECK(!game.trade(1, std::numeric_limits<Money>::max()));
    CHECK(game.trade(0, 5) && game.investments(0) == 140);
    CHECK(!game.trade(0, -6) && !game.trade(3, 1000));
    CHECK(game.trade(0, -3) && game.current().cash == 14944);
    game.deeds[27] = {1, 0, false};
    game.deeds[1] = {0, 0, false};
    game.players[0].cash = 50;
    land(game, 27);
    CHECK(game.phase == Phase::Debt && game.current().cash == -450);
    game = restore(game);
    CHECK(!game.trade(0, 1) && !game.roll() && game.trade(0, -2));
    CHECK(game.mortgage(1) && game.phase == Phase::Ending && game.current().cash == 6);
    land(game, 27);
    CHECK(game.sell(1) && game.phase == Phase::Over);
    CHECK(restore(game).turn == 0);

    Game bot(17);
    bot.turn = 1;
    bot.deeds[27] = {0, 0, false};
    bot.deeds[1] = {1, 0, false};
    bot.players[1].cash = 5;
    bot.players[1].shares[1] = 3;
    land(bot, 27);
    CHECK(bot.phase == Phase::Ending && bot.current().cash == 10 && bot.deeds[1].mortgaged);
    land(bot, 27);
    CHECK(bot.phase == Phase::Over);
}

void lottery() {
    Game game(444);
    land(game, 2);
    CHECK(game.phase == Phase::Lottery && !game.buyTicket({2, 2, 3}) && !game.buyTicket({1, 5, 11}));
    game.untilDraw = 1;
    Game future = restore(game);
    CHECK(future.closeLottery());
    future.advance();
    Ticket winning = future.lastDraw;
    CHECK(validTicket(winning));
    for (int m = 0; m <= 3; ++m) {
        Game g = game;
        Ticket ticket = winning;
        int n = 1;
        for (int i = m; i < 3; ++i) {
            while (n == winning[0] || n == winning[1] || n == winning[2]) ++n;
            ticket[i] = n++;
        }
        CHECK(matches(ticket, winning) == m && g.buyTicket(ticket) && g.jackpot == 5150);
        CHECK(g.closeLottery());
        g.advance();
        const int payout[]{0, 300, 1500, 5150};
        CHECK(g.players[0].cash == 14700 + payout[m] && g.players[0].tickets.empty());
        CHECK(g.lastDraw == winning && g.untilDraw == 7 && g.jackpot == (m == 3 ? 5000 : 8150));
    }
}

void cards() {
    for (int i = 0; i < int(deck.size()); ++i) {
        Game game(10);
        game.players[0].space = i < perDeck ? 17 : 24;
        game.phase = Phase::Card;
        game.card = i;
        if (deck[i].effect == Effect::Travel) game.target = 1;
        game.players[0].shares[0] = 2;
        game.deeds[6] = {0, 0, false};
        auto copy = restore(game);
        CHECK(game.flip() && copy.flip() && !game.flip());
        CHECK(game.save() == copy.save() && game.phase != Phase::Card);
        if (deck[i].effect == Effect::Travel)
            CHECK(game.phase == Phase::Offer && game.current().cash == (i == 35 ? 15000 : 17000));
        if (deck[i].effect == Effect::Upgrade) CHECK(game.deeds[6].level == 1);
        if (deck[i].effect == Effect::Shares) CHECK(game.current().cash == 15000 + 2 * deck[i].amount);
        if (deck[i].effect == Effect::Key) CHECK(game.current().keys == 1);
        if (deck[i].effect == Effect::Arrest) CHECK(game.current().prison == 2);
    }
}

void previousSave() {
    // Original two-player save, partway through a roll on the classic route.
    std::ostringstream file;
    file << "RICHMAN 1 98\n0 1 7 5000 2 3 4 5 -1 -1 1 0 0\n0 0 0\n";
    for (int i = 0; i < 2; ++i) file << "15000 " << (i ? 0 : 2) << " 0 0 0\n0 0 0 0 0 0 0 0 0 0 0 0 0\n";
    for (int i = 0; i < 28; ++i) file << "-1 0 0\n";
    for (auto& company : listings) {
        file << "5";
        for (int j = 0; j < 5; ++j) file << ' ' << company.price;
        file << '\n';
    }
    file << "1\n1 0 0 0 0\nEND\n";
    auto g = Game::load(file.str());
    CHECK(g && g->count() == 2 && !g->map && g->english && g->players[1].bot && g->steps == 5);
    for (int i = 0; i < 5; ++i) g->advance();
    CHECK(g->position() == 7 && g->phase == Phase::Arrived);
    g->advance();
    CHECK(g->phase == Phase::Ending);
    CHECK(restore(*g).english);
}

void timingSave() {
    Game g(11, 1, 8, 1);
    g.turn = 1;
    g.pace = Pace::Step;
    g.advance();
    CHECK(g.phase == Phase::Trading && g.dice == Dice{});
    g = restore(g);
    g.advance();
    CHECK(g.phase == Phase::Rolling && g.log.back().type != Event::Roll);
    g = restore(g);
    g.advance();
    CHECK(g.phase == Phase::Rolled && g.position() == 0 && g.log.back().type == Event::Roll);
    CHECK(restore(g).pace == Pace::Step);
    g.advance();
    CHECK(g.phase == Phase::Walking && g.steps == g.dice[0] + g.dice[1]);
    while (g.phase == Phase::Walking) g.advance();
    CHECK(restore(g).phase == Phase::Arrived);
    Game legacy(7, 2, 6, 1, true);
    auto old = legacy.save();
    old[8] = '2';
    // Pre-expansion saves end with the event log directly after the price histories.
    const size_t extra = old.find("\n0 1 2 3 4 5 6 7 8 9 ");
    CHECK(extra != std::string::npos);
    old.erase(extra, old.find("\n1\n1 0 0 0 0\nEND", extra) - extra);
    auto loaded = Game::load(old);
    CHECK(loaded && loaded->players.size() == 6 && loaded->map == 2 && loaded->pace == Pace::Relaxed);
}

void expansion() {
    for (int map = 1; map <= 2; ++map) {
        Game g(9, map, 8, 8);
        CHECK(g.tiles[g.prisonTile()].kind == Kind::Jail);
        for (int i = 0; i < g.size(); ++i) {
            const auto kind = g.tiles[i].kind;
            Game t(9, map, 8, 8);
            t.players[0].space = (i + t.size() - 1) % t.size();
            t.dice = {2, 2};
            t.phase = Phase::Walking;
            t.steps = 1;
            t.advance();
            CHECK(t.phase == Phase::Arrived);
            t = restore(t);
            t.advance();
            t = restore(t);
            if (kind == Kind::Ferry) CHECK(t.position() == (i + t.size() / 2) % t.size());
            if (kind == Kind::Shield) CHECK(t.current().shields == 1);
            if (kind == Kind::Savings) CHECK(t.current().cash == 16500);
            if (kind == Kind::Boost) CHECK(t.steps == 3 && t.phase == Phase::Walking);
            if (kind == Kind::Toll) CHECK(t.fund == 600 && t.current().cash == 14400);
            if (kind == Kind::Pool) CHECK(t.fund == 0 && t.current().cash == 15500);
        }
        g.players[0].shields = 1;
        g.deeds[1] = {7, 4, false};
        g.dice = {2, 2};
        g.phase = Phase::Walking;
        g.steps = 1;
        g.advance();
        g.advance();
        CHECK(g.players[0].cash == 15000 && !g.players[0].shields);
        for (int n = 0; n < 7; ++n) {
            CHECK(g.turn == n);
            g.phase = Phase::Debt;
            g.players[n].cash = -1;
            CHECK(g.concede());
            g = restore(g);
            if (n < 6) {
                CHECK(g.phase == Phase::Ending);
                g.advance();
            }
        }
        CHECK(g.phase == Phase::Over && g.champion == 7);
    }
    Game transfer(8, 0, 8, 8);
    transfer.players[0].space = 4;
    transfer.card = 2;
    transfer.phase = Phase::Card;
    transfer.players[2].cash = 30;
    CHECK(transfer.flip() && transfer.players[0].cash == 18030 && transfer.players[2].cash == 0);
    for (int n = 2; n <= 8; ++n)
        for (int map = 0; map < 3; ++map) {
            Game race(7 + n, map, n, 1, true);
            for (int step = 0; step < 12000 && race.phase != Phase::Over; ++step) {
                if (step % 29 == 0) race = restore(race);
                if (race.automatic())
                    race.advance();
                else
                    switch (race.phase) {
                    case Phase::Ready: race.roll(); break;
                    case Phase::Card: race.flip(); break;
                    case Phase::Lottery: race.closeLottery(); break;
                    case Phase::Offer: race.choose(race.canBuy()); break;
                    case Phase::Debt: race.concede(); break;
                    default: throw std::runtime_error("No move");
                    }
            }
            CHECK(restore(race).phase == Phase::Over && race.champion >= 0 && race.day <= 30);
            CHECK(!race.players[race.champion].out);
        }
}
void simulation() {
    int finished = 0;
    for (unsigned seed = 1; seed <= 48; ++seed) {
        Game g(seed);
        for (int step = 0; step < 10000 && g.phase != Phase::Over; ++step) {
            if (seed == 1 || step % 101 == 0) g = restore(g);
            if (g.automatic())
                g.advance();
            else {
                CHECK(g.turn == 0);
                switch (g.phase) {
                case Phase::Ready:
                    g.useKey();
                    CHECK(g.roll());
                    break;
                case Phase::Offer: CHECK(g.choose(g.canBuy())); break;
                case Phase::Lottery:
                    g.buyTicket({2, 4, 8});
                    CHECK(g.closeLottery());
                    break;
                case Phase::Debt: CHECK(g.concede()); break;
                case Phase::Card: CHECK(g.flip()); break;
                default: throw std::logic_error("stuck");
                }
            }
            CHECK(g.position() >= 0 && g.position() < spaces);
            CHECK(g.log.size() <= logLimit && g.market.front().history.size() <= 10);
        }
        if (g.phase == Phase::Over) ++finished;
    }
    std::cout << finished << " games reached bankruptcy\n";
    CHECK(finished > 40);
}
} // namespace

int main() try {
    property();
    finance();
    lottery();
    cards();
    previousSave();
    timingSave();
    expansion();
    simulation();
    Game g(100);
    CHECK(!Game::load("") && !Game::load(g.save() + "bad") && !Game::load(g.save().substr(0, 80)));
    g.phase = Phase::Card;
    g.card = 4;
    g.target = spaces;
    CHECK(!Game::load(g.save()));
    Game malformed(10);
    malformed.log.back().type = Event::Limit;
    malformed.log.back().index = malformed.count();
    CHECK(!Game::load(malformed.save()));
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
