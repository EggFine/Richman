#pragma once
#include "Game.hpp"
#include <memory>
#include <string>

namespace rich {
enum class Move { Roll, Buy, Pass, Flip, Unlock, LeaveLotto, Concede, Trade, Mortgage, Sell, Ticket };
struct Order {
    Move type{};
    int index{};
    Money quantity{};
    Ticket numbers{};
};
bool applyOrder(Game&, int seat, Order);
inline constexpr unsigned short gamePort = 28463;

class Lan {
  public:
    enum class Status { Offline, Connecting, Lobby, Playing };
    enum class Error { None, Invalid, Busy, Failed, Lost, Full };
    Lan();
    ~Lan();
    bool host(int map, int capacity, bool race, unsigned short port = gamePort);
    bool join(const std::string& ip, unsigned short port = gamePort);
    bool start(Game&, std::uint32_t seed);
    void leave();
    bool poll(Game&); // True for an accepted command, a new snapshot or a change in player control.
    bool sendOrder(Game&, Order);
    void publish(const Game&);
    Status status() const;
    Error error() const;
    bool owner() const;
    int seat() const;
    int connected() const;
    int capacity() const;
    int route() const;
    bool race() const;
    unsigned short port() const;
    static std::string address();

  private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
} // namespace rich
