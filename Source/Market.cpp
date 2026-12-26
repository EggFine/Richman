#include "Game.hpp"
#include <algorithm>
#include <numeric>

namespace rich {
bool Game::setLayout(std::span<const int> slots) {
    const auto source = maps[map];
    if (slots.size() != source.size()) return false;
    std::vector<bool> seen(slots.size());
    for (int i = 0; i < size(); ++i) {
        const int j = slots[i];
        if (j < 0 || j >= size() || seen[j]) return false;
        if (j != i && (source[i].kind != Kind::City || source[j].kind != Kind::City)) return false;
        seen[j] = true;
    }
    layout = std::vector<int>(slots.begin(), slots.end());
    for (int i = 0; i < size(); ++i) tiles[i] = source[layout[i]];
    return true;
}
int AuctionState::answered() const {
    return int(std::ranges::count_if(bids, [](Money n) { return n != pending; }));
}
Money Game::reserve() const {
    return tiles[position()].price * 3 / 5;
}

bool Game::canBid(int seat) const {
    return phase == Phase::Auction && seat >= 0 && seat < count() && !players[seat].out && !players[seat].bot &&
           auction.bids[seat] == pending;
}

void Game::autoBid(int seat) {
    const auto& p = players[seat];
    const auto value = tiles[position()].price;
    const Money offer =
        std::min<Money>(p.cash - 1600, value * (65 + pick(39) + (district(position(), seat) ? 12 : 0)) / 100);
    auction.bids[seat] = offer >= reserve() ? offer : 0;
}

void Game::beginAuction() {
    phase = Phase::Auction;
    ++decision;
    record(Event::AuctionOpened, position(), reserve());
    auction = {};
    for (int i = 0; i < count(); ++i) {
        if (players[i].out || players[i].cash < reserve()) continue;
        if (players[i].bot)
            autoBid(i);
        else
            auction.bids[i] = pending;
    }
    settleAuction();
}

bool Game::bid(int seat, Money amount) {
    if (!canBid(seat) || amount < 0 || (amount && amount < reserve()) || amount > players[seat].cash)
        return false;
    auction.bids[seat] = amount;
    settleAuction();
    return true;
}

bool Game::settleAuction() {
    if (phase != Phase::Auction || auction.answered() < maxPlayers) return false;
    Money highest = 0;
    int winner = -1;
    // Ties go to the next player in turn order, never to the fastest network.
    for (int j = 1; j <= count(); ++j) {
        const int i = (turn + j) % count();
        if (auction.bids[i] == sealed) return false;
        if (auction.bids[i] > highest) {
            highest = auction.bids[i];
            winner = i;
        }
    }
    if (winner >= 0) {
        deeds[position()].owner = winner;
        players[winner].cash -= highest;
        record(Event::BidWon, position(), highest);
        log.back().player = winner;
    } else
        record(Event::Unsold, position());
    auction = {};
    phase = Phase::Ending;
    return true;
}

bool Game::validDeal(const Proposal& t) const {
    if (!advanced || t.peer < 0 || t.peer >= count() || t.peer == turn || players[t.peer].out || current().out)
        return false;
    const auto transferable = [&](int i, int seat) {
        return i == -1 || (city(i) && deeds[i].owner == seat && !deeds[i].mortgaged && !deeds[i].closed);
    };
    if (!transferable(t.give, turn) || !transferable(t.want, t.peer) || t.cash > current().cash ||
        t.cash < -players[t.peer].cash || t.item < -itemCount || t.item > itemCount)
        return false;
    if (t.item) {
        const Item item = Item(std::abs(t.item) - 1);
        const int sender = t.item > 0 ? turn : t.peer;
        const int recipient = t.item > 0 ? t.peer : turn;
        if (!players[sender].stock(item) || players[recipient].stock(item) >= 99) return false;
    }
    return (t.give >= 0 || t.cash > 0 || t.item > 0) && (t.want >= 0 || t.cash < 0 || t.item < 0);
}

bool Game::propose(Proposal exchange) {
    if (phase != Phase::Ready || current().bot || offered || !validDeal(exchange)) return false;
    deal = exchange;
    offered = true;
    ++decision;
    phase = Phase::Deal;
    record(Event::Proposed, exchange.peer, exchange.cash);
    return true;
}

bool Game::autoAccept() const {
    const auto worth = [&](int i, int seat) -> Money {
        if (i < 0) return 0;
        return Money(tiles[i].price) * (deeds[i].level + 1) * (district(i, seat) ? 12 : 10) / 10;
    };
    const auto value = deal.item ? products[std::abs(deal.item) - 1].price : 0;
    const Money offeredValue = worth(deal.give, deal.peer) + deal.cash + (deal.item > 0 ? value : 0);
    const Money requestedValue = worth(deal.want, deal.peer) + (deal.item < 0 ? value : 0);
    return players[deal.peer].cash + deal.cash >= 1000 && offeredValue * 10 >= requestedValue * 11;
}

bool Game::respond(int seat, bool accept) {
    if (phase != Phase::Deal || (seat != deal.peer && (accept || seat != turn))) return false;
    if (accept) {
        if (!validDeal(deal)) return false;
        if (deal.give >= 0) deeds[deal.give].owner = deal.peer;
        if (deal.want >= 0) deeds[deal.want].owner = turn;
        players[turn].cash -= deal.cash;
        players[deal.peer].cash += deal.cash;
        if (deal.item) {
            const auto item = Item(std::abs(deal.item) - 1);
            const int n = deal.item > 0 ? 1 : -1;
            players[turn].add(item, -n);
            players[deal.peer].add(item, n);
        }
    }
    record(accept ? Event::Accepted : Event::Declined, deal.peer, deal.cash);
    phase = Phase::Ready;
    deal = {};
    return true;
}

void Game::expire() {
    if (phase == Phase::Deal)
        respond(deal.peer, false);
    else if (phase == Phase::Auction) {
        for (auto& amount : auction.bids)
            if (amount == pending) amount = 0;
        settleAuction();
    } else if (phase == Phase::Defense)
        defend(turn, current().shields ? 2 : current().stock(Item::Discount) ? 1 : 0);
}

int Game::priceOf(int item) const {
    return products.at(item).price * (skill(0) ? 8 : 10) / 10;
}
int Game::ticketPrice() const {
    return ticketCost - (skill(6) ? 100 : 0);
}
int Game::priceToBuild(int i) const {
    if (deeds[i].owner < 0) return tiles[i].price;
    return tiles[i].price * (skill(4) ? 8 : 10) * (news == 3 ? 12 : 10) / 100;
}

bool Game::shop(int item) {
    if (!advanced || phase != Phase::Ready || item < 0 || item >= itemCount || current().out ||
        current().stock(Item(item)) >= 9 || current().cash < priceOf(item))
        return false;
    const int price = priceOf(item);
    players[turn].cash -= price;
    players[turn].add(Item(item), 1);
    record(Event::BoughtItem, item, price);
    return true;
}

bool Game::use(int index, int arg) {
    if (!advanced || phase != Phase::Ready || index < 0 || index >= itemCount || !current().stock(Item(index)) ||
        usedItem)
        return false;
    const Item item = Item(index);
    auto& p = players[turn];
    switch (item) {
    case Item::Dice:
        if (arg < 2 || arg > 12 || p.prison || p.rest || guided) return false;
        guided = arg;
        record(Event::Guided, 0, arg);
        break;
    case Item::Barrier: {
        if (arg < 1 || arg > 12) return false;
        const auto i = (p.space + arg) % size();
        if (barriers[i] >= 0) return false;
        barriers[i] = turn;
        record(Event::Placed, i);
        break;
    }
    case Item::Seal:
    case Item::Takeover: {
        if (!city(arg)) return false;
        auto& d = deeds[arg];
        if (d.owner < 0 || d.owner == turn || d.mortgaged || d.closed) return false;
        if (item == Item::Seal) {
            d.closed = true;
            record(Event::Closed, arg);
        } else {
            const Money cost = tiles[arg].price * (d.level + 1) * 3 / 2;
            if (p.cash < cost) return false;
            p.cash -= cost;
            players[d.owner].cash += cost;
            d.owner = turn;
            record(Event::Takeover, arg, cost);
        }
        break;
    }
    default: return false;
    }
    p.add(item, -1);
    usedItem = true;
    return true;
}

Money Game::due() const {
    return rent(position()) * (skill(7) ? 8 : 10) / 10;
}

void Game::payRent(int option) {
    const int i = position();
    const auto owner = deeds[i].owner;
    phase = Phase::Ending;
    const auto amount = due();
    if (deeds[i].closed) deeds[i].closed = false;
    if (option == 2) {
        --players[turn].shields;
        record(Event::Block, i, amount);
        return;
    }
    if (option == 1) players[turn].add(Item::Discount, -1);
    const auto cost = option == 1 ? amount / 2 : amount;
    players[turn].cash -= cost;
    players[owner].cash += cost;
    record(!amount ? Event::Free : option == 1 ? Event::Discounted : Event::Rent, i, cost);
    checkDebt();
}

bool Game::defend(int seat, int option) {
    if (phase != Phase::Defense || seat != turn || option < 0 || option > 2 ||
        (option == 1 && !current().stock(Item::Discount)) || (option == 2 && !current().shields))
        return false;
    payRent(option);
    return true;
}

bool Game::district(int i, int owner) const {
    if (owner < 0 || !city(i) || deeds[i].mortgaged || deeds[i].closed) return false;
    const int side = size() / 4, first = i / side * side;
    for (int j = first; j < first + side; ++j)
        if (i != j && deeds[j].owner == owner && !deeds[j].mortgaged && !deeds[j].closed) return true;
    return false;
}
bool Game::develop(int i, int type) {
    if (!advanced || phase != Phase::Ready || !city(i) || deeds[i].owner != turn || deeds[i].mortgaged ||
        deeds[i].closed || zoned || type < 0 || type >= int(developments.size()) || type == int(deeds[i].use) ||
        current().cash < developments[type].cost)
        return false;
    deeds[i].use = Use(type);
    zoned = true;
    players[turn].cash -= developments[type].cost;
    record(Event::Zoned, i, type);
    return true;
}
void Game::salaryPayment() {
    const auto money = salary + (skill(2) ? 400 : 0);
    players[turn].cash += money;
    record(Event::Salary, 0, money);
}
void Game::economy() {
    if ((day - 1) % 5 == 0) {
        news = (news + 1 + pick(4)) % 6;
        if (news == 4 || news == 5) {
            for (int i = 0; i < stocks; ++i) {
                auto& p = market[i].history.back();
                p = std::clamp(p * (news == 4 ? 80 : i == 10 ? 130 : 96) / 100, 10, maxQuote);
            }
        }
        record(Event::News, news);
    }
    for (int seat = 0; seat < count(); ++seat) {
        if (players[seat].out) continue;
        Money income = skills && seat == 1 ? std::min<Money>(400, investments(seat) / 20) : 0;
        for (const auto& d : deeds)
            if (d.owner == seat && !d.mortgaged && !d.closed) {
                if (d.use == Use::Bank) income += skills && seat == 5 ? 200 : 100;
                if (d.use == Use::Factory) income += std::clamp(market[7].price() * 8, 40, 400);
            }
        if (income) {
            players[seat].cash += income;
            record(Event::Income, 0, income);
            log.back().player = seat;
        }
    }
}
void Game::botTools() {
    if (!advanced) return;
    if (current().cash > 4300 && !current().shields && pick(4) == 0) shop(int(Item::Shield));
    if (current().cash > 4200 && !current().stock(Item::Discount) && pick(3) == 0) shop(int(Item::Discount));
    if (current().cash > 3900 && pick(5) == 0) {
        if (!current().stock(Item::Dice)) shop(int(Item::Dice));
        int best = 0;
        for (int n = 2; n <= 12; ++n) {
            int i = (position() + n) % size();
            if (city(i) && deeds[i].owner == turn && deeds[i].upgradable()) {
                best = n;
                break;
            }
            if (city(i) && deeds[i].owner < 0 && tiles[i].price < current().cash) best = n;
        }
        if (best) use(int(Item::Dice), best);
    }
    if (current().cash > 5300 && pick(3) == 0) {
        for (int i = 0; i < size(); ++i)
            if (deeds[i].owner == turn && deeds[i].use == Use::Home && develop(i, 1 + pick(5))) break;
    }
}
} // namespace rich
