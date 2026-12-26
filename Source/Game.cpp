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

Game::Game(std::uint32_t seed, int route, int seats, int humans, bool sprint)
    : map(route), race(sprint), random(seed) {
    if (map < 0 || map >= int(std::size(maps)) || seats < 2 || seats > maxPlayers || humans < 1 || humans > seats)
        throw std::invalid_argument("Invalid game setup");
    tiles = maps[map];
    players.resize(seats);
    deeds.resize(tiles.size());
    for (int i = humans; i < seats; ++i) players[i].bot = true;
    for (int i = 0; i < stocks; ++i) market[i].history.assign(5, listings[i].price);
    record(Event::Start);
}

void Game::record(Event type, int index, Money amount) {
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
    return deeds[i].mortgaged ? 0 : potentialRent(i, deeds[i]);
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
    return phase == Phase::Offer && city(position()) && current().cash >= tiles[position()].price &&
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
    if (p.prison || p.rest) {
        if (p.prison)
            --p.prison;
        else
            --p.rest;
        record(Event::Skip, p.prison);
        phase = Phase::Ending;
    } else {
        dice = {pick(6) + 1, pick(6) + 1};
        steps = dice[0] + dice[1];
        phase = Phase::Rolling;
    }
    return true;
}

bool Game::automatic() const {
    return phase == Phase::Trading || phase == Phase::Rolled || phase == Phase::Arrived ||
           phase == Phase::Rolling || phase == Phase::Walking || phase == Phase::Ending ||
           (current().bot && (phase == Phase::Ready || phase == Phase::Offer || phase == Phase::Card));
}

void Game::advance() {
    if (!automatic()) return;
    auto& p = players[turn];
    switch (phase) {
    case Phase::Ready: {
        const bool used = useKey();
        const Money previous = p.cash;
        const auto portfolio = p.shares;
        invest();
        int traded = 0;
        for (int i = 0; i < stocks; ++i) traded += portfolio[i] != p.shares[i];
        if (traded || previous != p.cash) record(Event::Portfolio, traded, p.cash - previous);
        if (used || traded || previous != p.cash)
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
    case Phase::Rolled: phase = Phase::Walking; break;
    case Phase::Arrived: land(); break;
    case Phase::Walking:
        p.space = (p.space + 1) % size();
        if (!p.space) {
            p.cash += salary;
            record(Event::Salary, 0, salary);
        }
        if (--steps == 0) phase = Phase::Arrived;
        break;
    case Phase::Offer: choose(canBuy()); break;
    case Phase::Card: flip(); break;
    case Phase::Ending:
        // Preserve the v1 dual game calendar. Larger games settle at the end of each round.
        {
            const bool classic = !race && count() == 2 && map == 0;
            const int previous = turn;
            do {
                turn = (turn + 1) % count();
            } while (current().out);
            if (classic ? previous == 0 : turn <= previous) {
                if (race && day >= seasonDays) {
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
            const Money due = rent(i);
            if (due > 0 && p.shields) {
                --p.shields;
                record(Event::Block, i, due);
                break;
            }
            p.cash -= due;
            players[d.owner].cash += due;
            record(due ? Event::Rent : Event::Free, i, due);
            checkDebt();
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
        card = (kind == Kind::Fate ? 0 : perDeck) + pick(perDeck);
        if (deck[card].effect == Effect::Travel) {
            do {
                target = pick(size());
            } while (!tiles[target].destination());
        }
        record(Event::Card, card);
        phase = Phase::Card;
        break;
    case Kind::Ferry: {
        // Stop on the next station without triggering it again.
        int next = (i + size() / 2) % size();
        if (next < i) {
            p.cash += salary;
            record(Event::Salary, 0, salary);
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
        phase = Phase::Walking;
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
        players[turn].cash -= tiles[i].price;
        if (d.owner == -1)
            d.owner = turn;
        else
            ++d.level;
        record(d.level ? Event::Upgrade : Event::Buy, i, tiles[i].price);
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
        const int next = c.effect == Effect::Travel ? destination : (p.space + c.amount + size()) % size();
        if (c.amount > 0 && next < p.space) {
            p.cash += salary;
            record(Event::Salary, 0, salary);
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
    if (!canManage() || !transaction(i, quantity)) return false;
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
    record(Event::Out);
    auto& p = players[turn];
    p.out = true;
    p.tickets.clear();
    p.shares = {};
    for (auto& deed : deeds)
        if (deed.owner == turn) deed = {};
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
    players[seat].bot = true;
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
    const Money reserve = std::max<Money>(3000, p.cash * 2 / 5);
    for (int i = 0; i < stocks; ++i) {
        const auto& history = market[i].history;
        const int price = market[i].price();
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
                std::min((p.cash - reserve) * (10 + pick(11)) / 100, p.cash * 3 / 10 - p.shares[i] * price);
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
    if (!validTicket(numbers) || p.cash < ticketCost || p.tickets.size() >= ticketLimit) return false;
    std::ranges::sort(numbers);
    p.cash -= ticketCost;
    p.tickets.push_back(numbers);
    jackpot += ticketCost / 2;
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
    ++day;
    for (int i = 0; i < stocks; ++i) {
        auto& q = market[i];
        const int spread = listings[i].volatility * 100;
        const Money factor = 10000 + pick(2 * spread) - spread;
        const int next = int(factor * q.price() / 10000);
        q.history.push_back(std::clamp(next, 10, maxQuote));
        if (q.history.size() > 10) q.history.pop_front();
    }
    if (--untilDraw == 0) draw();
}
} // namespace rich
