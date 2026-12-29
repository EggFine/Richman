#include "Game.hpp"
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <sstream>
#include <numeric>

namespace rich {
RoutePlan RoutePlan::standard(int count) {
    RoutePlan plan;
    plan.exits.fill(count == 64 ? 9 : count / 4 - 2);
    return plan;
}
bool RoutePlan::valid(int count) const {
    if ((startCash != 10000 && startCash != 15000 && startCash != 20000) ||
        (payday != 1500 && payday != 2000 && payday != 2500))
        return false;
    if (count != 28 && count != 36 && count != 40 && count != 64) return false;
    const int side = count / 4;
    std::array<bool, maxSpaces> seen{};
    const auto fixed = [&](int index) { return index % side < 2 || (count == 64 && index % side >= 12); };
    for (int i = 0; i < count; ++i) {
        int id = hubFrom[i];
        if (id < 0 || id >= count || seen[id] || id / side != i / side || (i != id && (fixed(i) || fixed(id))))
            return false;
        seen[id] = true;
    }
    for (int i = 0; i < 4; ++i)
        if (exits[i] < (count == 64 ? 7 : 4) || exits[i] > (count == 64 ? 10 : count / 4 - 1) || bends[i] < -2 ||
            bends[i] > 2)
            return false;
    return true;
}
TransportMap::TransportMap(int count, const RoutePlan& blueprint) : roads(count), hubs(count), plan(blueprint) {
    if (!plan.valid(count)) throw std::invalid_argument("Invalid transport plan");
    const int side = count / 4;
    for (int i = 0; i < count; ++i) {
        const int district = i / side, start = side * district, local = i % side;
        int next = (i + 1) % count;
        if (count == 64) {
            if (local == 11) next = (start + 16) % count;
            if (local == 15) next = start + plan.exits[district];
        }
        roads.connect(i, next, 1, 1);
        if (local == 1) roads.connect(i, count == 64 ? start + 12 : start + plan.exits[district], 1, 2);
        const int stop = plan.hubFrom[i] % side;
        if (stop == 2 || (district % 2 == 0 && stop == 5)) {
            hubs[i] = Hub::Metro;
            platforms.push_back(i);
        } else if (stop == 3 && district != 2) {
            hubs[i] = Hub::Airport;
            airports.push_back(i);
        } else if (stop == (count == 64 ? 10 : side - 1)) {
            hubs[i] = Hub::Port;
            docks.push_back(i);
        } else if (stop == 4) {
            hubs[i] = Hub::Depot;
            depots.push_back(i);
        } else if (stop == (count == 64 ? 13 : 1))
            hubs[i] = Hub::Exchange;
    }
    if (!roads.connected(3)) throw std::invalid_argument("Disconnected street plan");
    for (int node : platforms) roads.connect(node, link(node, Ride::Metro), 1, 4);
    for (int node : docks) roads.connect(node, link(node, Ride::Boat), 1, 8);
    for (int a : airports)
        for (int b : airports)
            if (a != b) roads.connect(a, b, 1, 16);
}
int TransportMap::road(int node) const {
    return roads.edge(roads.outgoing(node).front()).to;
}
int TransportMap::branch(int node) const {
    for (int id : roads.outgoing(node))
        if (roads.edge(id).modes == 2) return roads.edge(id).to;
    return -1;
}
int TransportMap::link(int node, Ride ride) const {
    const auto& line = ride == Ride::Metro ? platforms : ride == Ride::Boat ? docks : airports;
    const auto it = std::ranges::find(line, node);
    if (it == line.end()) return -1;
    const int n = int(line.size());
    // Skip one station on the six-stop metro circuit; the two lines interleave.
    const int step = ride == Ride::Metro ? 2 : 1;
    return line[(int(it - line.begin()) + (plan.reverse ? -step : step) + n) % n];
}
int TransportMap::goal(int dock, int type) const {
    return depots[(region(dock) + 1 + (type == 3 ? 2 : type == 0 ? 0 : 1)) % 4];
}
std::string encodePlan(int route, std::span<const int> layout, const RoutePlan& plan) {
    std::ostringstream data;
    data << "RM9 " << route << ' ' << plan.reverse << ' ' << plan.startCash << ' ' << plan.payday << ' ';
    for (int n : plan.exits) data << n << ' ';
    for (int n : plan.bends) data << n << ' ';
    for (size_t i = 0; i < layout.size(); ++i) data << plan.hubFrom.at(i) << ' ';
    for (int n : layout) data << n << ' ';
    return data.str();
}
bool decodePlan(std::string_view code, int route, std::vector<int>& layout, RoutePlan& plan) {
    if (code.size() > 2048 || route < 0 || route >= int(std::size(maps))) return false;
    std::istringstream stream{std::string(code)};
    const int count = int(maps[route].size());
    RoutePlan candidate = RoutePlan::standard(count);
    if (code.starts_with("RM9 ")) {
        std::string tag;
        int id = -1;
        if (!(stream >> tag >> id >> candidate.reverse >> candidate.startCash >> candidate.payday) || id != route)
            return false;
        for (int& n : candidate.exits)
            if (!(stream >> n)) return false;
        for (int& n : candidate.bends)
            if (!(stream >> n)) return false;
        for (int i = 0; i < count; ++i)
            if (!(stream >> candidate.hubFrom[i])) return false;
    }
    if (!candidate.valid(count)) return false;
    std::vector<int> slots(count);
    for (auto& n : slots)
        if (!(stream >> n)) return false;
    std::string extra;
    if (stream >> extra || !Game(1, route).setLayout(slots)) return false;
    if (!TransportMap(count, candidate).roads.connected(3)) return false;
    layout = std::move(slots);
    plan = candidate;
    return true;
}
bool Game::enableTraffic(RoutePlan plan) {
    if (plan == RoutePlan{}) plan = RoutePlan::standard(size());
    if (!plan.valid(size()) || !advanced || phase != Phase::Ready || serial != 1 || turn != 0 || day != 1)
        return false;
    for (auto& p : players) p.cash = plan.startCash;
    journey.map = std::make_shared<TransportMap>(size(), plan);
    return true;
}
int Game::forward(int from, int n) const {
    if (!hasPlan()) return (from + n + size()) % size();
    if (modern && map == bayMap && !on(Module::Branches)) {
        // Visit every inner street in a single circuit when route choices are off.
        constexpr int order[]{0, 1, 2, 3, 4, 12, 13, 14, 15, 5, 6, 7, 8, 9, 10, 11};
        const int rank = int(std::ranges::find(order, from % 16) - order);
        const int k = (from / 16 * 16 + rank + n % 64 + 64) % 64;
        return k / 16 * 16 + order[k % 16];
    }
    if (n < 0) {
        const int side = size() / 4;
        for (; n < 0; ++n) {
            if (size() == 64 && from % side == 12)
                from = from / side * side + 1;
            else if (size() == 64 && from % side == 0)
                from = (from + size() - 5) % size();
            else
                from = (from + size() - 1) % size();
        }
        return from;
    }
    while (n-- > 0) from = journey.map->road(from);
    return from;
}
int Game::destination() const {
    if (phase == Phase::Flying || journey.ride == Ride::Boat) return nextSpace();
    if (steps <= 0) return position();
    const auto list = options();
    for (const auto& o : list)
        if (o.ride == journey.ride && o.next == nextSpace()) return o.landing;
    return forward(nextSpace(), steps - 1);
}
Bulletin Game::bulletin() const {
    if (!on(Module::Transport) || !on(Module::Economy)) return Bulletin::Clear;
    return Bulletin(((day - 1) / 3) % 7);
}
bool Game::works(int node) const {
    if (!traffic()) return false;
    return bulletin() == Bulletin::Works && journey.map->region(node) == (day - 1) % 4;
}
bool Game::sailing(int node) const {
    return hub(node) == Hub::Port && bulletin() != Bulletin::Storm &&
           (journey.map->region(node) % 2 == 0 || day % 2 != 0);
}
std::vector<Option> Game::options() const {
    std::vector<Option> choices;
    if (steps < 1) return choices;
    const auto add = [&](Ride type, int next, int cost) {
        if (next < 0 || (cost > current().cash && type != journey.ride)) return;
        Option opt{type, next, cost, next, -cost, {}};
        const int n = type == Ride::Boat ? 1 : steps;
        int node = next;
        for (int j = 0; j < n; ++j) {
            opt.path.push_back(node);
            if (!node && (j > 0 || type == Ride::Road || type == Ride::Branch))
                opt.known += (hasPlan() ? journey.map->plan.payday : salary) + (skill(2) ? 400 : 0);
            if (current().cargo.goal == node && current().cargo.type >= 0)
                opt.known += freight[current().cargo.type].reward + freight[current().cargo.type].bond;
            if (barriers[node] >= 0 && barriers[node] != turn) break;
            if (j + 1 < n) node = forward(node);
        }
        opt.landing = node;
        if (deeds[node].owner >= 0 && deeds[node].owner != turn)
            opt.known -= rent(node) * (skill(7) ? 8 : 10) / 10;
        if (tiles[node].kind == Kind::Savings)
            opt.known += std::clamp<Money>((current().cash + opt.known) / 10, 300, 2000);
        if (tiles[node].kind == Kind::Toll) opt.known -= 600;
        if (tiles[node].kind == Kind::Pool) opt.known += fund + 500;
        choices.push_back(std::move(opt));
    };
    const int node = position();
    add(Ride::Road, forward(node), 0);
    if (!traffic()) return choices;
    const auto& net = *journey.map;
    if (on(Module::Branches) && !works(node)) add(Ride::Branch, net.branch(node), 0);
    if (on(Module::Transport) && (!journey.used || journey.next >= 0)) {
        if (hub(node) == Hub::Metro) {
            add(Ride::Metro, net.link(node, Ride::Metro), 300);
            if (bulletin() == Bulletin::Line) {
                const auto j = std::ranges::find(net.platforms, node) - net.platforms.begin();
                add(Ride::Express, net.platforms[(j + 1) % net.platforms.size()], 300);
            }
        }
        if (sailing(node)) add(Ride::Boat, net.link(node, Ride::Boat), bulletin() == Bulletin::Fuel ? 300 : 200);
    }
    return choices;
}
void Game::roadOrStop() {
    journey.ride = Ride::Road;
    journey.next = -1;
    if (!steps) {
        phase = Phase::Arrived;
        return;
    }
    if (traffic() && options().size() > 1) {
        phase = Phase::Junction;
        ++decision;
    } else
        phase = Phase::Walking;
}
bool Game::routeChoice(Ride type) {
    if (phase != Phase::Junction) return false;
    for (const auto& option : options())
        if (option.ride == type) {
            if (option.cost > current().cash) return false;
            journey.ride = type;
            journey.next = option.next;
            if (type == Ride::Metro || type == Ride::Boat || type == Ride::Express) {
                players[turn].cash -= option.cost;
                journey.used = true;
                auto& trafficVolume = journey.volume[journey.map->region(option.next)];
                trafficVolume = std::min(99, trafficVolume + 1);
                commission(position(), option.cost * 2 / 5);
            }
            phase = Phase::Walking;
            record(Event::RouteChosen, option.next, option.cost);
            return true;
        }
    return false;
}
void Game::routeAI() {
    if (!difficulty) {
        routeChoice(Ride::Road);
        return;
    }
    Money best = std::numeric_limits<Money>::min();
    Ride choice = Ride::Road;
    for (const auto& option : options()) {
        const int node = option.landing;
        Money score = option.known;
        if (city(node) && deeds[node].owner < 0 && current().cash > priceToBuild(node) + option.cost)
            score += (district(node, turn) ? 1200 : 400);
        if (deeds[node].owner == turn && deeds[node].upgradable()) score += 550;
        if (tiles[node].kind == Kind::Arrest) score -= 1700;
        if (tiles[node].kind == Kind::Park) score -= 700;
        if (current().cargo.type >= 0) {
            auto path = journey.map->roads.shortest(node, current().cargo.goal, 3);
            if (path) score -= path->cost * (difficulty == 2 ? 117 : 72);
        }
        if (score > best) {
            choice = option.ride;
            best = score;
        }
    }
    routeChoice(choice);
}
int Game::fare(int to) const {
    const int gate = current().boarding;
    if (!on(Module::Transport) || gate < 0 || to < 0 || to >= size() || to == gate || hub(to) != Hub::Airport ||
        journey.used || current().prison || current().rest || bulletin() == Bulletin::Storm)
        return -1;
    const int cost = to == journey.map->link(gate, Ride::Flight) ? 1200 : 2500;
    return bulletin() == Bulletin::Fuel ? cost * 3 / 2 : cost;
}
bool Game::fly(int to) {
    const int cost = fare(to);
    if (phase != Phase::Ready || cost < 0 || current().cash < cost) return false;
    auto& p = players[turn];
    p.cash -= cost;
    commission(p.boarding, cost * 2 / 5);
    auto& growth = journey.volume[journey.map->region(to)];
    growth = std::min(growth + 2, 99);
    journey.used = true;
    journey.next = to;
    journey.ride = Ride::Flight;
    record(Event::Depart, to, cost);
    phase = Phase::Flying;
    return true;
}
bool Game::dispatchAI() {
    if (!traffic() || journey.used || !difficulty || current().boarding < 0) return false;
    int to = -1;
    Money best = 0;
    for (int airport : journey.map->airports) {
        const int cost = fare(airport);
        if (cost < 0 || current().cash < cost + 2500) continue;
        Money score = riskReserve(turn) - cost - 1500;
        if (current().cargo.type >= 0) {
            const auto path = journey.map->roads.shortest(airport, current().cargo.goal, 3);
            if (path && path->cost <= 6) score += freight[current().cargo.type].reward;
        }
        if (score > best) {
            best = score;
            to = airport;
        }
    }
    return to >= 0 && fly(to);
}
void Game::passHub() {
    if (!on(Module::Transport)) return;
    auto& p = players[turn];
    const int node = position();
    const auto& net = *journey.map;
    auto& volume = journey.volume[net.region(node)];
    if (node == p.cargo.goal) {
        const auto& order = freight[p.cargo.type];
        p.cash += order.reward + order.bond;
        record(Event::Delivered, node, order.reward);
        commission(node, order.reward / 5);
        p.cargo = {};
        volume = std::min(volume + 3, 99);
    }
    if (hub(node) == Hub::Exchange) commission(node, 80 + 15 * activity(net.region(node)));
    if (on(Module::Transport) && hub(node) == Hub::Airport) {
        p.boarding = node;
        record(Event::TicketIssued, node);
    }
    if (on(Module::Freight) && hub(node) == Hub::Port && !journey.offered && p.cargo.type < 0 && p.cash >= 200) {
        phase = Phase::Dock;
        journey.offered = true;
        ++decision;
    }
}
bool Game::loadCargo(int kind) {
    if (!on(Module::Freight) || phase != Phase::Dock || kind < -1 || kind >= int(std::size(freight)))
        return false;
    if (kind >= 0) {
        auto& p = players[turn];
        const auto& delivery = freight[kind];
        if (p.cargo.type != -1 || p.cash < delivery.bond) return false;
        p.cash -= delivery.bond;
        p.cargo = {kind, journey.map->goal(position(), kind), delivery.turns, true};
        record(Event::Loaded, p.cargo.goal, delivery.bond);
    }
    roadOrStop();
    return true;
}
void Game::settleTrip() {
    auto& cargo = players[turn].cargo;
    if (cargo.type >= 0) {
        if (cargo.fresh)
            cargo.fresh = false;
        else if (--cargo.remaining <= 0) {
            record(Event::Expired, cargo.goal, freight[cargo.type].bond);
            cargo = {};
        }
    }
    journey.offered = journey.used = journey.tendered = false;
    journey.next = -1;
    journey.ride = Ride::Road;
}
bool Game::timed() const {
    return phase == Phase::Junction || phase == Phase::Dock || phase == Phase::Auction || phase == Phase::Deal ||
           phase == Phase::Defense;
}
Money Game::quote(int id) const {
    if (id < 0 || id >= size()) return 0;
    switch (hub(id)) {
    case Hub::Metro: return 400;
    case Hub::Airport: return 650;
    case Hub::Port:
    case Hub::Depot: return 350;
    case Hub::Exchange: return 500;
    default: return 0;
    }
}
bool Game::eligible(int id) const {
    if (!on(Module::Licences) || phase != Phase::Ready || journey.tendered || current().bot || current().out ||
        !quote(id) || current().cash < quote(id) || journey.leases[id].owner >= 0)
        return false;
    return std::ranges::count(journey.leases, turn, &Lease::owner) < 2;
}
Money Game::auctionPrice() const {
    return journey.tender < 0 ? tiles[position()].price : quote(journey.tender) * 2;
}
bool Game::tender(int id) {
    if (!eligible(id)) return false;
    journey.tendered = true;
    journey.tender = id;
    beginAuction();
    return true;
}
void Game::commission(int id, Money amount) {
    auto& l = journey.leases[id];
    if (l.owner < 0 || amount <= 0) return;
    amount = std::min(amount, quote(id) * 4 - l.paid);
    if (amount <= 0) return;
    l.paid += amount;
    players[l.owner].cash += amount;
    record(Event::Commission, id, amount);
    log.back().player = l.owner;
}
int Game::activity(int region) const {
    return on(Module::Districts) ? std::min(journey.volume[region] / 4, 3) : 0;
}
void Game::trafficDay(Bulletin closing) {
    if (!hasPlan()) return;
    if (on(Module::Transport) && on(Module::Economy) && (day - 1) % 3 == 0) {
        record(Event::TransitNews, int(bulletin()));
        if (bulletin() == Bulletin::Storm)
            for (auto& p : players)
                if (p.cargo.type >= 0) {
                    ++p.cargo.remaining;
                    record(Event::Extension, p.cargo.goal);
                    log.back().player = int(&p - players.data());
                }
    }
    // Local factories supply commercial districts; deliveries raise their capacity.
    if (on(Module::Districts))
        for (int region = 0; region < 4; ++region) {
            const int start = region * size() / 4;
            int factories = 0, shops = 0;
            for (int j = start; j < start + size() / 4; ++j) {
                const auto& d = deeds[j];
                if (d.owner < 0 || d.mortgaged || d.closed) continue;
                factories += d.use == Use::Factory;
                shops += d.use == Use::Hotel || d.use == Use::Shop;
            }
            if (factories && shops) {
                auto& total = journey.volume[region];
                total = std::min(total + 1, 99);
                for (int j = start; j < start + size() / 4; ++j) {
                    const auto& d = deeds[j];
                    if (d.owner < 0 || d.mortgaged || d.closed || d.use != Use::Factory) continue;
                    const Money profit = 50 * std::min(shops, 3) + 25 * activity(region);
                    players[d.owner].cash += profit;
                    record(Event::Income, j, profit);
                    log.back().player = d.owner;
                }
                commission(journey.map->depots[region], 50);
            }
        }
    for (int i = 0; i < size(); ++i) {
        auto& l = journey.leases[i];
        if (l.owner < 0) continue;
        // Settle the completed day before retiring a seven-day concession.
        int fee = 25 + 10 * activity(journey.map->region(i));
        if (hub(i) == Hub::Airport && closing == Bulletin::Holiday) fee *= 4;
        commission(i, fee);
        if (l.until <= day) l = {};
    }
}
bool Game::validTraffic() const {
    if (!advanced || !hasPlan()) return false;
    const auto& trip = journey;
    const auto at = [&](int i, Hub h) { return i >= 0 && i < size() && hub(i) == h; };
    for (int i = 0; i < count(); ++i) {
        const auto& p = players[i];
        if (p.boarding != -1 && !at(p.boarding, Hub::Airport)) return false;
        const auto& c = p.cargo;
        if (c.type < -1 || c.type >= 4) return false;
        if (c.type >= 0) {
            if (!at(c.goal, Hub::Depot) || c.remaining < 1 || c.remaining > freight[c.type].turns + 1 || p.out ||
                (c.fresh && i != turn))
                return false;
        } else if (c.goal != -1 || c.remaining || c.fresh)
            return false;
        if (std::ranges::count(trip.leases, i, &Lease::owner) > 2) return false;
    }
    for (int j = 0; j < size(); ++j) {
        const auto& l = trip.leases[j];
        if (l.owner == -1) {
            if (l.paid || l.until) return false;
            continue;
        }
        if (l.owner < 0 || l.owner >= count() || players[l.owner].out || !quote(j) || l.until <= day ||
            l.until > day + 7 || l.paid < 0 || l.paid > 4 * quote(j))
            return false;
    }
    if (trip.tender != -1 &&
        (phase != Phase::Auction || !trip.tendered || !quote(trip.tender) || trip.leases[trip.tender].owner >= 0))
        return false;
    if (phase == Phase::Flying)
        return trip.used && trip.ride == Ride::Flight && current().boarding >= 0 && at(trip.next, Hub::Airport) &&
               trip.next != current().boarding && dice == Dice{};
    if (phase == Phase::Junction && (trip.next != -1 || options().size() < 2)) return false;
    if (phase == Phase::Dock &&
        (trip.next != -1 || !trip.offered || current().cargo.type >= 0 || hub(position()) != Hub::Port))
        return false;
    if (trip.next == -1) return trip.ride == Ride::Road;
    if (phase != Phase::Walking || trip.next < 0 || trip.next >= size()) return false;
    if (trip.ride != Ride::Road && trip.ride != Ride::Branch && !trip.used) return false;
    return std::ranges::any_of(options(),
                               [&](const Option& o) { return o.next == trip.next && o.ride == trip.ride; });
}
} // namespace rich
