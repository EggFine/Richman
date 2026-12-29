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
    adaptTiles();
    return true;
}
int AuctionState::answered() const {
    return int(std::ranges::count_if(bids, [](Money n) { return n != pending; }));
}
Money Game::reserve() const {
    return journey.tender < 0 ? tiles[position()].price * 3 / 5 : quote(journey.tender);
}

bool Game::canBid(int seat) const {
    return phase == Phase::Auction && seat >= 0 && seat < count() && !players[seat].out && !players[seat].bot &&
           auction.bids[seat] == pending;
}

Money Game::riskReserve(int seat) const {
    if (!advanced) return 1600;
    constexpr Money base[]{1950, 1650, 1180, 1540, 1340, 2900, 1290, 960};
    const auto& p = players[seat];
    Money reserveCash = base[seat];
    if (!difficulty || p.shields) return reserveCash;
    Money exposure = 0;
    // Expected expense for each known outcome of two dice. No future rolls are inspected.
    for (int n = 2; n <= 12; ++n) {
        const int i = forward(p.space, n);
        if (deeds[i].owner >= 0 && deeds[i].owner != seat) exposure += rent(i) * (6 - std::abs(7 - n));
    }
    if (p.stock(Item::Discount)) exposure /= 2;
    reserveCash += std::min<Money>(4800, exposure * (difficulty == 2 ? 3 : 1) / 36);
    return reserveCash;
}

void Game::autoBid(int seat) {
    const auto& p = players[seat];
    constexpr int willingness[]{87, 80, 98, 84, 94, 75, 85, 103};
    const Money price = auctionPrice();
    const int premium = district(position(), seat) ? 12 + difficulty * 5 : 0;
    const int percent = willingness[seat] + premium + pick(19) - 9 - (difficulty ? 0 : 11);
    const Money offer = std::min(p.cash - riskReserve(seat), price * percent / 100);
    auction.bids[seat] = offer >= reserve() ? offer : 0;
}

void Game::beginAuction() {
    phase = Phase::Auction;
    ++decision;
    if (journey.tender >= 0)
        record(Event::Tender, journey.tender, reserve());
    else
        record(Event::AuctionOpened, position(), reserve());
    auction = {};
    for (int i = 0; i < count(); ++i) {
        if (players[i].out || players[i].cash < reserve() ||
            (journey.tender >= 0 && std::ranges::count(journey.leases, i, &Lease::owner) >= 2))
            continue;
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
        players[winner].cash -= highest;
        if (journey.tender >= 0) {
            journey.leases[journey.tender] = {winner, day + 7, 0};
            record(Event::Licensed, journey.tender, highest);
        } else {
            deeds[position()].owner = winner;
            record(Event::BidWon, position(), highest);
        }
        log.back().player = winner;
    } else
        record(Event::Unsold, journey.tender >= 0 ? journey.tender : position());
    auction = {};
    phase = journey.tender >= 0 ? Phase::Ready : Phase::Ending;
    journey.tender = -1;
    return true;
}

bool Game::validDeal(const Proposal& t) const {
    if (!on(Module::Trading) || (t.item && !on(Module::Items)) || t.peer < 0 || t.peer >= count() ||
        t.peer == turn || players[t.peer].out || current().out)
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
    if (phase != Phase::Ready || offered || !validDeal(exchange)) return false;
    deal = exchange;
    offered = true;
    ++decision;
    phase = Phase::Deal;
    record(Event::Proposed, exchange.peer, exchange.cash);
    return true;
}

bool Game::seekDeal() {
    if (!on(Module::Trading) || !current().bot || offered || !difficulty || day < 3 ||
        current().cash < riskReserve(turn) + 1200)
        return false;
    if ((day + turn) % (difficulty == 2 ? 3 : 5) != 0) return false;
    int best = -1;
    Money highest = 0, cost = 0;
    for (int i = 0; i < size(); ++i) {
        const auto& d = deeds[i];
        if (d.owner < 0 || d.owner == turn || d.mortgaged || d.closed) continue;
        const bool joins = district(i, turn);
        if (!joins && turn != 7) continue;
        const Money bidPrice = Money(tiles[i].price) * (1 + d.level) * (joins ? 118 : 112) / 100;
        const Money value = (joins ? 4 : 1) * rent(i);
        if (value > highest && current().cash - bidPrice >= riskReserve(turn)) {
            best = i;
            highest = value;
            cost = bidPrice;
        }
    }
    return best >= 0 && propose({deeds[best].owner, -1, best, cost});
}

bool Game::counter(int seat, Money extra) {
    if (phase != Phase::Deal || seat != deal.peer || countered || extra <= 0 || extra > 5000) return false;
    auto revised = deal;
    revised.cash += extra;
    if (!validDeal(revised)) return false;
    deal = revised;
    countered = true;
    ++decision;
    record(Event::Countered, seat, extra);
    return true;
}

namespace {
Money worthFor(const Game& g, int i, int seat) {
    if (i < 0) return 0;
    const Money price = Money(g.tiles[i].price) * (g.deeds[i].level + 1);
    return price * (g.district(i, seat) ? 125 : 100) / 100;
}
} // namespace
bool Game::autoAccept() const {
    const auto value = deal.item ? products[std::abs(deal.item) - 1].price : 0;
    const int seat = responding();
    const Money left = worthFor(*this, deal.give, seat) + (deal.item > 0 ? value : 0);
    const Money right = worthFor(*this, deal.want, seat) + (deal.item < 0 ? value : 0);
    if (countered) return current().cash - deal.cash >= riskReserve(turn) && right * 100 / 95 >= left + deal.cash;
    const int margin = difficulty == 0 ? 95 : difficulty == 1 ? 110 : 115;
    return players[seat].cash + deal.cash >= riskReserve(seat) && left + deal.cash >= (right * margin + 99) / 100;
}
void Game::negotiate() {
    const int seat = responding();
    const bool accepts = autoAccept();
    if (!accepts && !countered && difficulty && deal.want >= 0) {
        const auto value = deal.item ? products[std::abs(deal.item) - 1].price : 0;
        const Money ask = worthFor(*this, deal.want, seat) * (difficulty == 2 ? 115 : 110) / 100 -
                          worthFor(*this, deal.give, seat) - deal.cash + (deal.item < 0 ? value : -value);
        if (ask > 0 && ask <= 2500 && players[seat].cash + deal.cash + ask >= riskReserve(seat) &&
            counter(seat, ask))
            return;
    }
    respond(seat, accepts);
}

bool Game::respond(int seat, bool accept) {
    if (phase != Phase::Deal || (seat != responding() && (accept || (seat != turn && seat != deal.peer))))
        return false;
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
    phase = current().bot ? Phase::Trading : Phase::Ready;
    countered = false;
    deal = {};
    return true;
}

void Game::expire() {
    if (phase == Phase::Junction)
        routeChoice(Ride::Road);
    else if (phase == Phase::Dock)
        loadCargo(-1);
    else if (phase == Phase::Deal)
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
    if (!on(Module::Items) || phase != Phase::Ready || item < 0 || item >= itemCount || current().out ||
        current().stock(Item(item)) >= 9 || current().cash < priceOf(item))
        return false;
    const int price = priceOf(item);
    players[turn].cash -= price;
    players[turn].add(Item(item), 1);
    record(Event::BoughtItem, item, price);
    return true;
}

bool Game::use(int index, int arg) {
    if (!on(Module::Items) || phase != Phase::Ready || index < 0 || index >= itemCount ||
        !current().stock(Item(index)) || usedItem)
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
        const auto i = forward(p.space, arg);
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
    if (modern) return groupSize(i) > 1 && !missing(i, owner);
    const int side = size() / 4, first = i / side * side;
    for (int j = first; j < first + side; ++j)
        if (i != j && deeds[j].owner == owner && !deeds[j].mortgaged && !deeds[j].closed) return true;
    return false;
}
bool Game::develop(int i, int type) {
    if (!on(Module::Development) || phase != Phase::Ready || !city(i) || deeds[i].owner != turn ||
        deeds[i].mortgaged || deeds[i].closed || zoned || type < 0 || type >= int(developments.size()) ||
        type == int(deeds[i].use) || current().cash < developments[type].cost)
        return false;
    deeds[i].use = Use(type);
    zoned = true;
    players[turn].cash -= developments[type].cost;
    record(Event::Zoned, i, type);
    return true;
}
void Game::salaryPayment() {
    const auto money = (hasPlan() ? journey.map->plan.payday : salary) + (skill(2) ? 400 : 0);
    players[turn].cash += money;
    record(Event::Salary, 0, money);
}
bool Game::newsApplies(int id) const {
    if (!modern) return true;
    switch (id) {
    case 1: return on(Module::Transport);
    case 2: return on(Module::Development);
    case 4: return on(Module::Stocks);
    case 5: return on(Module::Stocks) || on(Module::Development) || map == 2;
    default: return true;
    }
}
void Game::economy() {
    if (on(Module::Economy) && (day - 1) % 5 == 0) {
        const auto prior = news;
        news = (news + 1 + pick(4)) % 6;
        for (int i = 0; i < 6 && (!newsApplies(news) || news == prior); ++i) news = (news + 1) % 6;
        if (on(Module::Stocks) && (news == 4 || news == 5)) {
            for (int i = 0; i < stocks; ++i) {
                auto& p = market[i].history.back();
                p = std::clamp(p * (news == 4 ? 80 : i == 10 ? 130 : 96) / 100, 10, maxQuote);
            }
        }
        record(Event::News, news);
    }
    for (int seat = 0; seat < count(); ++seat) {
        if (players[seat].out) continue;
        Money income = skills && actor(seat) == 1 ? std::min<Money>(400, investments(seat) / 20) : 0;
        for (const auto& d : deeds)
            if (d.owner == seat && !d.mortgaged && !d.closed) {
                if (d.use == Use::Bank) income += skills && actor(seat) == 5 ? 200 : 100;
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
    const Money floor = riskReserve(turn);
    const auto spare = [&](int cost) { return current().cash >= floor + cost; };
    if (on(Module::Lottery) && turn == 6 && spare(1300) && current().tickets.size() < 3)
        ticket({1 + pick(3), 4 + pick(3), 7 + pick(4)});
    if (on(Module::Items)) {
        if (spare(2600) && !current().shields && pick(turn == 5 ? 2 : 5) == 0) shop(int(Item::Shield));
        if (spare(1500) && !current().stock(Item::Discount) && pick(4) == 0) shop(int(Item::Discount));
        if (difficulty > 0 && turn == 3 && spare(1300) && !usedItem) {
            int ahead = 0;
            for (int i = 1; i <= 12; ++i)
                if (barriers[forward(position(), i)] < 0 && deeds[forward(position(), i)].owner == turn)
                    ahead = i;
            if (ahead && (current().stock(Item::Barrier) || shop(int(Item::Barrier))))
                use(int(Item::Barrier), ahead);
            if (!usedItem)
                for (int i = 1; i <= 12; ++i) {
                    const auto id = forward(position(), i);
                    if (deeds[id].owner >= 0 && deeds[id].owner != turn && rent(id) > 900) {
                        if (current().stock(Item::Seal) || shop(int(Item::Seal))) use(int(Item::Seal), id);
                        break;
                    }
                }
        }
        if (difficulty == 2 && turn == 7 && spare(5000) && !usedItem) {
            for (int i = 0; i < size(); ++i) {
                const auto& d = deeds[i];
                if (d.owner >= 0 && d.owner != turn && district(i, turn) && !d.mortgaged && !d.closed &&
                    spare(priceOf(int(Item::Takeover)) + tiles[i].price * (d.level + 1) * 3 / 2)) {
                    if (current().stock(Item::Takeover) || shop(int(Item::Takeover))) use(int(Item::Takeover), i);
                    break;
                }
            }
        }
        if (!usedItem && !current().prison && !current().rest && spare(2500) &&
            pick(difficulty == 2 ? 3 : 6) == 0) {
            int best = 0;
            Money score = 0;
            for (int n = 2; n <= 12; ++n) {
                const int i = forward(position(), n);
                if (!city(i) || !spare(priceToBuild(i) + priceOf(0))) continue;
                const auto& d = deeds[i];
                const Money benefit = d.owner == turn && d.upgradable() ? rent(i) * (turn == 4 ? 6 : 2)
                                      : d.owner < 0 ? tiles[i].rent * (district(i, turn) ? 4 : 1)
                                                    : 0;
                if (benefit > score) {
                    score = benefit;
                    best = n;
                }
            }
            if (best && (current().stock(Item::Dice) || shop(int(Item::Dice)))) use(int(Item::Dice), best);
        }
    }
    if (on(Module::Development) && spare(2700) && pick(difficulty == 2 ? 2 : 3) == 0) {
        constexpr Use favorite[]{Use::Shop,  Use::Factory, Use::Landmark, Use::Shop,
                                 Use::Hotel, Use::Bank,    Use::Hotel,    Use::Landmark};
        for (int i = 0; i < size(); ++i)
            if (deeds[i].owner == turn && deeds[i].use == Use::Home) {
                const auto option =
                    favorite[turn] == Use::Landmark && !district(i, turn) ? Use::Hotel : favorite[turn];
                if (develop(i, int(option))) break;
            }
    }
}
} // namespace rich
