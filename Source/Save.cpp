#include "Game.hpp"
#include <algorithm>
#include <sstream>

namespace rich {
std::string Game::save(bool network) const {
    std::ostringstream out;
    out << "RICHMAN 3 " << (network ? std::minstd_rand(1) : random) << ' ' << map << ' ' << count() << ' ' << race
        << ' ' << fund << ' ' << champion << '\n'
        << turn << ' ' << day << ' ' << untilDraw << ' ' << jackpot << ' ' << int(phase) << ' ' << dice[0] << ' '
        << dice[1] << ' ' << steps << ' ' << card << ' ' << target << ' ' << english << ' ' << muted << ' '
        << int(pace) << '\n';
    const auto numbers = [&](Ticket t) { out << t[0] << ' ' << t[1] << ' ' << t[2] << '\n'; };
    numbers(lastDraw);
    for (const auto& p : players) {
        out << p.bot << ' ' << p.out << ' ' << p.shields << ' ' << p.cash << ' ' << p.space << ' ' << p.prison
            << ' ' << p.rest << ' ' << p.keys << '\n';
        for (auto quantity : p.shares) out << quantity << ' ';
        out << p.tickets.size() << '\n';
        for (auto t : p.tickets) numbers(t);
    }
    for (const auto& d : deeds) out << d.owner << ' ' << d.level << ' ' << d.mortgaged << '\n';
    for (const auto& q : market) {
        out << q.history.size();
        for (int price : q.history) out << ' ' << price;
        out << '\n';
    }
    out << log.size() << '\n';
    for (const auto& e : log)
        out << e.day << ' ' << e.player << ' ' << int(e.type) << ' ' << e.index << ' ' << e.amount << '\n';
    out << "END\n";
    return out.str();
}

std::optional<Game> Game::load(std::string_view data) {
    if (data.size() > 512 * 1024) return {};
    std::istringstream in{std::string(data)};
    Game g(1);
    std::string tag;
    int version, stage, speed;
    std::uint64_t state;
    if (!(in >> tag >> version >> state) || tag != "RICHMAN" || (version < 1 || version > 3) ||
        state < std::minstd_rand::min() || state > std::minstd_rand::max())
        return {};
    if (version >= 2) {
        int seats;
        if (!(in >> g.map >> seats >> g.race >> g.fund >> g.champion) || seats < 2 || seats > maxPlayers ||
            g.map < 0 || g.map >= int(std::size(maps)) || g.fund < 0 || g.fund > 100'000'000'000 ||
            g.champion < -1 || g.champion >= seats)
            return {};
        g.tiles = maps[g.map];
        g.players.resize(seats);
        g.deeds.resize(g.tiles.size());
    }
    g.random.seed(std::uint32_t(state));
    if (!(in >> g.turn >> g.day >> g.untilDraw >> g.jackpot >> stage >> g.dice[0] >> g.dice[1] >> g.steps >>
          g.card >> g.target >> g.english >> g.muted >> speed))
        return {};
    if (speed < 0 || speed > (version < 3 ? 1 : int(Pace::Step))) return {};
    g.pace = version < 3 ? Pace::Relaxed : Pace(speed);
    if (g.turn < 0 || g.turn >= g.count() || g.day < 1 || g.day > 10000000 || g.untilDraw < 1 ||
        g.untilDraw > 7 || g.jackpot < basePot || g.jackpot > 100'000'000'000 || stage < 0 ||
        stage > (version < 3 ? int(Phase::Over) : int(Phase::Arrived)))
        return {};
    g.phase = Phase(stage);
    if (version >= 2 && ((g.phase == Phase::Over) != (g.champion >= 0))) return {};
    if (g.dice != Dice{} && std::ranges::any_of(g.dice, [](int d) { return d < 1 || d > 6; })) return {};
    const bool moving = g.phase == Phase::Walking || g.phase == Phase::Rolling || g.phase == Phase::Rolled;
    if (moving ? (g.steps < 1 || g.steps > std::max(3, g.dice[0] + g.dice[1])) : g.steps != 0) return {};
    if ((g.phase == Phase::Ready || g.phase == Phase::Trading) && g.dice != Dice{}) return {};
    if (g.phase == Phase::Rolled && g.steps != g.dice[0] + g.dice[1]) return {};
    auto& draw = g.lastDraw;
    if (!(in >> draw[0] >> draw[1] >> draw[2]) || (draw != Ticket{} && !validTicket(draw))) return {};

    for (int i = 0; i < g.count(); ++i) {
        auto& p = g.players[i];
        if (version >= 2 && (!(in >> p.bot >> p.out >> p.shields) || p.shields < 0 || p.shields > 10000000))
            return {};
        if (!(in >> p.cash >> p.space >> p.prison >> p.rest >> p.keys) || p.cash < -1'000'000'000'000 ||
            p.cash > 100'000'000'000'000'000 || p.space < 0 || p.space >= g.size() || p.prison < 0 ||
            p.prison > 2 || p.rest < 0 || p.rest > 1 || p.keys < 0 || p.keys > 10000000 ||
            (p.prison && p.space != g.prisonTile()) || (p.rest && g.tiles[p.space].kind != Kind::Park))
            return {};
        if (version == 1 && g.phase == Phase::Over && g.turn == i) {
            p.out = true;
            g.champion = 1 - i;
        }
        const bool owing = p.out || (g.turn == i && g.phase == Phase::Debt);
        if (owing != (p.cash < 0)) return {};
        for (Money& quantity : p.shares)
            if (!(in >> quantity) || quantity < 0 || quantity > maxShares) return {};
        int count;
        if (!(in >> count) || count < 0 || count > ticketLimit) return {};
        p.tickets.resize(count);
        for (auto& t : p.tickets)
            if (!(in >> t[0] >> t[1] >> t[2]) || !validTicket(t)) return {};
    }
    if (g.active() < 1 || (g.champion >= 0 && g.players[g.champion].out) ||
        (g.phase != Phase::Over && (g.active() < 2 || (g.current().out && g.phase != Phase::Ending))))
        return {};
    for (int i = 0; i < g.size(); ++i) {
        auto& d = g.deeds[i];
        if (!(in >> d.owner >> d.level >> d.mortgaged) || d.owner < -1 || d.owner >= g.count() || d.level < 0 ||
            d.level > maxLevel || (d.owner == -1 && (d.level || d.mortgaged)) ||
            (d.owner != -1 && g.tiles[i].kind != Kind::City))
            return {};
    }
    for (auto& q : g.market) {
        int size;
        if (!(in >> size) || size < 5 || size > 10) return {};
        q.history.resize(size);
        for (int& price : q.history)
            if (!(in >> price) || price < 1 || price > maxQuote) return {};
    }

    // A restored decision must actually have a way forward.
    const Kind here = g.tiles[g.position()].kind;
    if (g.phase == Phase::Card) {
        if (g.card < 0 || g.card >= int(deck.size()) || here != (g.card < perDeck ? Kind::Fate : Kind::Chance))
            return {};
        if (deck[g.card].effect == Effect::Travel) {
            if (g.target < 0 || g.target >= g.size() || !g.tiles[g.target].destination()) return {};
        } else if (g.target != -1)
            return {};
    } else if (g.card != -1 || g.target != -1)
        return {};
    if (g.phase == Phase::Trading && !g.current().bot) return {};
    if (g.phase == Phase::Offer && here != Kind::City) return {};
    if (g.phase == Phase::Lottery && (g.current().bot || here != Kind::Lotto)) return {};
    if (g.phase == Phase::Debt && (g.current().bot || g.netWorth(g.turn) == g.current().cash)) return {};

    int count;
    if (!(in >> count) || count < 1 || count > logLimit) return {};
    g.log.resize(count);
    for (auto& e : g.log) {
        int type;
        if (!(in >> e.day >> e.player >> type >> e.index >> e.amount) || type < 0 || type > int(Event::Stayed) ||
            e.day < 1 || e.day > g.day || e.player < 0 || e.player >= g.count() ||
            e.amount < -1'000'000'000'000 || e.amount > 100'000'000'000'000'000)
            return {};
        e.type = Event(type);
        const int limit = e.type == Event::Card
                              ? int(deck.size())
                              : (e.type == Event::StockBuy || e.type == Event::StockSell ? stocks : g.size());
        if (e.index < 0 || e.index >= limit || (e.type == Event::Limit && e.index >= g.count())) return {};
    }
    if (!(in >> tag) || tag != "END" || in >> tag) return {};
    // Earlier saves logged the roll before animating it.
    if (version < 3 && g.phase == Phase::Rolling && g.log.back().type == Event::Roll && g.log.size() > 1)
        g.log.pop_back();
    return g;
}
} // namespace rich
