#pragma once
#include "Game.hpp"
#include <memory>
#include <string>

namespace rich {
enum class Move {
    Roll,
    Buy,
    Pass,
    Flip,
    Unlock,
    LeaveLotto,
    Concede,
    Trade,
    Mortgage,
    Sell,
    Ticket,
    Bid,
    Propose,
    Answer,
    Defend,
    Shop,
    UseItem,
    Develop,
    Counter,
    Route,
    Freight,
    Flight,
    License
};
struct Order {
    Move type{};
    int index{};
    Money quantity{};
    Ticket numbers{};
    uint64_t decision{};
};
bool applyOrder(Game&, int seat, Order);
inline constexpr unsigned short gamePort = 28463;

class Lan {
  public:
    enum class Status { Offline, Connecting, Lobby, Playing };
    enum class Error { None, Invalid, Busy, Failed, Lost, Full };
    Lan();
    ~Lan();
    bool host(int map, int capacity, bool race, unsigned short port = gamePort, bool advanced = false,
              bool skills = false, std::string pin = {}, int difficulty = 1);
    bool join(const std::string& ip, unsigned short port = gamePort, bool watch = false, std::string pin = {});
    bool watching() const;
    bool reconnect();
    bool canReturn() const;
    int viewers() const;
    bool start(Game&, std::uint32_t seed);
    void leave();
    void transport(RoutePlan);
    void configure(const Family&);
    void layout(const std::vector<int>&);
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
