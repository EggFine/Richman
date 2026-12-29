#include "Lan.hpp"
#include "Network/Decision.hpp"
#include "Core/Replay.hpp"
#include "Network/Channel.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <random>
#include <sstream>
#include <utility>

namespace rich {
bool applyOrder(Game& game, int seat, Order order) {
    if (seat < 0 || seat >= game.count() || game.players[seat].bot || game.players[seat].out) return false;
    if (order.type == Move::Bid || order.type == Move::Answer || order.type == Move::Counter ||
        order.type == Move::Defend) {
        if (order.decision != game.decision) return false;
        if (order.type == Move::Bid) return game.bid(seat, order.quantity);
        if (order.type == Move::Counter) return game.counter(seat, order.quantity);
        if (order.type == Move::Answer)
            return (order.index == 0 || order.index == 1) && game.respond(seat, order.index == 1);
        return game.defend(seat, order.index);
    }
    if (game.turn != seat) return false;
    const be::net::Decision choice{game.decision, game.turn, 0, 45};
    if (order.type >= Move::Route && !choice.accepts(seat, order.decision)) return false;
    switch (order.type) {
    case Move::Bid:
    case Move::Answer:
    case Move::Counter:
    case Move::Defend: return false;
    case Move::Route:
        return order.index >= 0 && order.index <= int(Ride::Express) && game.routeChoice(Ride(order.index));
    case Move::Freight: return game.loadCargo(order.index);
    case Move::Flight: return game.fly(order.index);
    case Move::License: return game.tender(order.index);
    case Move::Propose:
        return game.propose({order.index, order.numbers[0], order.numbers[1], order.quantity, order.numbers[2]});
    case Move::Shop: return game.shop(order.index);
    case Move::UseItem: return game.use(order.index, order.numbers[0]);
    case Move::Develop: return game.develop(order.index, order.numbers[0]);
    case Move::Roll: return game.roll();
    case Move::Buy: return game.choose(true);
    case Move::Pass: return game.choose(false);
    case Move::Flip: return game.flip();
    case Move::Unlock: return game.useKey();
    case Move::LeaveLotto: return game.closeLottery();
    case Move::Concede: return game.concede();
    case Move::Trade: return game.trade(order.index, order.quantity);
    case Move::Mortgage: return game.mortgage(order.index);
    case Move::Sell: return game.sell(order.index);
    case Move::Ticket: return game.buyTicket(order.numbers);
    }
    return false;
}

namespace {
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
constexpr size_t maxPayload = 512 * 1024 + 256;
constexpr auto hello = "RICHMAN/91";
std::string token() {
    std::random_device rd;
    std::string s;
    for (int i = 0; i < 4; ++i) s += std::to_string(rd()) + ".";
    return s;
}
bool validPin(const std::string& pin) {
    return pin.size() <= 8 && pin.find_first_not_of("0123456789") == std::string::npos;
}
struct Peer {
    std::unique_ptr<be::net::Channel> channel;
    bool joined{}, viewer{};
    int seat = -1;
    Clock::time_point pulse = Clock::now();
    uint64_t revision{};
    explicit Peer(std::unique_ptr<be::net::Channel> c) : channel(std::move(c)) {}
    void push(std::string_view data) { channel->send(data); }
    void reject() {
        push("F");
        channel->flush();
        channel->close();
    }
};
struct ReturnSeat {
    std::string ip, key;
    unsigned short port{};
};
} // namespace
std::string Lan::address() {
    return be::net::localAddress();
}

struct Lan::Impl {
    be::net::Channel listener{maxPayload};
    std::vector<std::unique_ptr<Peer>> peers;
    Status status = Status::Offline;
    Error error = Error::None;
    std::optional<Family> setup;
    bool host{}, sprint{}, advanced{}, skills{}, viewer{};
    int difficulty = 1;
    int seat{}, map{}, cap = 8, connected = 1, observers{};
    unsigned short port = gamePort;
    uint64_t revision{};
    std::string pin, previous;
    std::vector<int> layout;
    std::optional<RoutePlan> network;
    ReturnSeat cached;
    std::array<std::string, maxPlayers> keys;
    bool connectedAt(int i) const {
        return std::ranges::any_of(peers, [&](auto& p) { return p->joined && !p->viewer && p->seat == i; });
    }
    void identify(Peer& p) {
        std::ostringstream msg;
        msg << "L " << p.seat << ' ' << connected << ' ' << cap << ' ' << map << ' ' << sprint << ' ' << p.viewer
            << ' ' << observers << ' ' << (p.viewer ? "-" : keys[p.seat]);
        p.push(msg.str());
    }
    void lobby() {
        connected = 1;
        for (auto& p : peers)
            if (p->joined && !p->viewer) {
                p->seat = connected++;
                keys[p->seat] = token();
            }
        for (auto& p : peers)
            if (p->joined) identify(*p);
    }
    void broadcast(const Game& game) {
        const auto state = game.save(true);
        const auto patch = be::difference(previous, state);
        const auto old = revision++;
        for (auto& p : peers)
            if (p->joined) {
                const bool full =
                    p->revision != old || old == 0 || revision % 32 == 0 || patch.size() >= state.size();
                const auto header = std::string(full ? "S " : "D ") + std::to_string(revision) + " " +
                                    std::to_string(observers) + "\n";
                p->push(header + (full ? state : patch));
                p->channel->flush();
                p->revision = revision;
            }
        previous = state;
    }
    bool acceptPeer(Peer& p, std::istringstream& in, Game& game) {
        std::string version, code, secret;
        bool watch{};
        if (!(in >> version >> code >> secret >> watch) || version != hello) {
            p.reject();
            return false;
        }
        if (watch && observers < 8 && pin == code) {
            p.joined = p.viewer = true;
            p.seat = 0;
            ++observers;
        } else if (!watch && status == Status::Lobby && connected < cap && code == pin && secret == "-") {
            p.joined = true;
        } else if (!watch && status == Status::Playing && secret != "-") {
            for (int i = 1; i < cap; ++i)
                if (!keys[i].empty() && keys[i] == secret && game.players[i].bot && !connectedAt(i) &&
                    game.phase != Phase::Over) {
                    p.joined = true;
                    p.seat = i;
                    game.players[i].bot = false;
                    if (game.turn == i && game.phase == Phase::Trading) game.phase = Phase::Ready;
                    ++connected;
                    break;
                }
        }
        if (!p.joined) {
            p.reject();
            return false;
        }
        if (status == Status::Lobby) {
            lobby();
            return false;
        }
        identify(p);
        broadcast(game);
        return true;
    }
    bool receive(Peer& p, const std::string& message, Game& game) {
        std::istringstream in(message);
        if (host && !p.joined) return acceptPeer(p, in, game);
        if (message == "P") return false;
        char op;
        if (!(in >> op)) {
            p.channel->close();
            return false;
        }
        if (host) {
            uint64_t id;
            int type;
            Order o;
            auto& n = o.numbers;
            if (op != 'C' || !(in >> id >> type >> o.index >> o.quantity >> n[0] >> n[1] >> n[2] >> o.decision) ||
                type < 0 || type > int(Move::License)) {
                p.channel->close();
                return false;
            }
            if (status != Status::Playing || p.viewer) return false;
            o.type = Move(type);
            // Parallel bids address the auction, not the snapshot after a competing bid.
            if (id != revision && o.type != Move::Bid) return false;
            if (!applyOrder(game, p.seat, o)) return false;
            broadcast(game);
            return true;
        }
        if (op == 'L' && status != Status::Playing) {
            std::string secret;
            if (!(in >> seat >> connected >> cap >> map >> sprint >> viewer >> observers >> secret) ||
                connected < 1 || connected > cap || cap < 2 || cap > maxPlayers || seat < 0 || seat >= cap ||
                map < 0 || map >= int(std::size(maps)) || secret.size() > 64 ||
                (viewer ? seat != 0 : seat == 0)) {
                p.channel->close();
                return false;
            }
            cached.key = viewer ? "" : secret;
            status = Status::Lobby;
            p.joined = true;
            return false;
        }
        if ((op == 'S' || op == 'D') && p.joined) {
            uint64_t seq;
            if (!(in >> seq >> observers) || seq <= revision || observers < 0 || observers > 8 ||
                (op == 'D' && seq != revision + 1) || in.get() != '\n') {
                p.channel->close();
                return false;
            }
            const auto bytes = std::string_view(message).substr(message.find('\n') + 1);
            auto body = op == 'D' ? be::patched(previous, bytes, 512 * 1024)
                                  : std::optional<std::string>(std::string(bytes));
            auto state = body ? Game::load(*body, true) : std::nullopt;
            if (!state || state->count() != cap || state->map != map || state->race != sprint ||
                (!viewer && state->players[seat].bot)) {
                p.channel->close();
                return false;
            }
            previous = std::move(*body);
            revision = seq;
            connected = int(std::ranges::count(state->players, false, &Player::bot));
            state->english = game.english;
            state->muted = game.muted;
            game = std::move(*state);
            status = Status::Playing;
            return true;
        }
        if (op == 'F') error = Error::Full;
        p.channel->close();
        return false;
    }
};
Lan::Lan() : impl(std::make_unique<Impl>()) {}
Lan::~Lan() = default;
Lan::Status Lan::status() const {
    return impl->status;
}
Lan::Error Lan::error() const {
    return impl->error;
}
bool Lan::owner() const {
    return impl->host;
}
int Lan::seat() const {
    return impl->seat;
}
int Lan::connected() const {
    return impl->connected;
}
int Lan::capacity() const {
    return impl->cap;
}
int Lan::route() const {
    return impl->map;
}
bool Lan::race() const {
    return impl->sprint;
}
unsigned short Lan::port() const {
    return impl->port;
}
bool Lan::watching() const {
    return impl->viewer;
}
int Lan::viewers() const {
    return impl->observers;
}
bool Lan::canReturn() const {
    return !impl->cached.key.empty() && status() == Status::Offline;
}
void Lan::leave() {
    const auto saved =
        (impl->status == Status::Playing || impl->status == Status::Offline) && !impl->host && !impl->viewer
            ? impl->cached
            : ReturnSeat{};
    impl = std::make_unique<Impl>();
    impl->cached = saved;
}
bool Lan::host(int map, int capacity, bool sprint, unsigned short port, bool advanced, bool skills,
               std::string code, int difficulty) {
    leave();
    auto& l = *impl;
    if (capacity < 2 || capacity > maxPlayers || map < 0 || map >= int(std::size(maps)) || !validPin(code)) {
        l.error = Error::Invalid;
        return false;
    }
    if (!l.listener.listen(port, 12, !port)) {
        l.error = Error::Busy;
        return false;
    }
    l.port = l.listener.port();
    l.host = true;
    l.status = Status::Lobby;
    l.map = map;
    l.cap = capacity;
    l.sprint = sprint;
    l.difficulty = std::clamp(difficulty, 0, 2);
    l.advanced = advanced;
    l.setup.reset();
    l.skills = skills;
    l.pin = code.empty() ? "-" : code;
    return true;
}

bool Lan::join(const std::string& ip, unsigned short port, bool watch, std::string code) {
    const auto saved = impl->cached;
    const bool returning = !watch && saved.ip == ip && saved.port == port && !saved.key.empty() && code == "@";
    leave();
    auto& l = *impl;
    if (returning) {
        l.cached = saved;
        code.clear();
    } else
        l.cached = {};
    if (!port || !validPin(code)) {
        l.error = Error::Invalid;
        return false;
    }
    auto channel = std::make_unique<be::net::Channel>(maxPayload);
    if (!channel->connect(ip, port)) {
        l.error = Error::Failed;
        return false;
    }
    auto peer = std::make_unique<Peer>(std::move(channel));
    peer->push(std::string(hello) + " " + (code.empty() ? "-" : code) + " " + (returning ? saved.key : "-") +
               (watch ? " 1" : " 0"));
    l.cached.ip = ip;
    l.cached.port = port;
    l.port = port;
    l.viewer = watch;
    l.status = Status::Connecting;
    l.peers.push_back(std::move(peer));
    return true;
}
bool Lan::reconnect() {
    if (!canReturn()) return false;
    const auto saved = impl->cached;
    return join(saved.ip, saved.port, false, "@");
}

void Lan::configure(const Family& setup) {
    if (owner() && status() == Status::Lobby) impl->setup = setup;
}
void Lan::transport(RoutePlan plan) {
    if (owner() && status() == Status::Lobby) impl->network = plan;
}
void Lan::layout(const std::vector<int>& slots) {
    if (owner() && status() == Status::Lobby) impl->layout = slots;
}
bool Lan::start(Game& game, std::uint32_t seed) {
    auto& l = *impl;
    if (l.status != Status::Lobby || !l.host || l.connected < 2) return false;
    Game fresh(seed, l.map, l.cap, l.connected, l.sprint, l.advanced, l.skills);
    fresh.difficulty = l.difficulty;
    if (l.setup) {
        if (!fresh.configure(*l.setup, l.network.value_or(RoutePlan::standard(fresh.size())))) return false;
    } else if (l.network && !fresh.enableTraffic(*l.network))
        return false;
    if (!l.layout.empty() && !fresh.setLayout(l.layout)) return false;
    fresh.english = game.english;
    fresh.muted = game.muted;
    fresh.pace = game.pace;
    game = std::move(fresh);
    l.status = Status::Playing;
    l.broadcast(game);
    return true;
}

void Lan::publish(const Game& game) {
    if (impl->host && status() == Status::Playing) impl->broadcast(game);
}

bool Lan::sendOrder(Game& game, Order order) {
    if (status() == Status::Offline) return applyOrder(game, game.localSeat(), order);
    if (status() != Status::Playing || watching()) return false;
    if (owner()) return applyOrder(game, seat(), order);
    if (game.turn != seat() && order.type != Move::Bid && order.type != Move::Answer &&
        order.type != Move::Counter)
        return false;
    std::ostringstream msg;
    msg << "C " << impl->revision << ' ' << int(order.type) << ' ' << order.index << ' ' << order.quantity;
    for (int n : order.numbers) msg << ' ' << n;
    msg << ' ' << order.decision;
    impl->peers.front()->push(msg.str());
    impl->peers.front()->channel->flush();
    return false;
}

bool Lan::poll(Game& game) {
    auto& l = *impl;
    if (l.status == Status::Offline) return false;
    if (l.host)
        for (int i = 0; i < 8; ++i) {
            auto c = l.listener.accept();
            if (!c) break;
            auto p = std::make_unique<Peer>(std::move(c));
            if (l.peers.size() >= 20)
                p->reject();
            else
                l.peers.push_back(std::move(p));
        }
    bool changed = false;
    for (auto& p : l.peers) {
        auto& ch = *p->channel;
        if (p->joined && Clock::now() - p->pulse > 4s) {
            p->push("P");
            p->pulse = Clock::now();
        }
        ch.poll(l.host ? 256 : maxPayload, p->joined ? 22s : 6s);
        for (int n = 0; n < 32; ++n) {
            const auto data = ch.receive();
            if (!data) break;
            if (l.receive(*p, *data, game)) {
                changed = true;
                break;
            }
            if (ch.closed()) break;
        }
        ch.flush();
        if (!ch.closed()) continue;
        if (!l.host) {
            const Error why = l.error == Error::Full           ? Error::Full
                              : l.status == Status::Connecting ? Error::Failed
                                                               : Error::Lost;
            const bool lobbyDisconnect = l.status == Status::Lobby;
            const auto saved = l.cached;
            leave();
            impl->error = why;
            if (!saved.key.empty() && !lobbyDisconnect) impl->cached = saved;
            return false;
        }
        if (p->joined) {
            p->joined = false;
            if (p->viewer) --l.observers;
            if (l.status == Status::Playing) {
                if (!p->viewer) {
                    game.takeOver(p->seat);
                    --l.connected;
                }
                l.broadcast(game);
                changed = true;
            }
        }
    }
    if (std::erase_if(l.peers, [](const auto& p) { return p->channel->closed(); }) && l.status == Status::Lobby)
        l.lobby();
    return changed;
}
} // namespace rich
