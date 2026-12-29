#include "Game.hpp"
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace rich {
std::string Game::save(bool network) const {
    std::ostringstream out;
    out << (modern      ? "RICHMAN 7 "
            : traffic() ? "RICHMAN 6 "
                        : "RICHMAN 5 ")
        << (network ? std::minstd_rand(1) : random) << ' ' << map << ' ' << count() << ' ' << race << ' ' << fund
        << ' ' << champion << '\n'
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
    for (const int i : layout) out << i << ' ';
    out << '\n';
    out << advanced << ' ' << skills << ' ' << offered << ' ' << usedItem << ' ' << zoned << ' ' << news << ' '
        << guided << ' ' << decision << ' ' << serial << '\n';
    for (const auto& p : players) {
        for (auto n : p.bag) out << n << ' ';
        out << '\n';
    }
    for (int i = 0; i < size(); ++i)
        out << barriers[i] << ' ' << int(deeds[i].use) << ' ' << deeds[i].closed << '\n';
    for (auto b : auction.bids) out << (network && b >= 0 && phase == Phase::Auction ? sealed : b) << ' ';
    out << '\n'
        << deal.peer << ' ' << deal.give << ' ' << deal.want << ' ' << deal.cash << ' ' << deal.item << ' '
        << countered << ' ' << difficulty << '\n';
    if (modern) {
        out << rules.flags << ' ' << int(rules.goal) << '\n';
        for (int i = 0; i < count(); ++i) {
            const auto& s = rules.styles[i];
            out << s.actor << ' ' << s.color << ' ' << std::quoted(s.nickname) << '\n';
        }
    }
    if (hasPlan()) {
        const auto& plan = journey.map->plan;
        for (int n : plan.exits) out << n << ' ';
        for (int n : plan.bends) out << n << ' ';
        for (int j = 0; j < size(); ++j) out << plan.hubFrom[j] << ' ';
        out << plan.startCash << ' ' << plan.payday << ' ' << plan.reverse << ' ' << journey.next << ' '
            << int(journey.ride) << ' ' << journey.used << ' ' << journey.offered << ' ' << journey.tendered
            << ' ' << journey.tender << '\n';
        for (auto v : journey.volume) out << v << ' ';
        for (const auto& p : players)
            out << p.boarding << ' ' << p.cargo.type << ' ' << p.cargo.goal << ' ' << p.cargo.remaining << ' '
                << p.cargo.fresh << '\n';
        for (int j = 0; j < size(); ++j) {
            const auto& l = journey.leases[j];
            out << l.owner << ' ' << l.until << ' ' << l.paid << '\n';
        }
    }
    out << log.size() << '\n';
    for (const auto& e : log)
        out << e.day << ' ' << e.player << ' ' << int(e.type) << ' ' << e.index << ' ' << e.amount << '\n';
    out << "END\n";
    return out.str();
}

std::optional<Game> Game::load(std::string_view data, bool publicState) {
    if (data.size() > 512 * 1024) return {};
    std::istringstream in{std::string(data)};
    Game g(1);
    std::string tag;
    int version, stage, speed;
    std::uint64_t state;
    if (!(in >> tag >> version >> state) || tag != "RICHMAN" || (version < 1 || version > 7) ||
        state < std::minstd_rand::min() || state > std::minstd_rand::max())
        return {};
    if (version >= 2) {
        int seats;
        if (!(in >> g.map >> seats >> g.race >> g.fund >> g.champion) || seats < 2 || seats > maxPlayers ||
            g.map < 0 || g.map >= int(std::size(maps)) || (g.map == bayMap && version < 6) || g.fund < 0 ||
            g.fund > 100'000'000'000 || g.champion < -1 || g.champion >= seats)
            return {};
        g.tiles.assign(maps[g.map].begin(), maps[g.map].end());
        g.layout.resize(g.tiles.size());
        for (int i = 0; i < g.size(); ++i) g.layout[i] = i;
        g.players.resize(seats);
        g.deeds.resize(g.tiles.size());
        g.barriers.assign(g.tiles.size(), -1);
    }
    g.random.seed(std::uint32_t(state));
    if (!(in >> g.turn >> g.day >> g.untilDraw >> g.jackpot >> stage >> g.dice[0] >> g.dice[1] >> g.steps >>
          g.card >> g.target >> g.english >> g.muted >> speed))
        return {};
    if (speed < 0 || speed > (version < 3 ? 1 : int(Pace::Step))) return {};
    g.pace = version < 3 ? Pace::Relaxed : Pace(speed);
    if (g.turn < 0 || g.turn >= g.count() || g.day < 1 || g.day > 10000000 || g.untilDraw < 1 ||
        g.untilDraw > 7 || g.jackpot < basePot || g.jackpot > 100'000'000'000 || stage < 0 ||
        stage > (version < 3    ? int(Phase::Over)
                 : version == 3 ? int(Phase::Arrived)
                 : version < 6  ? int(Phase::Defense)
                                : int(Phase::Flying)))
        return {};
    g.phase = Phase(stage);
    if (version >= 2 && ((g.phase == Phase::Over) != (g.champion >= 0))) return {};
    if (g.dice != Dice{} && std::ranges::any_of(g.dice, [](int d) { return d < 1 || d > 6; })) return {};
    const bool moving = g.phase == Phase::Junction || (g.phase == Phase::Dock && g.steps > 0) ||
                        g.phase == Phase::Walking || g.phase == Phase::Rolling || g.phase == Phase::Rolled;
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

    if (version >= 4) {
        auto slots = g.layout;
        for (int& i : slots)
            if (!(in >> i)) return {};
        if (!g.setLayout(slots)) return {};
        if (!(in >> g.advanced >> g.skills >> g.offered >> g.usedItem >> g.zoned >> g.news >> g.guided >>
              g.decision >> g.serial))
            return {};
        for (auto& p : g.players)
            for (auto& n : p.bag)
                if (!(in >> n) || n < 0 || n > 99) return {};
        for (int i = 0; i < g.size(); ++i) {
            auto& d = g.deeds[i];
            int type;
            if (!(in >> g.barriers[i] >> type >> d.closed) || type < 0 || type >= int(developments.size()) ||
                (d.owner < 0 && (type || d.closed)) || g.barriers[i] < -1 || g.barriers[i] >= g.count())
                return {};
            d.use = Use(type);
        }
        for (auto& b : g.auction.bids)
            if (!(in >> b)) return {};
        auto& t = g.deal;
        if (!(in >> t.peer >> t.give >> t.want >> t.cash >> t.item)) return {};
        if (version >= 5 && (!(in >> g.countered >> g.difficulty) || g.difficulty < 0 || g.difficulty > 2))
            return {};
        if (version == 7) {
            int goal;
            if (!(in >> g.rules.flags >> goal) || goal < 0 || goal >= int(std::size(goals))) return {};
            g.rules.goal = Goal(goal);
            for (int i = 0; i < g.count(); ++i) {
                auto& s = g.rules.styles[i];
                if (!(in >> s.actor >> s.color >> std::quoted(s.nickname))) return {};
            }
            g.modern = true;
            if (!g.rules.valid(g.count())) return {};
            g.adaptTiles();
        }
        if (version >= 6) {
            RoutePlan plan;
            for (int& n : plan.exits)
                if (!(in >> n)) return {};
            for (int& n : plan.bends)
                if (!(in >> n)) return {};
            for (int j = 0; j < g.size(); ++j)
                if (!(in >> plan.hubFrom[j])) return {};
            auto& trip = g.journey;
            int vehicle;
            if (!(in >> plan.startCash >> plan.payday >> plan.reverse >> trip.next >> vehicle >> trip.used >>
                  trip.offered >> trip.tendered >> trip.tender) ||
                !plan.valid(g.size()) || vehicle < 0 || vehicle > int(Ride::Express))
                return {};
            trip.map = std::make_shared<TransportMap>(g.size(), plan);
            trip.ride = Ride(vehicle);
            for (int& n : trip.volume)
                if (!(in >> n) || n < 0 || n > 99) return {};
            for (auto& p : g.players)
                if (!(in >> p.boarding >> p.cargo.type >> p.cargo.goal >> p.cargo.remaining >> p.cargo.fresh))
                    return {};
            for (int j = 0; j < g.size(); ++j) {
                auto& l = trip.leases[j];
                if (!(in >> l.owner >> l.until >> l.paid)) return {};
            }
            if (!g.validFamily() || !g.validTraffic()) return {};
        }
        if (!g.validExpansion(publicState)) return {};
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
        if (!(in >> e.day >> e.player >> type >> e.index >> e.amount) || type < 0 ||
            type > int(version >= 7 ? Event::Rescued : Event::Extension) || e.day < 1 || e.day > g.day ||
            e.player < 0 || e.player >= g.count() || e.amount < -1'000'000'000'000 ||
            e.amount > 100'000'000'000'000'000)
            return {};
        e.type = Event(type);
        const int limit = e.type == Event::Card
                              ? int(deck.size())
                              : (e.type == Event::StockBuy || e.type == Event::StockSell ? stocks : g.size());
        if (e.index < 0 || e.index >= limit) return {};
        if ((e.type == Event::Countered || e.type == Event::Limit || e.type == Event::Proposed ||
             e.type == Event::Accepted || e.type == Event::Declined) &&
            e.index >= g.count())
            return {};
        if (e.type == Event::TransitNews && e.index > int(Bulletin::Fuel)) return {};
        if (e.type == Event::News && e.index >= int(std::size(headlines))) return {};
        if (e.type == Event::BoughtItem && e.index >= itemCount) return {};
        if (e.type == Event::Zoned && (e.amount < 0 || e.amount >= int(developments.size()))) return {};
    }
    if (!(in >> tag) || tag != "END" || in >> tag) return {};
    // Earlier saves logged the roll before animating it.
    if (version < 3 && g.phase == Phase::Rolling && g.log.back().type == Event::Roll && g.log.size() > 1)
        g.log.pop_back();
    if (version < 4) g.serial = g.log.size();
    return g;
}

bool Game::validExpansion(bool publicState) const {
    if (news < 0 || news >= int(std::size(headlines)) || (guided && (guided < 2 || guided > 12)) ||
        (guided &&
         (!usedItem || (phase != Phase::Ready && phase != Phase::Deal && phase != Phase::Trading &&
                        phase != Phase::Flying && !(phase == Phase::Auction && journey.tender >= 0)))) ||
        (!advanced && (skills || offered || usedItem || zoned || news || guided || phase >= Phase::Auction)))
        return false;
    if (phase == Phase::Deal) {
        if (!offered || !validDeal(deal)) return false;
    } else if (countered || deal.peer != -1 || deal.give != -1 || deal.want != -1 || deal.cash || deal.item)
        return false;
    if (phase == Phase::Defense) {
        const auto& d = deeds[position()];
        if (d.owner < 0 || d.owner == turn || !due() || current().bot ||
            (!current().shields && !current().stock(Item::Discount)))
            return false;
    }
    if (phase == Phase::Auction &&
        ((journey.tender < 0 && (!city(position()) || deeds[position()].owner != -1)) ||
         auction.answered() == maxPlayers))
        return false;
    for (int i = 0; i < maxPlayers; ++i) {
        const auto n = auction.bids[i];
        if (phase != Phase::Auction) {
            if (n != 0) return false;
            continue;
        }
        if (n == sealed && publicState) continue;
        if (i >= count()) {
            if (n) return false;
            continue;
        }
        const auto& p = players[i];
        if (n == pending) {
            if (p.bot || p.out || p.cash < reserve()) return false;
        } else if (n && (n < reserve() || n > p.cash || p.out || publicState))
            return false;
    }
    return true;
}
} // namespace rich
