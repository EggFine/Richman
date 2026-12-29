#include "Lan.hpp"
#include <array>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>

using namespace rich;
using namespace std::chrono_literals;
#define CHECK(x)                                                                                                 \
    do {                                                                                                         \
        if (!(x)) throw std::runtime_error("Failed at " + std::to_string(__LINE__) + ": " #x);                   \
    } while (false)

namespace {
struct Station {
    Lan net;
    Game game{1};
    bool done{};
    void update() {
        net.poll(game);
        CHECK(net.error() == Lan::Error::None);
        if (net.status() != Lan::Status::Playing) return;
        if (game.day == 2) {
            done = true;
            return;
        }
        const bool host = net.owner();
        if (game.automatic()) {
            if (host) {
                game.advance();
                net.publish(game);
            }
            return;
        }
        if (game.phase == Phase::Auction) {
            if (game.canBid(net.seat()) && net.sendOrder(game, {Move::Bid, 0, 0, {}, game.decision}))
                net.publish(game);
            return;
        }
        if (net.seat() != game.turn) return;
        Order order;
        switch (game.phase) {
        case Phase::Ready: order.type = Move::Roll; break;
        case Phase::Dock: order = {Move::Freight, 0, 0, {}, game.decision}; break;
        case Phase::Junction: {
            auto list = game.options();
            const auto k = game.turn % 2 || game.hub(game.position()) == Hub::Metro ? list.size() - 1 : 0;
            order = {Move::Route, int(list[k].ride), 0, {}, game.decision};
            break;
        }
        case Phase::Defense: order = {Move::Defend, 0, 0, {}, game.decision}; break;
        case Phase::Offer: order.type = Move::Buy; break;
        case Phase::Card: order.type = Move::Flip; break;
        case Phase::Lottery: order.type = Move::LeaveLotto; break;
        default: throw std::runtime_error("blocked");
        }
        if (net.sendOrder(game, order)) net.publish(game);
    }
};

void marketSession() {
    Station host, a, b, spectator, wrongPin;
    constexpr auto address = "127.0.0.1";
    CHECK(host.net.host(0, 3, false, 0, true, true, "3456", 2));
    auto layout = host.game.layout;
    std::swap(layout[1], layout[3]);
    host.net.layout(layout);
    auto plan = RoutePlan::standard(28);
    plan.reverse = true;
    plan.bends[1] = 1;
    host.net.transport(plan);
    auto port = host.net.port();
    const auto wait = [&](auto complete) {
        auto end = std::chrono::steady_clock::now() + 3s;
        while (!complete()) {
            CHECK(std::chrono::steady_clock::now() < end);
            for (auto s : {&host, &a, &b, &spectator, &wrongPin}) s->net.poll(s->game);
            std::this_thread::sleep_for(2ms);
        }
    };
    CHECK(wrongPin.net.join(address, port, false, "1122"));
    wait([&] { return wrongPin.net.status() == Lan::Status::Offline; });
    CHECK(host.net.connected() == 1);
    CHECK(a.net.join(address, port, false, "3456"));
    CHECK(b.net.join(address, port, false, "3456"));
    wait([&] { return a.net.connected() == 3 && b.net.connected() == 3; });
    auto& g = host.game;
    CHECK(host.net.start(g, 1234));
    wait([&] { return a.net.status() == Lan::Status::Playing && b.net.status() == Lan::Status::Playing; });
    CHECK(a.game.layout == layout && b.game.skills && g.advanced);
    CHECK(b.game.traffic() && b.game.journey.map->plan == plan);
    CHECK(spectator.net.join(address, port, true, "3456"));
    wait([&] { return spectator.net.status() == Lan::Status::Playing; });
    CHECK(spectator.net.watching() && host.net.connected() == 3 && host.net.viewers() == 1);
    CHECK(!spectator.net.sendOrder(spectator.game, {Move::Roll}));
    const int buyer = a.net.seat(), second = b.net.seat();
    g.players[0].space = 5;
    g.phase = Phase::Offer;
    CHECK(g.choose(false));
    CHECK(g.bid(0, 990));
    host.net.publish(g);
    wait([&] {
        return a.game.phase == Phase::Auction && b.game.phase == Phase::Auction &&
               spectator.game.phase == Phase::Auction;
    });
    CHECK(spectator.game.auction.bids[0] == sealed && a.game.auction.bids[0] == sealed);
    CHECK(!applyOrder(g, buyer, {Move::Bid, 0, 4000, {}, g.decision - 1}));
    a.net.sendOrder(a.game, {Move::Bid, 0, 1350, {}, g.decision});
    b.net.sendOrder(b.game, {Move::Bid, 0, 1160, {}, g.decision});
    wait([&] {
        return a.game.phase == Phase::Ending && b.game.phase == Phase::Ending &&
               spectator.game.phase == Phase::Ending;
    });
    CHECK(g.deeds[5].owner == buyer && a.game.current().cash == 15000 && g.players[buyer].cash == 13650);
    CHECK(g.players[second].cash == 15000 && g.save(true) == spectator.game.save(true));
    g.phase = Phase::Ready;
    CHECK(g.propose({buyer, -1, 5, 1800}));
    host.net.publish(g);
    wait([&] { return a.game.phase == Phase::Deal; });
    CHECK(!applyOrder(g, second, {Move::Answer, 1, 0, {}, g.decision}));
    CHECK(b.game.difficulty == 2);
    a.net.sendOrder(a.game, {Move::Counter, 0, 100, {}, g.decision});
    wait([&] { return g.countered && a.game.countered && b.game.countered && spectator.game.countered; });
    CHECK(g.responding() == 0 && g.deal.cash == 1900 && g.current().cash == 15000);
    CHECK(host.net.sendOrder(g, {Move::Answer, 1, 0, {}, g.decision}));
    host.net.publish(g);
    wait([&] { return a.game.deeds[5].owner == 0 && b.game.deeds[5].owner == 0; });
    CHECK(g.players[buyer].cash == 15550 && g.current().cash == 13100);
    g.turn = buyer;
    g.players[buyer].space = 2;
    g.phase = Phase::Rolled;
    g.dice = {2, 3};
    g.steps = 5;
    g.advance();
    CHECK(g.phase == Phase::Junction);
    host.net.publish(g);
    wait([&] { return a.game.phase == Phase::Junction && spectator.game.phase == Phase::Junction; });
    const auto ride = Order{Move::Route, int(Ride::Metro), 0, {}, g.decision};
    a.net.sendOrder(a.game, ride);
    a.net.sendOrder(a.game, ride);
    wait([&] { return g.inTransit() && a.game.inTransit() && b.game.inTransit() && spectator.game.inTransit(); });
    CHECK(g.current().cash == 15250 && g.save(true) == spectator.game.save(true));
    a.net.leave();
    wait([&] { return g.players[buyer].bot && b.game.players[buyer].bot; });
    CHECK(a.net.canReturn() && a.net.reconnect());
    wait([&] { return a.net.status() == Lan::Status::Playing && !b.game.players[buyer].bot; });
    CHECK(a.net.seat() == buyer && !a.game.players[buyer].bot && a.game.save(true) == g.save(true));
    CHECK(a.game.inTransit() && g.current().cash == 15250 && !applyOrder(g, buyer, ride));
    g.advance();
    host.net.publish(g);
    wait([&] {
        return a.game.position() == g.position() && b.game.position() == g.position() &&
               spectator.game.position() == g.position();
    });
    CHECK(g.steps == 4 && g.journey.used && g.current().cash == 15250);
    for (int i = 0; i < 35; ++i) {
        ++g.serial;
        host.net.publish(g);
        wait([&] {
            return a.game.serial == g.serial && b.game.serial == g.serial && spectator.game.serial == g.serial;
        });
    }
    CHECK(a.game.save(true) == g.save(true) && b.game.save(true) == g.save(true));
}

void run(int role, unsigned short port) {
    Station host;
    std::array<Station, 7> guests;
    if (role != 2) {
        CHECK(host.net.host(bayMap, 8, true, port, true, true));
        Family rules;
        rules.flags = Switches::all;
        rules.goal = Goal::Short;
        host.net.configure(rules);
        RoutePlan plan = RoutePlan::standard(64);
        plan.exits[1] = 8;
        plan.startCash = 20000;
        std::swap(plan.hubFrom[3], plan.hubFrom[4]);
        host.net.transport(plan);
        port = host.net.port();
        std::cout << "port " << port << std::endl;
    }
    if (role == 2) CHECK(host.net.join("127.0.0.1", port));
    if (!role)
        for (auto& guest : guests) CHECK(guest.net.join("127.0.0.1", port));
    const auto timeout = std::chrono::steady_clock::now() + 18s;
    for (;;) {
        CHECK(std::chrono::steady_clock::now() < timeout);
        host.update();
        if (host.net.owner() && host.net.connected() == 8 && host.net.status() == Lan::Status::Lobby)
            CHECK(host.net.start(host.game, 111));
        bool done = host.done;
        if (!role)
            for (auto& guest : guests) {
                guest.update();
                done = done && guest.done;
            }
        if (done) break;
        std::this_thread::sleep_for(3ms);
    }
    CHECK(host.game.count() == 8 && host.game.turn == 0 && host.game.day == 2);
    CHECK(host.game.modern && host.game.limit() == 15 && host.game.rules.flags == Switches::all);
    CHECK(host.game.traffic() && host.game.hub(4) == Hub::Airport && host.game.journey.map->plan.exits[1] == 8);
    if (role) {
        std::cout << "seat " << host.net.seat() << " day 2\n" << host.game.save(true) << std::flush;
        std::this_thread::sleep_for(role == 1 ? 350ms : 500ms);
        return;
    }
    int seen = 1;
    for (auto& guest : guests) {
        CHECK(guest.game.save(true) == host.game.save(true));
        seen |= 1 << guest.net.seat();
    }
    CHECK(seen == 255);
    Station extra;
    CHECK(extra.net.join("127.0.0.1", port));
    for (int i = 0; i < 100 && extra.net.status() != Lan::Status::Offline; ++i) {
        host.net.poll(host.game);
        extra.net.poll(extra.game);
        std::this_thread::sleep_for(2ms);
    }
    CHECK(extra.net.status() == Lan::Status::Offline && host.net.connected() == 8);
    const int departed = guests[0].net.seat();
    host.game.turn = departed;
    host.game.players[departed].cash = -1;
    host.game.players[departed].shares[0] = 1;
    host.game.phase = Phase::Debt;
    guests[0].net.leave();
    for (int i = 0; i < 100 && host.net.connected() == 8; ++i) {
        host.net.poll(host.game);
        std::this_thread::sleep_for(2ms);
    }
    CHECK(host.game.players[departed].bot && host.net.connected() == 7);
    CHECK(host.game.phase == Phase::Ending && host.game.current().cash >= 0);
    host.net.leave();
    for (int i = 0; i < 100 && guests[1].net.status() != Lan::Status::Offline; ++i) {
        guests[1].net.poll(guests[1].game);
        std::this_thread::sleep_for(2ms);
    }
    CHECK(guests[1].net.status() == Lan::Status::Offline);
}
} // namespace

int main(int argc, char** argv) try {
    Game g(13, 1, 8, 8);
    CHECK(!applyOrder(g, 1, {Move::Roll}) && !applyOrder(g, 0, {Move::Trade, 999, 5000}));
    CHECK(!applyOrder(g, 0, {Move::Buy}) && !applyOrder(g, 0, {Move::Sell, -1}));
    CHECK(applyOrder(g, 0, {Move::Roll}) && !applyOrder(g, 0, {Move::Roll}));
    if (argc == 1) {
        run(0, 0);
        marketSession();
    } else if (std::string_view(argv[1]) == "--server")
        run(1, 0);
    else if (argc == 3 && std::string_view(argv[1]) == "--client")
        run(2, static_cast<unsigned short>(std::stoi(argv[2])));
    else
        return 2;
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
