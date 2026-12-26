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
        if (net.seat() != game.turn) return;
        Order order;
        switch (game.phase) {
        case Phase::Ready: order.type = Move::Roll; break;
        case Phase::Offer: order.type = Move::Buy; break;
        case Phase::Card: order.type = Move::Flip; break;
        case Phase::Lottery: order.type = Move::LeaveLotto; break;
        default: throw std::runtime_error("blocked");
        }
        if (net.sendOrder(game, order)) net.publish(game);
    }
};

void run(int role, unsigned short port) {
    Station host;
    std::array<Station, 7> guests;
    if (role != 2) {
        CHECK(host.net.host(1, 8, true, port));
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
    if (argc == 1)
        run(0, 0);
    else if (std::string_view(argv[1]) == "--server")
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
