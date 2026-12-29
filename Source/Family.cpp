#include "Game.hpp"
#include <algorithm>

namespace rich {
bool validNickname(std::string_view name) {
    if (name.size() > 24) return false;
    int count = 0;
    for (size_t i = 0; i < name.size();) {
        const unsigned a = static_cast<unsigned char>(name[i++]);
        if (++count > 8) return false;
        if (a >= 32 && a <= 126) continue;
        if (a < 0xe4 || a > 0xe9 || i + 2 > name.size()) return false;
        const unsigned b = static_cast<unsigned char>(name[i++]), c = static_cast<unsigned char>(name[i++]);
        if ((b & 192) != 128 || (c & 192) != 128 || (a == 0xe4 && b < 0xb8) ||
            (a == 0xe9 && b == 0xbf && c >= 0xb0))
            return false;
    }
    return true;
}
bool Family::valid(int count) const {
    if (count < 2 || count > maxPlayers || !modules.valid(flags) || int(goal) < 0 ||
        int(goal) >= int(std::size(goals)))
        return false;
    bool actorsUsed[maxPlayers]{}, colorsUsed[maxPlayers]{};
    for (int i = 0; i < count; ++i) {
        const auto& [a, c, n] = styles[i];
        if (a < 0 || a >= maxPlayers || c < 0 || c >= maxPlayers || actorsUsed[a] || colorsUsed[c] ||
            !validNickname(n))
            return false;
        actorsUsed[a] = colorsUsed[c] = true;
    }
    return true;
}
bool Game::on(Module m) const {
    if (modern) return rules.has(m);
    switch (m) {
    case Module::Stocks:
    case Module::Lottery: return true;
    case Module::Abilities: return skills;
    case Module::Transport:
    case Module::Branches:
    case Module::Freight:
    case Module::Licences:
    case Module::Districts: return traffic();
    default: return advanced;
    }
}
bool Game::configure(const Family& setup, RoutePlan plan) {
    if (day != 1 || turn != 0 || serial != 1 || phase != Phase::Ready || !setup.valid(count())) return false;
    if (plan == RoutePlan{}) plan = RoutePlan::standard(size());
    if (!plan.valid(size())) return false;
    rules = setup;
    modern = advanced = true;
    skills = rules.has(Module::Abilities);
    race = rules.goal != Goal::Classic;
    adaptTiles();
    return enableTraffic(plan);
}
void Game::adaptTiles() {
    if (!modern) return;
    for (int i = 0; i < size(); ++i) {
        auto& t = tiles[i];
        t = maps[map][layout[i]];
        if ((t.kind == Kind::Lotto && !on(Module::Lottery)) || (t.kind == Kind::Shield && !on(Module::Items)) ||
            (t.kind == Kind::Ferry && !on(Module::Transport)))
            t = board[10];
    }
}
int Game::limit() const {
    if (modern && (rules.goal == Goal::Short || assisted())) return 15;
    return race && (!modern || rules.goal == Goal::Season) ? seasonDays : 0;
}
bool Game::hotSeat() const {
    return modern && std::ranges::count(players, false, &Player::bot) > 1;
}
int Game::localSeat() const {
    if (!hotSeat()) return 0;
    if (phase == Phase::Auction)
        for (int k = 0; k < count(); ++k) {
            const int i = (turn + k) % count();
            if (canBid(i)) return i;
        }
    if (phase == Phase::Deal && !players[responding()].bot) return responding();
    if (!current().bot) return turn;
    for (int k = 1; k < count(); ++k) {
        const int i = (turn + k) % count();
        if (!players[i].out && !players[i].bot) return i;
    }
    return 0;
}
// Use short sets of two or three plots within each side, independent of ownership.
int Game::setId(int node) const {
    if (!city(node)) return -1;
    int first = node / (size() / 4) * (size() / 4), rank = 0, total = 0;
    for (int i = first; i < first + size() / 4; ++i)
        if (city(i)) {
            ++total;
            if (i < node) ++rank;
        }
    return first + std::min(rank / 2, std::max(0, total / 2 - 1));
}
int Game::groupSize(int node) const {
    int id = setId(node), n = 0;
    if (id >= 0)
        for (int i = 0; i < size(); ++i)
            if (setId(i) == id) ++n;
    return n;
}
int Game::missing(int node, int owner) const {
    const auto id = setId(node);
    int n = 0;
    if (id >= 0)
        for (int i = 0; i < size(); ++i)
            if (i != node && setId(i) == id && (deeds[i].owner != owner || deeds[i].mortgaged || deeds[i].closed))
                ++n;
    return n;
}
bool Game::validFamily() const {
    if (!modern) return true;
    if (!rules.valid(count()) || !advanced || skills != on(Module::Abilities) ||
        race != (rules.goal != Goal::Classic))
        return false;
    if ((!on(Module::Items) && (usedItem || guided || phase == Phase::Defense)) ||
        (!on(Module::Trading) && (offered || phase == Phase::Deal)) || (!on(Module::Development) && zoned) ||
        (!on(Module::Economy) && news) ||
        (!on(Module::Auctions) && phase == Phase::Auction && journey.tender < 0) ||
        (!on(Module::Lottery) && phase == Phase::Lottery) || (!on(Module::Transport) && phase == Phase::Flying) ||
        (!on(Module::Freight) && (phase == Phase::Dock || journey.offered)) ||
        (!on(Module::Licences) && (journey.tendered || journey.tender != -1)))
        return false;
    for (const auto& p : players) {
        if (!on(Module::Transport) && p.boarding != -1) return false;
        if (!on(Module::Freight) && p.cargo.type != -1) return false;
        if (!on(Module::Lottery) && !p.tickets.empty()) return false;
        if (!on(Module::Stocks) && std::ranges::any_of(p.shares, [](Money v) { return v != 0; })) return false;
        if (!on(Module::Items) && (p.shields || std::ranges::any_of(p.bag, [](int n) { return n != 0; })))
            return false;
    }
    for (int i = 0; i < size(); ++i) {
        if (!on(Module::Licences) && journey.leases[i].owner >= 0) return false;
        if (!on(Module::Items) && (barriers[i] != -1 || deeds[i].closed)) return false;
        if (!on(Module::Development) && deeds[i].use != Use::Home) return false;
    }
    return true;
}
} // namespace rich
