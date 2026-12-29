#include "Game.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace rich {
int Game::potentialRent(int i, const Deed& d) const {
    constexpr int multiplier[]{1, 3, 9, 27, 81, 243};
    return tiles[i].rent * multiplier[d.level];
}

bool validTicket(Ticket ticket) {
    std::ranges::sort(ticket);
    return ticket[0] >= 1 && ticket[2] <= 10 && ticket[0] < ticket[1] && ticket[1] < ticket[2];
}

int matches(Ticket ticket, Ticket draw) {
    return int(std::ranges::count_if(ticket, [&](int n) { return std::ranges::find(draw, n) != draw.end(); }));
}

int Game::active() const {
    return int(std::ranges::count(players, false, &Player::out));
}

Game::Game(std::uint32_t seed, int route, int seats, int humans, bool sprint, bool expansion, bool abilities)
    : advanced(expansion), skills(expansion && abilities), map(route), race(sprint), random(seed) {
    if (map < 0 || map >= int(std::size(maps)) || seats < 2 || seats > maxPlayers || humans < 1 || humans > seats)
        throw std::invalid_argument("Invalid game setup");
    tiles.assign(maps[map].begin(), maps[map].end());
    layout.resize(tiles.size());
    std::iota(layout.begin(), layout.end(), 0);
    players.resize(seats);
    deeds.resize(tiles.size());
    barriers.assign(tiles.size(), -1);
    for (int i = humans; i < seats; ++i) players[i].bot = true;
    for (int i = 0; i < stocks; ++i) market[i].history.assign(5, listings[i].price);
    record(Event::Start);
    if (map == bayMap) {
        advanced = true;
        enableTraffic();
    }
}

void Game::record(Event type, int index, Money amount) {
    ++serial;
    log.push_back({day, turn, type, index, amount});
    if (log.size() > logLimit) log.pop_front();
}

int Game::pick(int n) {
    return std::uniform_int_distribution<int>(0, n - 1)(random);
}

int Game::propertyCount(int player) const {
    return int(std::ranges::count(deeds, player, &Deed::owner));
}

Money Game::investments(int player) const {
    Money value = 0;
    for (int i = 0; i < stocks; ++i) value += market[i].price() * players[player].shares[i];
    return value;
}

Money Game::salePrice(int i) const {
    const auto& d = deeds[i];
    return tiles[i].price * (4 * (1 + d.level) - (d.mortgaged ? 3 : 0)) / 5;
}

Money Game::rent(int i) const {
    const auto& d = deeds[i];
    if (d.mortgaged || d.closed) return 0;
    Money value = potentialRent(i, d);
    if (!advanced || d.owner < 0) return value;
    if (d.use == Use::Hotel) value = value * (news == 2 ? 200 : 150) / 100;
    if (district(i, d.owner)) {
        value = value * 5 / 4;
        const auto start = i / (size() / 4) * (size() / 4);
        for (int j = start; j < start + size() / 4; ++j)
            if (deeds[j].owner == d.owner && deeds[j].use == Use::Landmark && !deeds[j].closed &&
                !deeds[j].mortgaged) {
                value = value * 5 / 4;
                break;
            }
    }
    if (news == 1 &&
        (modern ? (hub((i + 1) % size()) == Hub::Metro || hub((i + size() - 1) % size()) == Hub::Metro)
                : (tiles[(i + 1) % size()].kind == Kind::Ferry ||
                   tiles[(i + size() - 1) % size()].kind == Kind::Ferry)))
        value = value * 3 / 2;
    if (news == 5 && (map == 2 || d.use == Use::Hotel)) value = value * 3 / 4;
    if (traffic()) {
        const int region = journey.map->region(i);
        if (bulletin() == Bulletin::Expo && region == (day - 1) % 4) value = value * 5 / 4;
        if (bulletin() == Bulletin::Holiday && d.use == Use::Hotel) value = value * 5 / 4;
    }
    return value;
}

Money Game::netWorth(int player) const {
    Money total = players[player].cash + investments(player);
    for (int i = 0; i < size(); ++i)
        if (deeds[i].owner == player) total += salePrice(i);
    return total;
}

bool Game::canManage() const {
    return !current().bot && (phase == Phase::Ready || phase == Phase::Offer || phase == Phase::Debt);
}

bool Game::canBuy() const {
    const auto& d = deeds[position()];
    return phase == Phase::Offer && city(position()) && current().cash >= priceToBuild(position()) &&
           (d.owner == -1 || (d.owner == turn && d.upgradable()));
}

bool Game::useKey() {
    auto& p = players[turn];
    if (phase != Phase::Ready || !p.prison || !p.keys) return false;
    --p.keys;
    p.prison = 0;
    record(Event::UsedKey);
    return true;
}

bool Game::roll() {
    if (phase != Phase::Ready && phase != Phase::Trading) return false;
    auto& p = players[turn];
    p.boarding = -1;
    if (p.prison || p.rest) {
        if (p.prison)
            --p.prison;
        else
            --p.rest;
        record(Event::Skip, p.prison);
        phase = Phase::Ending;
    } else {
        if (guided) {
            const int a = guided / 2;
            dice = {a, guided - a};
            guided = 0;
        } else
            dice = {pick(6) + 1, pick(6) + 1};
        steps = dice[0] + dice[1];
        phase = Phase::Rolling;
    }
    return true;
}

bool Game::automatic() const {
    return phase == Phase::Flying || (current().bot && (phase == Phase::Junction || phase == Phase::Dock)) ||
           (phase == Phase::Deal && players[responding()].bot) || phase == Phase::Trading ||
           phase == Phase::Rolled || phase == Phase::Arrived || phase == Phase::Rolling ||
           phase == Phase::Walking || phase == Phase::Ending ||
           (current().bot && (phase == Phase::Ready || phase == Phase::Offer || phase == Phase::Card));
}

void Game::advance() {
    if (!automatic()) return;
    auto& p = players[turn];
    switch (phase) {
    case Phase::Flying:
        p.space = journey.next;
        p.boarding = -1;
        record(Event::NextPort, p.space);
        journey.ride = Ride::Road;
        journey.next = -1;
        phase = Phase::Ready;
        break;
    case Phase::Junction: routeAI(); break;
    case Phase::Dock: {
        int pickOrder = -1;
        Money score = 0;
        for (int i = 0; i < 4; ++i) {
            const auto path = journey.map->roads.shortest(position(), journey.map->goal(position(), i), 3);
            if (path && path->cost <= freight[i].turns * 7 && p.cash >= freight[i].bond + riskReserve(turn)) {
                const Money n = freight[i].reward * 10 / (path->cost + 1);
                if (n > score) {
                    score = n;
                    pickOrder = i;
                }
            }
        }
        loadCargo(pickOrder);
        break;
    }
    case Phase::Deal: negotiate(); break;
    case Phase::Ready: {
        if (dispatchAI()) break;
        const bool used = useKey();
        const Money previous = p.cash;
        const auto portfolio = p.shares;
        invest();
        int traded = 0;
        for (int i = 0; i < stocks; ++i) traded += portfolio[i] != p.shares[i];
        if (traded || previous != p.cash) record(Event::Portfolio, traded, p.cash - previous);
        const auto trades = serial;
        botTools();
        if (seekDeal()) break;
        if (used || traded || previous != p.cash || serial != trades)
            phase = Phase::Trading;
        else
            roll();
        break;
    }
    case Phase::Trading: roll(); break;
    case Phase::Rolling:
        record(Event::Roll, dice[0], dice[1]);
        phase = Phase::Rolled;
        break;
    case Phase::Rolled: roadOrStop(); break;
    case Phase::Arrived: land(); break;
    case Phase::Walking:
        p.space = nextSpace();
        if (journey.ride == Ride::Boat) steps = 1;
        if (!p.space && journey.ride == Ride::Road) salaryPayment();
        journey.next = -1;
        journey.ride = Ride::Road;
        if (advanced) {
            const auto& d = deeds[p.space];
            if (d.owner >= 0 && d.owner != turn && d.use == Use::Shop && !d.mortgaged && !d.closed) {
                const Money revenue = hasPlan() ? 120 + activity(journey.map->region(p.space)) * 30 : 120;
                players[d.owner].cash += revenue;
                record(Event::Income, p.space, revenue);
                log.back().player = d.owner;
            }
            if (barriers[p.space] >= 0 && barriers[p.space] != turn) {
                barriers[p.space] = -1;
                steps = 1;
                record(Event::Stopped, p.space);
            }
        }
        --steps;
        passHub();
        if (phase != Phase::Dock) roadOrStop();
        break;
    case Phase::Offer: {
        const int i = position();
        const bool expansion = on(Module::Auctions) && deeds[i].owner < 0;
        const Money left = current().cash - priceToBuild(i);
        const Money reserveForNext = riskReserve(turn);
        const bool prized = district(i, turn) || turn == 2 || turn == 7;
        const bool pass = expansion && (left < (prized ? reserveForNext / 2 : reserveForNext) ||
                                        (!prized && pick(4 + difficulty * 2) == 0));
        const bool saveCash = advanced && !expansion && turn != 4 && left < reserveForNext / 3;
        choose(canBuy() && !pass && !saveCash);
        break;
    }
    case Phase::Card: flip(); break;
    case Phase::Ending:
        settleTrip();
        if (modern && rules.goal == Goal::Wealth) {
            for (int j = 0; j < count(); ++j) {
                const int i = (turn + j) % count();
                if (!players[i].out && netWorth(i) >= targetWealth) {
                    champion = i;
                    phase = Phase::Over;
                    record(Event::Limit, i, netWorth(i));
                    return;
                }
            }
        }
        // Preserve the v1 dual game calendar. Larger games settle at the end of each round.
        {
            const bool classic = !modern && !race && count() == 2 && map == 0;
            const int previous = turn;
            do {
                turn = (turn + 1) % count();
            } while (current().out);
            if (classic ? previous == 0 : turn <= previous) {
                if (limit() && day >= limit()) {
                    for (int i = 0; i < count(); ++i)
                        if (!players[i].out && (champion < 0 || netWorth(i) > netWorth(champion))) champion = i;
                    phase = Phase::Over;
                    record(Event::Limit, champion, netWorth(champion));
                    return;
                }
                nextDay();
            }
        }
        dice = {};
        offered = usedItem = zoned = false;
        phase = Phase::Ready;
        break;
    default: break;
    }
}

void Game::arrest() {
    players[turn].space = prisonTile();
    players[turn].prison = 2;
    record(Event::Arrest);
}

void Game::land(bool fromCard) {
    auto& p = players[turn];
    const int i = p.space;
    const auto& d = deeds[i];
    const auto kind = tiles[i].kind;
    phase = Phase::Ending;
    switch (kind) {
    case Kind::City:
        if (d.owner == -1 || (d.owner == turn && d.upgradable())) {
            phase = Phase::Offer;
        } else if (d.owner != turn) {
            if (on(Module::Items) && !p.bot && due() > 0 && (p.shields || p.stock(Item::Discount))) {
                phase = Phase::Defense;
                ++decision;
            } else
                payRent(!due() ? 0 : p.shields ? 2 : p.stock(Item::Discount) ? 1 : 0);
        } else
            record(Event::Stayed, i);
        break;
    case Kind::Jail: record(Event::Visit); break;
    case Kind::Park:
        p.rest = 1;
        record(Event::Park);
        break;
    case Kind::Arrest: arrest(); break;
    case Kind::Lotto:
        if (!p.bot)
            phase = Phase::Lottery;
        else if (p.cash > 500) {
            Ticket numbers;
            do {
                numbers = {1 + pick(10), 1 + pick(10), 1 + pick(10)};
            } while (!validTicket(numbers));
            ticket(numbers);
        } else
            record(Event::Stayed, i);
        break;
    case Kind::Fate:
    case Kind::Chance:
        if (fromCard) break;
        do {
            card = (kind == Kind::Fate ? 0 : perDeck) + pick(perDeck);
        } while ((deck[card].effect == Effect::Shares && !on(Module::Stocks)) ||
                 (modern && !on(Module::Lottery) && card == 0));
        if (deck[card].effect == Effect::Travel) {
            do {
                target = pick(size());
            } while (!tiles[target].destination());
        }
        if (skill(3)) {
            p.cash += 200;
            record(Event::Perk, turn, 200);
        }
        record(Event::Card, card);
        phase = Phase::Card;
        break;
    case Kind::Ferry: {
        if (traffic()) {
            record(Event::Stayed, i);
            break;
        }
        // Stop on the next station without triggering it again.
        int next = (i + size() / 2) % size();
        if (next < i) {
            salaryPayment();
        }
        p.space = next;
        record(Event::Express, next);
        break;
    }
    case Kind::Shield:
        ++p.shields;
        record(Event::Shield);
        break;
    case Kind::Savings: {
        const auto bonus = std::clamp<Money>(p.cash / 10, 300, 2000);
        p.cash += bonus;
        record(Event::Interest, 0, bonus);
        break;
    }
    case Kind::Toll:
        fund += 600;
        p.cash -= 600;
        record(Event::Toll, 0, 600);
        checkDebt();
        break;
    case Kind::Pool:
        p.cash += fund + 500;
        record(Event::Payout, 0, fund + 500);
        fund = 0;
        break;
    case Kind::Boost:
        steps = 3;
        roadOrStop();
        record(Event::Boost, 0, 3);
        break;
    case Kind::Start:
        if (log.back().type != Event::Salary) record(Event::Stayed, i);
        break;
    }
}

bool Game::choose(bool buy) {
    if (phase != Phase::Offer || (buy && !canBuy())) return false;
    const int i = position();
    auto& d = deeds[i];
    if (buy) {
        const auto cost = priceToBuild(i);
        players[turn].cash -= cost;
        if (d.owner == -1)
            d.owner = turn;
        else
            ++d.level;
        record(d.level ? Event::Upgrade : Event::Buy, i, cost);
    } else if (on(Module::Auctions) && d.owner == -1) {
        beginAuction();
        return true;
    } else
        record(Event::Pass, i);
    phase = Phase::Ending;
    return true;
}

bool Game::flip() {
    if (phase != Phase::Card) return false;
    auto& p = players[turn];

    const auto& c = deck[card];
    const int destination = target;
    target = card = -1;
    phase = Phase::Ending;
    const auto award = [&](Money amount) {
        p.cash += amount;
        record(Event::Cash, 0, amount);
    };
    switch (c.effect) {
    case Effect::Cash: award(c.amount); break;
    case Effect::Collect:
    case Effect::Pay: {
        Money net = 0;
        for (auto& other : players) {
            if (&other == &p || other.out) continue;
            const Money delta = c.effect == Effect::Collect ? std::min<Money>(other.cash, c.amount) : -c.amount;
            other.cash -= delta;
            net += delta;
        }
        award(net);
        break;
    }
    case Effect::Shares: award(std::accumulate(p.shares.begin(), p.shares.end(), Money{}) * c.amount); break;
    case Effect::Repairs: award(-propertyCount(turn) * c.amount); break;
    case Effect::Travel:
    case Effect::Steps: {
        const int next = c.effect == Effect::Travel ? destination : forward(p.space, int(c.amount));
        if (c.amount > 0 && next < p.space && (size() != 64 || next / 16 < p.space / 16)) {
            salaryPayment();
        }
        p.space = next;
        record(Event::Travel, next);
        land(true);
        return true;
    }
    case Effect::Arrest: arrest(); break;
    case Effect::Key:
        ++p.keys;
        record(Event::Key);
        break;
    case Effect::Upgrade: {
        std::vector<int> choices;
        for (int i = 0; i < size(); ++i)
            if (deeds[i].owner == turn && deeds[i].upgradable()) choices.push_back(i);
        if (choices.empty())
            award(1000);
        else {
            const int i = choices[pick(int(choices.size()))];
            ++deeds[i].level;
            record(Event::Renovate, i);
        }
        break;
    }
    case Effect::Pot:
        jackpot += c.amount;
        record(Event::Pot, 0, jackpot);
        break;
    }
    checkDebt();
    return true;
}

bool Game::changeMortgage(int i) {
    if (!city(i) || deeds[i].owner != turn) return false;
    auto& d = deeds[i];
    const int change = d.mortgaged ? -tiles[i].price * 3 / 5 : tiles[i].price / 2;
    if (change < 0 && current().cash < -change) return false;
    players[turn].cash += change;
    d.mortgaged = !d.mortgaged;
    record(d.mortgaged ? Event::Mortgage : Event::Redeem, i, change);
    return true;
}

bool Game::sellDeed(int i) {
    if (!city(i) || deeds[i].owner != turn) return false;
    const Money amount = salePrice(i);
    players[turn].cash += amount;
    record(Event::Sale, i, amount);
    deeds[i] = {};
    return true;
}

bool Game::transaction(int i, Money quantity) {
    auto& p = players[turn];
    if (i < 0 || i >= stocks || !quantity || quantity < -p.shares[i] || quantity > maxShares - p.shares[i])
        return false;
    const Money cost = quantity * market[i].price();
    if (quantity > 0 && p.cash < cost) return false;
    p.cash -= cost;
    p.shares[i] += quantity;
    record(quantity > 0 ? Event::StockBuy : Event::StockSell, i, std::abs(quantity));
    return true;
}

bool Game::trade(int i, Money quantity) {
    if (!on(Module::Stocks) || !canManage() || !transaction(i, quantity)) return false;
    if (phase == Phase::Debt) checkDebt();
    return true;
}

bool Game::mortgage(int i) {
    if (!canManage() || !changeMortgage(i)) return false;
    if (phase == Phase::Debt) checkDebt();
    return true;
}

bool Game::sell(int i) {
    if (!canManage() || !sellDeed(i)) return false;
    if (phase == Phase::Debt) checkDebt();
    return true;
}

bool Game::concede() {
    if (phase != Phase::Debt) return false;
    auto& p = players[turn];
    p.out = !assisted();
    if (p.out) record(Event::Out);
    for (auto& l : journey.leases)
        if (l.owner == turn) l = {};
    p.boarding = -1;
    p.cargo = {};
    for (auto& b : barriers)
        if (b == turn) b = -1;
    p.tickets.clear();
    p.shares = {};
    for (auto& deed : deeds)
        if (deed.owner == turn) deed = {};
    if (assisted()) {
        p.cash = 4000;
        p.bag = {};
        p.shields = p.keys = 0;
        record(Event::Rescued, 0, p.cash);
        phase = Phase::Ending;
        return true;
    }
    if (active() == 1) {
        for (int i = 0; i < count(); ++i)
            if (!players[i].out) champion = i;
        phase = Phase::Over;
    } else
        phase = Phase::Ending;
    return true;
}

void Game::checkDebt() {
    if (current().cash < 0 && phase != Phase::Debt) {
        record(Event::Debt, 0, -current().cash);
        phase = Phase::Debt;
        if (current().bot) liquidate();
    }
    if (phase != Phase::Debt) return;
    if (current().cash >= 0) {
        record(Event::Cleared);
        phase = Phase::Ending;
    } else if (netWorth(turn) == current().cash)
        concede();
}

void Game::takeOver(int seat) {
    if (seat < 0 || seat >= count()) return;
    if (phase == Phase::Deal && seat == turn) respond(turn, false);
    players[seat].bot = true;
    if (phase == Phase::Auction && auction.bids[seat] == pending) {
        autoBid(seat);
        settleAuction();
    }
    if (phase == Phase::Defense && seat == turn) expire();
    if (turn != seat) return;
    if (phase == Phase::Lottery) closeLottery();
    if (phase == Phase::Debt) {
        liquidate();
        checkDebt();
    }
}

void Game::liquidate() {
    for (int i = 0; i < stocks && current().cash < 0; ++i) {
        const Money price = market[i].price();
        const Money needed = (price - 1 - current().cash) / price;
        transaction(i, -std::min(needed, current().shares[i]));
    }
    std::vector<int> owned;
    for (int i = 0; i < size(); ++i)
        if (deeds[i].owner == turn) owned.push_back(i);
    std::ranges::sort(owned, {}, [&](int i) { return potentialRent(i, deeds[i]); });
    for (int i : owned) {
        if (current().cash >= 0) return;
        if (!deeds[i].mortgaged && netWorth(turn) - tiles[i].price / 10 >= 0) changeMortgage(i);
    }
    for (int i : owned) {
        if (current().cash >= 0) return;
        sellDeed(i);
    }
}

void Game::invest() {
    const Player& p = current();
    const Money reserve = advanced ? std::max<Money>(riskReserve(turn) + 1150, p.cash *
                                                                                   (turn == 1   ? 29
                                                                                    : turn == 5 ? 61
                                                                                                : 46) /
                                                                                   100)
                                   : std::max<Money>(3000, p.cash * 2 / 5);
    for (int i = 0; i < stocks; ++i) {
        const auto& history = market[i].history;
        const int price = market[i].price();
        if (!on(Module::Stocks)) break;
        const double average = std::accumulate(history.begin(), history.end(), 0.) / double(history.size());
        const auto last = history.end();
        const double trend = std::accumulate(last - 3, last, 0.) / std::accumulate(last - 5, last - 2, 0.) - 1.;
        const double gain = price / average - 1.;
        if (p.shares[i] && (gain > .15 || gain < -.20 || trend < -.08)) {
            const Money count = gain > .15 && trend > 0 ? (p.shares[i] + 1) / 2 : p.shares[i];
            transaction(i, -count);
            continue;
        }
        if (gain < -.05 || (trend > -.05 && trend < .15)) {
            const Money budget =
                std::min((p.cash - reserve) * ((advanced && turn == 1 ? 17 : 10) + pick(11)) / 100,
                         p.cash * 3 / 10 - p.shares[i] * price);
            const Money amount = (listings[i].volatility > 15 ? budget * 3 / 5 : budget) / price;
            if (amount >= 5) transaction(i, amount);
        }
    }
    std::vector<int> loans;
    for (int i = 0; i < size(); ++i)
        if (deeds[i].owner == turn && deeds[i].mortgaged) loans.push_back(i);
    std::ranges::sort(loans, std::greater{}, [&](int i) { return potentialRent(i, deeds[i]); });
    const Money buffer = std::max<Money>(2000, p.cash * 3 / 10);
    for (int i : loans)
        if (p.cash - tiles[i].price * 3 / 5 >= buffer) changeMortgage(i);
}

bool Game::ticket(Ticket numbers) {
    auto& p = players[turn];
    if (!on(Module::Lottery) || !validTicket(numbers) || p.cash < ticketPrice() ||
        p.tickets.size() >= ticketLimit)
        return false;
    std::ranges::sort(numbers);
    p.cash -= ticketPrice();
    p.tickets.push_back(numbers);
    jackpot += ticketPrice() / 2;
    record(Event::TicketBought, 0, numbers[0] * 10000 + numbers[1] * 100 + numbers[2]);
    return true;
}

bool Game::buyTicket(Ticket numbers) {
    if (current().bot || (phase != Phase::Ready && phase != Phase::Offer && phase != Phase::Lottery))
        return false;
    return ticket(numbers);
}

bool Game::closeLottery() {
    if (phase != Phase::Lottery) return false;
    phase = Phase::Ending;
    return true;
}

void Game::draw() {
    do {
        lastDraw = {1 + pick(10), 1 + pick(10), 1 + pick(10)};
    } while (!validTicket(lastDraw));
    std::ranges::sort(lastDraw);
    record(Event::Draw, 0, lastDraw[0] * 10000 + lastDraw[1] * 100 + lastDraw[2]);
    bool won = false;
    for (int i = 0; i < count(); ++i) {
        auto& p = players[i];
        Money prize = 0;
        for (Ticket t : p.tickets) {
            switch (matches(t, lastDraw)) {
            case 1: prize += ticketCost; break;
            case 2: prize += 5 * ticketCost; break;
            case 3:
                prize += jackpot;
                won = true;
                break;
            }
        }
        p.tickets.clear();
        p.cash += prize;
        if (prize) {
            record(Event::Prize, 0, prize);
            log.back().player = i;
        }
    }
    jackpot = won ? basePot : jackpot + 3000;
    untilDraw = 7;
}

void Game::nextDay() {
    const auto closing = bulletin();
    ++day;
    for (int i = 0; i < stocks; ++i) {
        auto& q = market[i];
        if (!on(Module::Stocks)) break;
        const int spread = listings[i].volatility * 100;
        const Money factor = 10000 + pick(2 * spread) - spread;
        const int next = int(factor * q.price() / 10000);
        q.history.push_back(std::clamp(next, 10, maxQuote));
        if (q.history.size() > 10) q.history.pop_front();
    }
    if (advanced) economy();
    trafficDay(closing);
    if (on(Module::Lottery) && --untilDraw == 0) draw();
}
} // namespace rich
