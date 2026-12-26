#include "Lan.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstring>
#include <sstream>
#include <utility>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/tcp.h>
#include <ifaddrs.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace rich {
bool applyOrder(Game& game, int seat, Order order) {
    if (game.turn != seat || game.current().bot || game.current().out) return false;
    switch (order.type) {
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
#ifdef _WIN32
using Socket = SOCKET;
using Length = int;
constexpr Socket invalid = INVALID_SOCKET;
struct Network {
    WSADATA data{};
    bool ready = WSAStartup(MAKEWORD(2, 2), &data) == 0;
    ~Network() {
        if (ready) WSACleanup();
    }
};
bool blocked() {
    return WSAGetLastError() == WSAEWOULDBLOCK;
}
void closeSocket(Socket s) {
    closesocket(s);
}
bool asyncSocket(Socket s) {
    u_long one = 1;
    return !ioctlsocket(s, FIONBIO, &one);
}
constexpr int flags = 0;
#else
using Socket = int;
using Length = socklen_t;
constexpr Socket invalid = -1;
struct Network {
    bool ready = true;
};
bool blocked() {
    return errno == EWOULDBLOCK || errno == EAGAIN || errno == EINPROGRESS || errno == EINTR;
}
void closeSocket(Socket s) {
    close(s);
}
bool asyncSocket(Socket s) {
    return fcntl(s, F_SETFL, O_NONBLOCK) != -1;
}
constexpr int flags = MSG_NOSIGNAL;
#endif
constexpr size_t maxPayload = 512 * 1024 + 128;
constexpr auto hello = "RICHMAN/8";
struct Peer {
    Socket fd = invalid;
    std::string input, output;
    bool joined{}, connecting{}, dead{};
    int seat = -1;
    Clock::time_point last = Clock::now(), pulse = last;
    ~Peer() {
        if (fd != invalid) closeSocket(fd);
    }
    bool setup(Socket s) {
        fd = s;
        if (s == invalid || !asyncSocket(s)) return false;
        const int on = 1;
        setsockopt(s, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&on), sizeof(on));
        return true;
    }
    void push(std::string_view data) {
        if (data.size() > maxPayload || output.size() + data.size() > maxPayload * 3) {
            dead = true;
            return;
        }
        const uint32_t n = htonl(uint32_t(data.size()));
        output.append(reinterpret_cast<const char*>(&n), 4);
        output.append(data);
    }
    void flush() {
        if (connecting || output.empty() || dead) return;
        const int n = int(::send(fd, output.data(), int(output.size()), flags));
        if (n > 0)
            output.erase(0, n);
        else if (!n || !blocked())
            dead = true;
    }
    void pump(bool server) {
        const auto now = Clock::now();
        if (now - last > (joined ? 22s : 6s)) {
            dead = true;
            return;
        }
        if (connecting) {
            fd_set good, bad;
            FD_ZERO(&good);
            FD_ZERO(&bad);
            FD_SET(fd, &good);
            FD_SET(fd, &bad);
            timeval tv{};
            if (select(int(fd + 1), nullptr, &good, &bad, &tv) <= 0) return;
            int code = 0;
            Length len = sizeof(code);
            if (FD_ISSET(fd, &bad) ||
                getsockopt(fd, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&code), &len) || code) {
                dead = true;
                return;
            }
            connecting = false;
        }
        if (joined && now - pulse > 4s) {
            pulse = now;
            push("P");
        }
        flush();
        char bytes[16384];
        for (int k = 0; k < 12; ++k) {
            const int n = int(recv(fd, bytes, sizeof(bytes), 0));
            if (n <= 0) {
                if (!n || !blocked()) dead = true;
                break;
            }
            input.append(bytes, n);
            if (input.size() > (server ? 8192 : maxPayload * 3)) {
                dead = true;
                break;
            }
        }
    }
    std::optional<std::string> pop(bool server) {
        if (input.size() < 4) return {};
        uint32_t net;
        std::memcpy(&net, input.data(), 4);
        const size_t length = ntohl(net);
        if (!length || length > (server ? 128 : maxPayload)) {
            dead = true;
            return {};
        }
        if (input.size() < 4 + length) return {};
        auto msg = input.substr(4, length);
        input.erase(0, length + 4);
        last = Clock::now();
        return msg;
    }
};
std::string ipText(sockaddr* address) {
    if (!address || address->sa_family != AF_INET) return {};
    auto* ip = reinterpret_cast<sockaddr_in*>(address);
    uint32_t a = ntohl(ip->sin_addr.s_addr);
    if (a >> 24 != 10 && a >> 20 != 0xac1 && a >> 16 != 0xc0a8) return {};
    char buffer[INET_ADDRSTRLEN]{};
    if (!inet_ntop(AF_INET, &ip->sin_addr, buffer, sizeof(buffer))) return {};
    return buffer;
}
} // namespace

std::string Lan::address() {
    std::string found;
    auto accept = [&](sockaddr* addr) {
        const auto ip = ipText(addr);
        if (!ip.empty() && (found.empty() || ip.starts_with("192.168."))) found = ip;
    };
#ifdef _WIN32
    ULONG size = 16384;
    std::vector<unsigned char> storage(size);
    for (int attempt = 0; attempt < 3; ++attempt) {
        auto* first = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(storage.data());
        const auto err = GetAdaptersAddresses(AF_INET, GAA_FLAG_INCLUDE_GATEWAYS, nullptr, first, &size);
        if (err == ERROR_BUFFER_OVERFLOW) {
            storage.resize(size);
            continue;
        }
        if (!err)
            for (auto* a = first; a; a = a->Next)
                if (a->OperStatus == IfOperStatusUp && a->FirstGatewayAddress)
                    for (auto* u = a->FirstUnicastAddress; u; u = u->Next) accept(u->Address.lpSockaddr);
        break;
    }
#else
    ifaddrs* addresses = nullptr;
    if (!getifaddrs(&addresses)) {
        for (auto* a = addresses; a; a = a->ifa_next) accept(a->ifa_addr);
        freeifaddrs(addresses);
    }
#endif
    return found;
}

struct Lan::Impl {
    Network network;
    Peer listener;
    std::vector<std::unique_ptr<Peer>> peers;
    Status status = Status::Offline;
    Error error = Error::None;
    bool host{}, sprint{};
    int seat{}, map{}, cap = 8, connected = 1;
    unsigned short port = gamePort;
    uint64_t revision{};
    void lobby() {
        connected = 1;
        for (auto& p : peers)
            if (p->joined) p->seat = connected++;
        for (auto& p : peers)
            if (p->joined) {
                std::ostringstream msg;
                msg << "L " << p->seat << ' ' << connected << ' ' << cap << ' ' << map << ' ' << sprint;
                p->push(msg.str());
            }
    }
    void broadcast(const Game& game) {
        const auto data = "S " + std::to_string(++revision) + "\n" + game.save(true);
        for (auto& p : peers)
            if (p->joined) {
                p->push(data);
                p->flush();
            }
    }
    bool receive(Peer& p, const std::string& data, Game& game) {
        if (!p.joined && host) {
            if (data != hello || status != Status::Lobby || connected >= cap) {
                p.dead = true;
                return false;
            }
            p.joined = true;
            lobby();
            return false;
        }
        if (data == "P") return false;
        std::istringstream in(data);
        char op;
        if (!(in >> op)) {
            p.dead = true;
            return false;
        }
        if (host) {
            uint64_t id;
            int type;
            Order order;
            auto& n = order.numbers;
            if (op != 'C' || !(in >> id >> type >> order.index >> order.quantity >> n[0] >> n[1] >> n[2]) ||
                type < 0 || type > int(Move::Ticket)) {
                p.dead = true;
                return false;
            }
            if (status != Status::Playing || revision != id) return false;
            order.type = Move(type);
            if (!applyOrder(game, p.seat, order)) return false;
            broadcast(game);
            return true;
        }
        if (op == 'L' && status != Status::Playing) {
            if (!(in >> seat >> connected >> cap >> map >> sprint) || connected < 2 || connected > cap ||
                cap > maxPlayers || seat < 1 || seat >= connected || map < 0 || map >= int(std::size(maps))) {
                p.dead = true;
                return false;
            }
            status = Status::Lobby;
            p.joined = true;
        } else if (op == 'S' && p.joined) {
            uint64_t seq;
            if (!(in >> seq) || seq <= revision || in.get() != '\n') {
                p.dead = true;
                return false;
            }
            auto state = Game::load(std::string_view(data).substr(data.find('\n') + 1));
            if (!state || state->count() != cap || state->map != map || state->race != sprint ||
                state->players[seat].bot) {
                p.dead = true;
                return false;
            }
            revision = seq;
            connected = int(std::ranges::count(state->players, false, &Player::bot));
            state->english = game.english;
            state->muted = game.muted;
            game = std::move(*state);
            status = Status::Playing;
            return true;
        } else {
            if (op == 'F') error = Error::Full;
            p.dead = true;
        }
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
void Lan::leave() {
    impl = std::make_unique<Impl>();
}

bool Lan::host(int map, int capacity, bool sprint, unsigned short port) {
    leave();
    auto& l = *impl;
    if (capacity < 2 || capacity > maxPlayers || map < 0 || map >= int(std::size(maps))) {
        l.error = Error::Invalid;
        return false;
    }
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(port ? INADDR_ANY : INADDR_LOOPBACK);
    Length len = sizeof(addr);
    if (!l.network.ready || !l.listener.setup(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)) ||
        bind(l.listener.fd, reinterpret_cast<sockaddr*>(&addr), len) || listen(l.listener.fd, 12) ||
        getsockname(l.listener.fd, reinterpret_cast<sockaddr*>(&addr), &len)) {
        l.error = Error::Busy;
        return false;
    }
    l.status = Status::Lobby;
    l.port = ntohs(addr.sin_port);
    l.map = map;
    l.sprint = sprint;
    l.cap = capacity;
    l.host = true;
    return true;
}

bool Lan::join(const std::string& ip, unsigned short port) {
    leave();
    auto& l = *impl;
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1 || !port) {
        l.error = Error::Invalid;
        return false;
    }
    auto peer = std::make_unique<Peer>();
    if (!l.network.ready || !peer->setup(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP))) {
        l.error = Error::Failed;
        return false;
    }
    if (connect(peer->fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        if (!blocked()) {
            l.error = Error::Failed;
            return false;
        }
        peer->connecting = true;
    }
    peer->push(hello);
    l.status = Status::Connecting;
    l.port = port;
    l.peers.push_back(std::move(peer));
    return true;
}

bool Lan::start(Game& game, std::uint32_t seed) {
    auto& l = *impl;
    if (l.status != Status::Lobby || !l.host || l.connected < 2) return false;
    Game fresh(seed, l.map, l.cap, l.connected, l.sprint);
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

bool Lan::sendOrder(Game& game, Order o) {
    if (status() == Status::Offline) return applyOrder(game, 0, o);
    if (status() != Status::Playing || game.turn != seat()) return false;
    if (owner()) return applyOrder(game, seat(), o);
    std::ostringstream msg;
    msg << "C " << impl->revision << ' ' << int(o.type) << ' ' << o.index << ' ' << o.quantity;
    for (int n : o.numbers) msg << ' ' << n;
    impl->peers.front()->push(msg.str());
    impl->peers.front()->flush();
    return false; // Only the authoritative snapshot changes the local game.
}

bool Lan::poll(Game& game) {
    auto& l = *impl;
    if (l.status == Status::Offline) return false;
    if (l.host) {
        for (int i = 0; i < 8; ++i) {
            auto fd = accept(l.listener.fd, nullptr, nullptr);
            if (fd == invalid) break;
            auto p = std::make_unique<Peer>();
            if (!p->setup(fd)) continue;
            if (l.status != Status::Lobby || int(l.peers.size()) >= l.cap - 1) {
                p->push("F");
                p->flush();
            } else
                l.peers.push_back(std::move(p));
        }
    }
    bool changed = false;
    for (auto& p : l.peers) {
        p->pump(l.host);
        for (int n = 0; n < 32; ++n) {
            const auto data = p->pop(l.host);
            if (!data) break;
            if (l.receive(*p, *data, game)) {
                changed = true;
                break;
            }
            if (p->dead) break;
        }
        p->flush();
        if (!p->dead) continue;
        if (!l.host) {
            const Error why = l.error == Error::Full           ? Error::Full
                              : l.status == Status::Connecting ? Error::Failed
                                                               : Error::Lost;
            leave();
            impl->error = why;
            return false;
        }
        if (p->joined && l.status == Status::Playing) {
            game.takeOver(p->seat);
            --l.connected;
            changed = true;
            l.broadcast(game);
        }
    }
    if (std::erase_if(l.peers, [](auto& p) { return p->dead; }) && l.status == Status::Lobby) l.lobby();
    return changed;
}
} // namespace rich
