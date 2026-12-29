#include "Lan.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>
using namespace rich;
#define CHECK(x)                                                                                                 \
    do {                                                                                                         \
        if (!(x)) throw std::runtime_error("line " + std::to_string(__LINE__) + ": " + #x);                      \
    } while (false)
namespace {
void restored(const Game& g) {
    for (bool view : {false, true}) {
        auto data = g.save(view);
        const auto old = Game::load(data, view);
        if (!old || old->save(view) != data)
            throw std::runtime_error("Invalid phase " + std::to_string(int(g.phase)) + " day " +
                                     std::to_string(g.day) + " space " + std::to_string(g.position()) + " map " +
                                     std::to_string(g.map) + " flags " + std::to_string(g.validTraffic()) + " " +
                                     std::to_string(g.validExpansion()) + " steps " + std::to_string(g.steps));
    }
}
Game pilot() {
    Game g(77, 0, 2, 2, true, true, true);
    CHECK(g.enableTraffic());
    CHECK(g.journey.map->roads.connected(3));
    CHECK(g.journey.map->branch(1) == 5);
    return g;
}
void corridor() {
    auto g = pilot();
    g.players[0].space = 1;
    g.steps = 5;
    g.dice = {2, 3};
    g.phase = Phase::Rolled;
    g.advance();
    CHECK(g.phase == Phase::Junction && g.options().size() == 2);
    CHECK(g.options()[0].landing == 6 && g.options()[1].next == 5);
    restored(g);
    const auto before = g.save();
    CHECK(!g.routeChoice(Ride::Boat) && g.save() == before);
    g.expire();
    g.advance();
    CHECK(g.position() == 2 && g.steps == 4 && g.phase == Phase::Junction);
    g.barriers[3] = 1;
    g.deeds[5] = {1, 1, false, Use::Shop};
    CHECK(g.routeChoice(Ride::Metro) && g.current().cash == 14700);
    CHECK(!g.routeChoice(Ride::Metro));
    restored(g);
    g.advance();
    CHECK(g.position() == 9 && g.steps == 3 && g.journey.used && g.barriers[3] == 1 &&
          g.players[1].cash == 15000);
    restored(g);
    auto h = pilot();
    h.players[0].space = 5;
    h.steps = 2;
    h.dice = {1, 1};
    h.phase = Phase::Walking;
    h.advance();
    CHECK(h.phase == Phase::Dock && h.position() == 6);
    CHECK(h.loadCargo(0) && h.phase == Phase::Junction && h.current().cash == 14800);
    restored(h);
    CHECK(h.routeChoice(Ride::Boat));
    h.advance();
    CHECK(h.position() == 13 && h.steps == 0 && h.phase == Phase::Arrived && h.current().cash == 14600);
    CHECK(h.current().cargo.goal == 11);
    h.players[0].space = 10;
    h.phase = Phase::Walking;
    h.steps = 1;
    h.advance();
    CHECK(h.current().cargo.type < 0 && h.current().cash == 15600);
    auto a = pilot();
    a.players[0].boarding = 3;
    CHECK(!a.fly(-1) && !a.fly(3) && a.fare(10) == 1200 && a.fare(24) == 2500);
    CHECK(a.fly(10) && a.current().cash == 13800);
    restored(a);
    a.advance();
    CHECK(a.position() == 10 && a.phase == Phase::Ready && !a.fly(24));
    CHECK(a.roll() && a.journey.used);
    restored(a);
    auto w = pilot();
    CHECK(w.tender(2) && w.reserve() == 400);
    restored(w);
    CHECK(w.bid(0, 400) && w.bid(1, 450));
    CHECK(w.journey.leases[2].owner == 1 && w.phase == Phase::Ready);
    CHECK(w.deeds[2].owner == -1 && !w.tender(3));
    restored(w);
    auto disconnected = Game::load(before);
    CHECK(disconnected);
    disconnected->takeOver(0);
    CHECK(disconnected->automatic());
    disconnected->advance();
    CHECK(disconnected->phase == Phase::Walking);
}
void openingRoutes() {
    // The three five-step openings in Docs/Transit.md must remain reproducible.
    Game opening(90, bayMap, 2, 2, true, true, true);
    CHECK(opening.shop(0) && opening.use(0, 5) && opening.roll());
    for (int i = 0; i < 3; ++i) opening.advance();
    CHECK(opening.position() == 1 && opening.phase == Phase::Junction && opening.steps == 4);
    CHECK(opening.options().at(0).landing == 5 && opening.options().at(1).landing == 15);
    for (Ride way : {Ride::Road, Ride::Branch, Ride::Metro}) {
        Game g = opening;
        const auto before = g.current().cash;
        CHECK(g.routeChoice(way == Ride::Branch ? Ride::Branch : Ride::Road));
        g.advance();
        if (way != Ride::Branch) {
            CHECK(g.phase == Phase::Junction && g.position() == 2);
            CHECK(g.options().at(1).landing == 20);
            CHECK(g.routeChoice(way));
        }
        for (int i = 0; i < 3; ++i) g.advance();
        CHECK(g.phase == Phase::Arrived && g.steps == 0);
        CHECK(g.position() == (way == Ride::Branch ? 15 : way == Ride::Road ? 5 : 20));
        CHECK(g.current().boarding == (way == Ride::Road ? 3 : way == Ride::Metro ? 19 : -1));
        CHECK(g.current().cash == before - (way == Ride::Metro ? 300 : 0));
        restored(g);
    }
    for (int map : {1, 2}) {
        Game plain(90, map, 2, 2, true, true, true);
        Game transit = plain;
        CHECK(transit.enableTraffic());
        const int stop = int(std::ranges::find(plain.tiles, Kind::Ferry, &Tile::kind) - plain.tiles.begin());
        CHECK(stop < plain.size());
        for (auto* g : {&plain, &transit}) {
            g->players[0].space = stop;
            g->phase = Phase::Arrived;
            g->advance();
            CHECK(g->position() == (g->traffic() ? stop : (stop + g->size() / 2) % g->size()));
            restored(*g);
        }
    }
}
void concessionTerm() {
    Game g(22, bayMap, 2, 2, true, true, true);
    CHECK(g.tender(3) && g.bid(0, 650) && g.bid(1, 0));
    CHECK(g.journey.leases[3].until == 8);
    const auto start = g.players[0].cash;
    for (int day = 1; day <= 8; ++day) {
        g.turn = 1;
        g.phase = Phase::Ending;
        g.advance();
        CHECK(g.day == day + 1);
        CHECK(g.journey.leases[3].owner == (day < 7 ? 0 : -1));
        // Six normal days, then the first holiday day, then no further payments.
        CHECK(g.players[0].cash == start + (day < 7 ? day * 25 : 250));
        restored(g);
    }
}
void mapsAndEconomy() {
    for (int route = 0; route < 4; ++route) {
        Game g(8, route, 8, 8, true, true, true);
        const auto count = g.size();
        auto config = RoutePlan::standard(count);
        std::swap(config.hubFrom[2], config.hubFrom[3]);
        config.reverse = true;
        config.startCash = 20000;
        config.payday = 2500;
        config.bends[0] = 2;
        CHECK(g.enableTraffic(config));
        const auto& net = *g.journey.map;
        CHECK(net.platforms.size() == 6 && net.docks.size() == 4 && net.airports.size() == 3);
        CHECK(net.roads.connected(3));
        CHECK(net.roads.exact(0, 2, 3).size() == 2);
        CHECK(net.roads.shortest(0, count - 1, 3));
        CHECK(g.current().cash == 20000 && g.hub(2) == Hub::Airport);
        auto layout = g.layout;
        RoutePlan candidate;
        auto code = encodePlan(route, layout, config);
        CHECK(decodePlan(code, route, layout, candidate) && candidate == config);
        auto invalid = config;
        invalid.exits[0] = 200;
        CHECK(!decodePlan(encodePlan(route, layout, invalid), route, layout, candidate));
        CHECK(!decodePlan(code + " 42", route, layout, candidate) && candidate == config);
        auto duplicate = layout;
        duplicate[2] = duplicate[0];
        CHECK(!decodePlan(encodePlan(route, duplicate, config), route, layout, candidate));
        CHECK(!decodePlan(code, (route + 1) % 4, layout, candidate));
        restored(g);
        g.players[0].space = net.docks[1];
        g.day = 2;
        CHECK(!g.sailing(g.position()));
        g.day = 1;
        CHECK(g.sailing(g.position()));
        g.day = 10;
        CHECK(!g.sailing(g.position()));
        g.players[0].boarding = 2;
        CHECK(!g.fly(net.airports[1]));
        g.day = 19;
        CHECK(g.fare(net.link(2, Ride::Flight)) == 1800);
        g.day = 1;
        g.players[0].space = 1;
        g.phase = Phase::Rolled;
        g.steps = 3;
        g.dice = {2, 1};
        g.advance();
        CHECK(g.phase == Phase::Junction);
        auto generation = g.decision;
        CHECK(!applyOrder(g, 1, {Move::Route, 1, 0, {}, generation}));
        CHECK(!applyOrder(g, 0, {Move::Route, 1, 0, {}, generation - 1}));
        CHECK(applyOrder(g, 0, {Move::Route, 1, 0, {}, generation}));
        CHECK(!applyOrder(g, 0, {Move::Route, 1, 0, {}, generation}));
        g.advance();
        CHECK(g.position() == net.branch(1));
        restored(g);
        auto broken = g;
        broken.journey.next = count;
        CHECK(!Game::load(broken.save()));
        broken = g;
        broken.players[2].cargo = {-1, 1, 5, false};
        CHECK(!Game::load(broken.save()));
    }
    Game g(2, 3, 2, 2, true, true, true);
    g.players[0].space = 11;
    CHECK(g.forward(11) == 16 && g.forward(15) == 9 && g.forward(63) == 57 && g.forward(59) == 0);
    g.deeds[3] = {0, 0, false, Use::Factory};
    g.deeds[4] = {1, 0, false, Use::Shop};
    g.players[0].cargo = {1, 20, 1, false};
    g.phase = Phase::Ending;
    g.advance();
    CHECK(g.players[0].cargo.type < 0 && g.log.back().type == Event::Expired);
    g.journey.leases[2] = {0, 5, 1599};
    g.phase = Phase::Ending;
    g.advance();
    CHECK(g.day == 2 && g.journey.volume[0] == 1 && g.journey.leases[2].paid == 1600);
    g.day = 4;
    g.turn = 1;
    g.phase = Phase::Ending;
    g.advance();
    CHECK(g.journey.leases[2].owner < 0);
    g.day = 9;
    g.turn = 1;
    g.players[0].cargo = {1, 20, 2, false};
    g.phase = Phase::Ending;
    g.advance();
    CHECK(g.players[0].cargo.remaining == 3);
    g.day = 13;
    CHECK(g.works(1));
    g.day = 25;
    g.phase = Phase::Rolled;
    g.players[0].space = 2;
    g.dice = {2, 3};
    g.steps = 5;
    g.advance();
    CHECK(g.options().size() == 3 && g.routeChoice(Ride::Express) && g.journey.used);
    restored(g);
}
void season() {
    for (unsigned seed = 1; seed <= 12; ++seed) {
        const int map = seed % 4;
        Game g(seed, map, 8, 1, true, true, true);
        CHECK(g.enableTraffic());
        for (int n = 0; n < 16000 && g.phase != Phase::Over; ++n) {
            if (n % 31 == 0 || g.phase == Phase::Junction || g.inTransit() || g.phase == Phase::Dock) restored(g);
            if (g.automatic()) {
                g.advance();
                continue;
            }
            switch (g.phase) {
            case Phase::Ready: {
                bool flying = false;
                if (g.current().boarding >= 0 && g.current().cash > 4000)
                    flying = g.fly(g.journey.map->link(g.current().boarding, Ride::Flight));
                if (!flying) CHECK(g.roll());
                break;
            }
            case Phase::Junction: CHECK(g.routeChoice(g.options().back().ride)); break;
            case Phase::Dock: CHECK(g.loadCargo(g.current().cash >= 800 ? 0 : -1)); break;
            case Phase::Offer: CHECK(g.choose(g.day % 2 == 1 && g.canBuy())); break;
            case Phase::Auction: CHECK(g.bid(0, 0)); break;
            case Phase::Deal:
            case Phase::Defense: g.expire(); break;
            case Phase::Card: CHECK(g.flip()); break;
            case Phase::Lottery: CHECK(g.closeLottery()); break;
            case Phase::Debt: CHECK(g.concede()); break;
            default: throw std::runtime_error("Blocked");
            }
        }
        CHECK(g.phase == Phase::Over && g.champion >= 0);
        restored(g);
    }
}
} // namespace
int main() try {
    corridor();
    openingRoutes();
    concessionTerm();
    mapsAndEconomy();
    season();
    std::cout << "Pilot corridor: branch, metro, dock, shipment, flight, lease and takeover passed.\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << "\n";
    return 1;
}
