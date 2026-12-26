#pragma once

#include "Catalog.hpp"
#include <deque>
#include <optional>
#include <random>
#include <string>
#include <vector>

namespace rich {
using Ticket = std::array<int, 3>;
using Dice = std::array<int, 2>;
bool validTicket(Ticket ticket);
int matches(Ticket ticket, Ticket draw);

struct Player {
    bool bot{}, out{};
    int shields{};
    Money cash = 15000;
    int space{}, prison{}, rest{}, keys{};
    std::array<Money, stocks> shares{};
    std::vector<Ticket> tickets;
};
struct Deed {
    int owner = -1;
    int level{};
    bool mortgaged{};
    bool upgradable() const { return owner != -1 && !mortgaged && level < maxLevel; }
};
struct Quote {
    std::deque<int> history;
    int price() const { return history.back(); }
};
enum class Phase { Ready, Rolling, Walking, Offer, Card, Lottery, Debt, Ending, Over, Trading, Rolled, Arrived };
enum class Pace { Relaxed, Normal, Fast, Step };
enum class Event {
    Start,
    Roll,
    Salary,
    Buy,
    Upgrade,
    Pass,
    Rent,
    Free,
    Visit,
    Arrest,
    Skip,
    Park,
    TicketBought,
    Draw,
    Prize,
    Card,
    Travel,
    Cash,
    Key,
    UsedKey,
    Renovate,
    Pot,
    Mortgage,
    Redeem,
    Sale,
    StockBuy,
    StockSell,
    Debt,
    Cleared,
    Out,
    Express,
    Shield,
    Block,
    Interest,
    Toll,
    Payout,
    Boost,
    Limit,
    Portfolio,
    Stayed
};
struct Entry {
    int day, player;
    Event type;
    int index;
    Money amount;
};

class Game {
  public:
    explicit Game(std::uint32_t seed, int route = 0, int seats = 2, int humans = 1, bool sprint = false);
    int map{};
    bool race{};
    Money fund{};
    int champion = -1;
    std::span<const Tile> tiles;
    std::vector<Player> players;
    std::vector<Deed> deeds;
    int size() const { return int(tiles.size()); }
    int count() const { return int(players.size()); }
    int prisonTile() const { return size() / 4; }
    int active() const;
    void takeOver(int seat);
    bool city(int i) const { return i >= 0 && i < size() && tiles[i].kind == Kind::City; }
    std::array<Quote, stocks> market;
    int turn{}, day = 1, untilDraw = 7;
    Money jackpot = basePot;
    Ticket lastDraw{};
    Phase phase = Phase::Ready;
    Dice dice{};
    int steps{}, card = -1, target = -1;
    bool english{}, muted{};
    Pace pace = Pace::Relaxed;
    std::deque<Entry> log;

    const Player& current() const { return players[turn]; }
    int position() const { return current().space; }
    int propertyCount(int player) const;
    Money investments(int player) const;
    Money salePrice(int space) const;
    Money rent(int space) const;
    Money netWorth(int player) const;
    bool canManage() const;
    bool canBuy() const;
    bool useKey();
    bool roll();
    bool choose(bool buy);
    bool flip();
    bool mortgage(int space);
    bool sell(int space);
    bool trade(int stock, Money quantity); // positive buys, negative sells
    bool buyTicket(Ticket ticket);
    bool closeLottery();
    bool concede();
    bool automatic() const;
    void advance(); // Exactly one timed transition, animation-independent.

    std::string save(bool network = false) const;
    static std::optional<Game> load(std::string_view data);

  private:
    std::minstd_rand random;
    int potentialRent(int i, const Deed&) const;
    int pick(int n);
    void record(Event type, int index = 0, Money amount = 0);
    void land(bool fromCard = false);
    void arrest();
    void checkDebt();
    void nextDay();
    void draw();
    void invest();
    void liquidate();
    bool transaction(int stock, Money quantity);
    bool changeMortgage(int space);
    bool sellDeed(int space);
    bool ticket(Ticket numbers);
};

inline constexpr int logLimit = 80;
inline constexpr int ticketLimit = 4096;
inline constexpr Money maxShares = 1'000'000'000;
inline constexpr int maxQuote = 1'000'000;
} // namespace rich
