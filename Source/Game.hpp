#pragma once

#include "Catalog.hpp"
#include "Family.hpp"
#include "Traffic.hpp"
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
    int boarding = -1;
    Shipment cargo;
    std::array<int, itemCount> bag{};
    int stock(Item item) const {
        if (item == Item::Shield) return shields;
        if (item == Item::Key) return keys;
        return bag.at(int(item));
    }
    void add(Item item, int n) {
        if (item == Item::Shield)
            shields += n;
        else if (item == Item::Key)
            keys += n;
        else
            bag.at(int(item)) += n;
    }
    Money cash = 15000;
    int space{}, prison{}, rest{}, keys{};
    std::array<Money, stocks> shares{};
    std::vector<Ticket> tickets;
};
struct Deed {
    int owner = -1;
    int level{};
    bool mortgaged{};
    Use use = Use::Home;
    bool closed{};
    bool upgradable() const { return owner != -1 && !mortgaged && level < maxLevel; }
};
struct Quote {
    std::deque<int> history;
    int price() const { return history.back(); }
};
enum class Phase {
    Ready,
    Rolling,
    Walking,
    Offer,
    Card,
    Lottery,
    Debt,
    Ending,
    Over,
    Trading,
    Rolled,
    Arrived,
    Auction,
    Deal,
    Defense,
    Junction,
    Dock,
    Flying
};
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
    Stayed,
    AuctionOpened,
    BidWon,
    Unsold,
    Proposed,
    Accepted,
    Declined,
    BoughtItem,
    Guided,
    Placed,
    Stopped,
    Discounted,
    Closed,
    Takeover,
    Zoned,
    Income,
    News,
    Perk,
    Countered,
    RouteChosen,
    TicketIssued,
    Depart,
    Loaded,
    Delivered,
    Expired,
    Tender,
    Licensed,
    Commission,
    TransitNews,
    NextPort,
    Extension,
    Rescued
};
struct Entry {
    int day, player;
    Event type;
    int index;
    Money amount;
};

struct Proposal {
    int peer = -1, give = -1, want = -1;
    // Positive cash and one-based item IDs flow from the proposer to the peer.
    Money cash{};
    int item{};
};
struct AuctionState {
    std::array<Money, maxPlayers> bids{};
    int answered() const;
};
inline constexpr Money pending = -1, sealed = -2;
class Game {
  public:
    explicit Game(std::uint32_t seed, int route = 0, int seats = 2, int humans = 1, bool sprint = false,
                  bool expansion = false, bool abilities = false);
    bool modern{};
    Family rules;
    bool configure(const Family&, RoutePlan = {});
    bool on(Module) const;
    bool newsApplies(int) const;
    int actor(int i) const { return modern && i >= 0 && i < maxPlayers ? rules.styles[i].actor : i; }
    int color(int i) const { return modern && i >= 0 && i < maxPlayers ? rules.styles[i].color : i; }
    int limit() const;
    bool assisted() const { return modern && rules.goal == Goal::Friendly; }
    bool hotSeat() const;
    int localSeat() const;
    int setId(int node) const;
    int missing(int node, int owner) const;
    int groupSize(int node) const;
    void adaptTiles();
    bool validFamily() const;
    bool advanced{}, skills{}, offered{}, usedItem{}, zoned{}, countered{};
    int difficulty = 1;
    int news{}, guided{};
    uint64_t decision{}, serial{};
    Proposal deal;
    AuctionState auction;
    std::vector<int> barriers;
    bool bid(int seat, Money price);
    bool canBid(int seat) const;
    Money reserve() const;
    bool validDeal(const Proposal&) const;
    bool propose(Proposal);
    bool respond(int seat, bool accept);
    bool counter(int seat, Money extra);
    int responding() const { return countered ? turn : deal.peer; }
    Money riskReserve(int seat) const;
    bool defend(int seat, int option);
    bool shop(int item);
    bool use(int item, int targetId);
    bool develop(int cityId, int type);
    int priceOf(int item) const;
    int priceToBuild(int i) const;
    int ticketPrice() const;
    bool district(int i, int owner) const;
    Money due() const;
    bool skill(int seat) const { return advanced && skills && actor(turn) == seat; }
    void expire();
    bool validExpansion(bool publicState = false) const;
    Journey journey;
    bool enableTraffic(RoutePlan plan = {});
    bool hasPlan() const { return bool(journey.map); }
    bool traffic() const {
        return hasPlan() && (!modern || rules.has(Module::Transport) || rules.has(Module::Branches));
    }
    bool validTraffic() const;
    Hub hub(int node) const {
        return hasPlan() && on(Module::Transport) ? journey.map->hubs.at(node) : Hub::None;
    }
    int forward(int from, int n = 1) const;
    int destination() const;
    int nextSpace() const { return journey.next >= 0 ? journey.next : forward(position()); }
    Bulletin bulletin() const;
    bool works(int node) const;
    bool sailing(int node) const;
    std::vector<Option> options() const;
    bool routeChoice(Ride kind);
    bool loadCargo(int kind);
    bool fly(int to);
    int fare(int to) const;
    bool tender(int id);
    Money auctionPrice() const;
    Money quote(int id) const;
    bool eligible(int id) const;
    bool timed() const;
    int activity(int region) const;
    bool inTransit() const {
        return phase == Phase::Flying ||
               (phase == Phase::Walking &&
                (journey.ride == Ride::Metro || journey.ride == Ride::Boat || journey.ride == Ride::Express));
    }
    int map{};
    bool race{};
    Money fund{};
    int champion = -1;
    std::vector<Tile> tiles;
    std::vector<int> layout;
    bool setLayout(std::span<const int> slots);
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
    static std::optional<Game> load(std::string_view data, bool publicState = false);

  private:
    std::minstd_rand random;
    int potentialRent(int i, const Deed&) const;
    int pick(int n);
    void record(Event type, int index = 0, Money amount = 0);
    void land(bool fromCard = false);
    void roadOrStop();
    void routeAI();
    bool dispatchAI();
    void passHub();
    void settleTrip();
    void trafficDay(Bulletin closing);
    void commission(int hub, Money value);
    void salaryPayment();
    void beginAuction();
    bool settleAuction();
    void autoBid(int seat);
    bool autoAccept() const;
    bool seekDeal();
    void negotiate();
    void economy();
    void botTools();
    void payRent(int option);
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
