#include "Table.hpp"
#include "Network/Decision.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace rich {
using enum Action;

std::string number(Money n) {
    std::string s = std::to_string(std::abs(n));
    for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(i, ",");
    return n < 0 ? "-" + s : s;
}

std::string cash(Money n) {
    return (n < 0 ? "-$" : "$") + number(std::abs(n));
}
std::string ticketText(Ticket t) {
    return number(t[0]) + "  " + number(t[1]) + "  " + number(t[2]);
}

Table::Table(be::Renderer2D& renderer, Game game, fs::path saveFile, Sound* player, unsigned short port)
    : r(renderer), g(std::move(game)), preferredPort(port), file(std::move(saveFile)), audio(player) {
    const auto root = be::basePath() / "Assets";
    r.setFont(root / "Table.ttf");
    r.loadImage("title", root / "Title.png");
    r.loadImage("city", root / "Harbor.png");
    route = g.map;
    seats = g.count();
    sprint = g.race;
    models.load(r);
    if (g.phase == Phase::Auction) bidAmount = g.reserve();
    restartClock();
    remember();
    r.loadImage("pieces", root / "Pieces.png");
}

Page Table::page() const {
    if (overlay != Page::Board) return overlay;
    if (atTitle) return Page::Menu;
    if (replaying()) return Page::Board;
    if (g.phase == Phase::Auction) return Page::Auction;
    if (g.phase == Phase::Deal) return Page::Negotiation;
    if (g.phase == Phase::Defense && mine()) return Page::Defense;
    if (spectatorCard && !mine() && g.phase == Phase::Card) return Page::Board;
    if (!mine() && g.phase != Phase::Over && g.phase != Phase::Card) return Page::Board;
    switch (g.phase) {
    case Phase::Card: return Page::Card;
    case Phase::Lottery: return Page::Lotto;
    case Phase::Debt: return Page::Debt;
    case Phase::Over: return Page::Winner;
    default: return Page::Board;
    }
}

void Table::show(Page next) {
    offset = 0;
    if (next == Page::Lotto) picks = {};
    if (next == Page::Stocks && g.phase == Phase::Debt) {
        quantity = 1;
        for (int i = 0; i < stocks; ++i)
            if (g.players[self()].shares[i]) {
                stock = i;
                break;
            }
    }
    if (next != overlay) {
        pageTime = 0;
        painted = next;
    }
    overlay = next;
    buttons.reset();
}

void Table::checkpoint() {
    if (replaying() || file.empty() || lan.status() != Lan::Status::Offline || (atTitle && !resumable)) return;
    try {
        be::writeFileReplacing(file, g.save());
        saveReplay();
        saveFailed = false;
    } catch (const std::exception&) {
        saveFailed = true;
    }
}

void Table::syncSound() {
    if (!audio) return;
    audio->levels(musicLevel, effectLevel, g.muted);
    constexpr Score boards[]{Score::Arcade, Score::Express, Score::Lagoon, Score::Lagoon};
    const auto p = page();
    audio->scene(atTitle ? Score::Marina : boards[g.map],
                 p == Page::Winner || p == Page::Result || p == Page::Debt);
}

void Table::sound(Cue id, float gain, float pitch) {
    if (audio) audio->play(id, gain, pitch);
}

void Table::uiSound(Action action) {
    switch (action) {
    case Roll:
    case Mute:
    case MusicLevel:
    case EffectLevel: break;
    case Rooms:
    case Solo:
    case Multiplayer:
    case Help:
    case Options:
    case Market:
    case Properties:
    case Lotto:
    case Rank:
    case History:
    case Inspect:
    case Reset:
    case Forfeit:
    case Quit: sound(Cue::Open, .84f); break;
    case Home:
    case Close:
    case Leave: sound(Cue::Back, .82f); break;
    case Local:
    case Resume:
    case Launch:
    case Host: sound(Cue::Join); break;
    case Number:
    case SelectStock:
    case Step:
    case Fewer:
    case More:
    case Seats:
    case Race:
    case Route: sound(Cue::Select, .75f); break;
    case Pick: sound(Cue::Shuffle); break;
    case Buy:
    case SellShares:
    case BuyShares:
    case Mortgage:
    case Purchase:
    case Sell:
    case Unlock:
    case Pass:
        // The move has its own sound, only after the host accepts it.
        break;
    default: sound(Cue::Tap, .86f); break;
    }
}

void Table::changed(const Game& before) {
    const auto previous = before.phase;
    if (before.decision != g.decision || previous != g.phase || before.position() != g.position() ||
        before.turn != g.turn || before.current().bot != g.current().bot ||
        (before.pace != g.pace && canStep())) {
        restartClock();
        buttons.reset();
        spectatorCard = false;
        if ((previous == Phase::Debt && before.turn == self()) || g.phase == Phase::Over ||
            (g.phase == Phase::Card && mine()))
            show(Page::Board);
        if (g.phase == Phase::Lottery && mine()) {
            show(Page::Board);
            picks = {};
        }
        if (before.decision != g.decision ||
            (g.phase != previous &&
             (g.phase == Phase::Defense || g.phase == Phase::Auction || g.phase == Phase::Deal))) {
            decisionTime = 0;
            previewRoute = 0;
            if (g.phase == Phase::Auction) bidAmount = g.reserve();
            show(Page::Board);
        }
        if ((previous == Phase::Deal || previous == Phase::Auction || previous == Phase::Defense) &&
            overlay != Page::Room)
            show(Page::Board);
        if (before.turn != g.turn) turnTime = 0;
        if (g.phase == Phase::Flying || g.phase == Phase::Junction || g.phase == Phase::Dock ||
            previous == Phase::Flying)
            show(Page::Board);
        if (g.position() != before.position() && before.turn == g.turn) landTime = .42f;
    }
    if (!observer() && before.day != g.day && g.untilDraw == 7 && !before.players[self()].tickets.empty()) {
        const auto& sold = before.players[self()].tickets;
        issued = int(sold.size());
        prize = g.players[self()].cash - before.players[self()].cash;
        bestMatch = 0;
        for (auto ticket : sold) bestMatch = std::max(bestMatch, matches(ticket, g.lastDraw));
        show(Page::Result);
    }
    bool money = false;
    for (int i = 0; i < g.count(); ++i)
        if (g.players[i].cash != before.players[i].cash) money = true;
    if (money) {
        for (int i = 0; i < g.count(); ++i) amount[i] = g.players[i].cash - before.players[i].cash;
        flash = 1.2f;
    }
    for (int i = 0; i < g.size(); ++i)
        if (g.deeds[i].owner >= 0 &&
            (g.deeds[i].owner != before.deeds[i].owner || g.deeds[i].level > before.deeds[i].level)) {
            burstTile = i;
            burst = 1.f;
        }
    if (before.turn != g.turn || g.phase != before.phase) director.selected = -1;
    for (int i = 0; i < g.size(); ++i) {
        const auto& old = before.deeds[i];
        const auto& d = g.deeds[i];
        if (d.owner >= 0 && (old.owner != d.owner || old.level < d.level || old.use != d.use)) {
            upgrading = old.owner == d.owner && old.level < d.level;
            buildPlot = i;
            buildTime = 0;
        }
    }
    if (audio) audio->transition(before, g, self());
    if (before.turn != g.turn || before.phase != g.phase) announce();
    if (!online() && g.hotSeat() &&
        (before.turn != g.turn || before.localSeat() != g.localSeat() ||
         ((g.phase == Phase::Deal || g.phase == Phase::Auction) && before.phase != g.phase)))
        transfer();
    remember();
    if (g.phase != Phase::Walking || g.journey.next >= 0) checkpoint();
}

float Table::duration() const {
    switch (g.phase) {
    case Phase::Deal: return 1.55f;
    case Phase::Ready: return 2.15f;
    case Phase::Trading: return 2.15f;
    case Phase::Rolling: return 1.55f;
    case Phase::Rolled: return 1.85f;
    case Phase::Flying: return 4.65f;
    case Phase::Junction: return 2.2f;
    case Phase::Dock: return 2.05f;
    case Phase::Walking:
        return g.inTransit()                    ? (g.journey.ride == Ride::Boat ? 3.7f : 3.4f)
               : g.journey.ride == Ride::Branch ? 1.36f
                                                : .34f;
    case Phase::Arrived: return 1.15f;
    case Phase::Card: return 4.2f;
    case Phase::Offer: return 2.35f;
    case Phase::Ending: return 2.55f;
    default: return 1.f;
    }
}

std::string Table::paceLabel() const {
    constexpr Label labels[]{{"舒缓", "Easy"}, {"常规", "Normal"}, {"快速", "Fast"}, {"单步", "Step"}};
    return std::string(labels[int(g.pace)](g.english));
}

bool Table::canStep() const {
    return g.automatic() && !g.inTransit() && g.phase != Phase::Rolling && g.phase != Phase::Walking;
}

void Table::advanceTurn() {
    if (!g.automatic() || (online() && !lan.owner())) return;
    const Game before = g;
    elapsed = 0;
    animation.skip();
    g.advance();
    changed(before);
    lan.publish(g);
}

void Table::tick(float seconds) {
    simulate(seconds);
    if (page() == Page::Exercise) {
        lessonTick(seconds);
        return;
    }
    if (atTitle) return;
    const bool frozen = (!online() && overlay != Page::Board) || (replaying() && !running);
    if (!frozen) {
        cityClock += seconds * (replaying() ? rate : 1);
        buildTime = std::min(1.f, buildTime + seconds * (replaying() ? rate : 1) / 1.23f);
    }
    director.frame.upgrade = upgrading;
    director.frame.highQuality = highQuality;
    director.update(g, seconds, cityClock, std::clamp(elapsed / duration(), 0.f, 1.f), animation.value(1),
                    turnTime, buildPlot, buildTime, frozen);
    director.frame.wide = g.modern && !deciding() && !replaying();
    if (director.frame.wide) director.frame.view = director.rig.view({18, 18, 1000, 864});
    if (audio) {
        const auto& f = director.frame;
        const auto line = glm::normalize(f.view.eye - f.view.focus);
        const auto location = f.view.focus + line * 7.f;
        audio->position(location, line, f.driver);
    }
}
void Table::simulate(float seconds) {
    time += seconds;
    if (painted != page()) {
        painted = page();
        pageTime = 0;
    }
    flash = be::ui::countdown(flash, seconds);
    turnTime += seconds;
    pageTime += seconds;
    burst = be::ui::countdown(burst, seconds);
    landTime = be::ui::countdown(landTime, seconds);
    if (replaying()) {
        playbackTick(seconds);
        syncSound();
        return;
    }
    network();
    discovery(seconds);
    syncSound();
    if (online() && g.timed()) {
        decisionTime += seconds;
        const be::net::Decision request{g.decision, g.turn, 0, 45};
        if (lan.owner() && request.expired(decisionTime)) {
            const Game before = g;
            g.expire();
            changed(before);
            lan.publish(g);
            return;
        }
    }
    if (atTitle || (!online() && overlay != Page::Board)) return;
    const bool routine = smart && !g.inTransit() && g.current().bot &&
                         (g.phase == Phase::Walking || g.phase == Phase::Ready || g.phase == Phase::Rolling ||
                          g.phase == Phase::Trading || g.phase == Phase::Rolled);
    const float speed = g.pace == Pace::Fast ? 2.7f : g.pace == Pace::Normal ? 1.5f : 1.f;
    animation.speed(routine && !manual() ? std::max(3.f, speed) : speed);
    animation.advance(seconds);
    elapsed = animation.time();
    if (!animation.events.empty())
        for (const auto& e : animation.events.drain()) {
            if (e.payload.id == 4)
                sound(g.phase == Phase::Flying ? Cue::Boost : Cue::Join, .52f);
            else if (e.payload.id == 5)
                sound(Cue::Arrive, .72f);
            else
                sound(Cue::Land, e.payload.id == 1 ? .82f : .55f, e.payload.id == 1 ? .91f : 1.12f);
        }
    if (animation.done() && !(manual() && canStep())) advanceTurn();
}

bool Table::clickable() const {
    return buttons.hit(mouse.x, mouse.y).has_value() ||
           (page() == Page::Board && !replaying() && director.pick(g, {mouse.x, mouse.y}) >= 0);
}

void Table::click(Point at) {
    pointer(at);
    dragX = -1;
    if (page() == Page::Collection && Rect{167, 191, 607, 494}.contains(at)) {
        dragX = at.x;
        return;
    }
    if (replaying() && at.x >= 918 && at.x <= 1363 && at.y >= 752 && at.y <= 794) {
        scrub(at);
        return;
    }
    if (auto b = buttons.hit(at.x, at.y)) {
        act(b->action, b->value);
        return;
    }
    if (page() == Page::Board && !replaying() &&
        Rect{18, 18, director.frame.wide ? 1000.f : 864.f, 864}.contains(at)) {
        dragX = at.x;
        cityFocus(director.pick(g, {at.x, at.y}));
    }
}

void Table::scroll(int direction) {
    if (replaying()) {
        replayAction(MoveTape, -direction);
        return;
    }
    if (page() == Page::Board) {
        marketAction(CityZoom, -direction);
        return;
    }
    const auto here = page();
    int count = 0, rows = 1;
    if (here == Page::Assets) {
        count = g.propertyCount(self());
        rows = 7;
    }
    if (here == Page::History) {
        count = int(g.log.size());
        rows = 12;
    }
    if (here == Page::Lotto) {
        count = int(g.players[self()].tickets.size());
        rows = 3;
    }
    offset = std::clamp(offset + direction * rows, 0, std::max(0, (count - 1) / rows * rows));
    buttons.reset();
}

void Table::act(Action action, int value) {
    if (!gate(action)) return;
    if (firstTips && g.modern && page() != Page::Board && page() != Page::Menu && page() < Page::Switchboard &&
        page() != Page::Help && action != DeskTab)
        seenTips |= Flags{1} << currentTopic();
    if (action >= Couch || (action == Close && (page() >= Page::Switchboard || page() == Page::Help))) {
        buttons.reset();
        sound(Cue::Tap, .62f);
        familyAction(action, value);
        return;
    }
    if (page() == Page::Shelf && action != Close) show(Page::Board);
    if (action >= Travel) {
        buttons.reset();
        sound(Cue::Tap, .65f);
        travelAction(action, value);
        return;
    }
    if (action >= Store) {
        buttons.reset();
        sound(Cue::Tap, .7f);
        if (action >= MoveTape && action <= ReplayExit)
            replayAction(action, value);
        else
            marketAction(action, value);
        return;
    }
    if (replaying()) return;
    const auto before = g;
    auto command = [&](Order o) { return lan.sendOrder(g, o); };
    const auto here = page();
    bool dirty = false;
    buttons.reset();
    uiSound(action);
    switch (action) {
    case Quit: show(Page::Quit); return;
    case Resume:
        if (resumable) {
            atTitle = false;
            show(Page::Board);
            transfer();
        }
        return;
    case Home:
        if (!online()) {
            checkpoint();
            openMenu(g.phase != Phase::Over);
        }
        return;
    case Solo:
    case Multiplayer:
        couch = false;
        lanMenu = action == Multiplayer;
        roomAction(Rooms, 0);
        return;
    case Proceed:
        if (canStep() && (g.phase != Phase::Card || elapsed >= .6f)) advanceTurn();
        return;
    case Rooms:
    case Route:
    case Seats:
    case Race:
    case Host:
    case Join:
    case Local:
    case Launch:
    case Leave:
    case EditIP: roomAction(action, value); return;
    case Roll: dirty = command({Move::Roll}); break;
    case Buy: dirty = command({Move::Buy}); break;
    case Pass: dirty = command({Move::Pass}); break;
    case Unlock: dirty = command({Move::Unlock}); break;
    case Flip:
        if (g.current().bot && (!online() || lan.owner())) {
            if (elapsed >= .60f) advanceTurn();
            return;
        }
        if (!mine())
            spectatorCard = true;
        else
            dirty = elapsed >= .61f && command({Move::Flip});
        break;
    case Close:
        if (here == Page::Card && !mine()) {
            spectatorCard = true;
            return;
        }
        if (here == Page::Editor) {
            storeMap();
            show(Page::Room);
            break;
        }
        if (here == Page::Room) {
            if (!online()) lan.leave();
            show(Page::Board);
            break;
        }
        if (overlay != Page::Board) {
            if (here == Page::Reset && resetFromRoom)
                show(Page::Room);
            else if (here == Page::Help && !helpFromMenu)
                show(Page::Settings);
            else
                show(Page::Board);
        } else if (here == Page::Lotto)
            dirty = command({Move::LeaveLotto});
        else if (here == Page::Card)
            dirty = elapsed >= .61f && command({Move::Flip});
        break;
    case Market: show(Page::Stocks); break;
    case Properties: show(Page::Assets); break;
    case Lotto: show(Page::Lotto); break;
    case Options: show(Page::Settings); break;
    case Help:
        returnPage = overlay;
        fullGuide = atTitle;
        show(Page::Help);
        break;
    case History: show(Page::History); break;
    case Rank: show(Page::Ranking); break;
    case Reset:
        resetFromRoom = false;
        show(Page::Reset);
        break;
    case Forfeit: show(Page::Forfeit); break;
    case Confirm:
        if (here == Page::Quit) {
            stopping = true;
            return;
        }
        if (here == Page::Forfeit) {
            dirty = command({Move::Concede});
        } else if (here == Page::Reset || here == Page::Winner) {
            if (online()) {
                leaveRoom();
                return;
            }
            if (here == Page::Winner) {
                route = g.map;
                blueprint = g.layout;
                transitEnabled = g.traffic();
                routePlan = g.hasPlan() ? g.journey.map->plan : RoutePlan::standard(g.size());
                seats = g.count();
                sprint = g.race;
                mode = g.skills ? 2 : g.advanced ? 1 : 0;
                challenge = g.difficulty;
            }
            if (here == Page::Winner || !resetFromRoom) restoreSetup();
            newGame();
            return;
        }
        break;
    case Language:
        g.english = !g.english;
        dirty = true;
        break;
    case Mute:
        g.muted = !g.muted;
        syncSound();
        sound(Cue::Tap);
        dirty = true;
        break;
    case MusicLevel:
    case EffectLevel: {
        auto& level = action == MusicLevel ? musicLevel : effectLevel;
        level = std::clamp(level + value, 0, 10);
        syncSound();
        sound(Cue::Select, .88f, .86f + level * .04f);
        saveOptions();
        return;
    }
    case Speed:
        if (online() && !lan.owner()) return;
        g.pace = Pace((int(g.pace) + 1) % 4);
        dirty = true;
        break;
    case Inspect:
        selected = value;
        show(Page::Info);
        break;
    case SelectStock:
        stock = value;
        quantity = 1;
        break;
    case Fewer: quantity = std::max<Money>(1, quantity - increment); break;
    case More: quantity = std::min(maxShares, quantity + increment); break;
    case Step:
        increment = value;
        quantity = value;
        break;
    case All:
        quantity = std::max<Money>(1, value == 0 ? std::min(maxShares - g.players[self()].shares[stock],
                                                            g.players[self()].cash / g.market[stock].price())
                                                 : g.players[self()].shares[stock]);
        break;
    case BuyShares: dirty = command({Move::Trade, stock, quantity}); break;
    case SellShares: dirty = command({Move::Trade, stock, -quantity}); break;
    case Mortgage: dirty = command({Move::Mortgage, value}); break;
    case Sell:
        dirty = command({Move::Sell, value});
        scroll(0);
        break;
    case Number: {
        auto it = std::ranges::find(picks, value);
        if (it != picks.end())
            *it = 0;
        else if (auto slot = std::ranges::find(picks, 0); slot != picks.end())
            *slot = value;
        break;
    }
    case Pick: {
        std::minstd_rand rng(std::random_device{}());
        std::uniform_int_distribution<int> ball(1, 10);
        do {
            picks = {ball(rng), ball(rng), ball(rng)};
        } while (!validTicket(picks));
        break;
    }
    case Purchase:
        dirty = command({Move::Ticket, 0, 0, picks});
        if (dirty) {
            picks = {};
            offset = 0;
        }
        break;
    case Prev: scroll(-1); break;
    case Next: scroll(1); break;
    }
    if (dirty) {
        if (action == Mute || action == Language || action == Speed) saveOptions();
        changed(before);
        if (action != Mute && action != Language) lan.publish(g);
    }
}

void Table::primary() {
    if ((page() == Page::Board || page() == Page::Negotiation) && canStep())
        act(Proceed);
    else if (page() == Page::Result)
        act(Close);
    else if (page() == Page::Card)
        act(Flip);
    else if (page() == Page::Board && mine()) {
        if (g.phase == Phase::Ready)
            act(Roll);
        else if (g.canBuy())
            act(Buy);
    } else if (page() == Page::Lotto && validTicket(picks))
        act(Purchase);
}

void Table::key(SDL_Keycode k) {
    if (familyKey(k)) return;
    if (replaying()) {
        if (k == SDLK_C) {
            toggleCity();
            return;
        }
        if (k == SDLK_ESCAPE) replayAction(ReplayExit, 0);
        if (k == SDLK_SPACE) replayAction(Playback, 0);
        if (k == SDLK_RIGHT || k == SDLK_LEFT) replayAction(MoveTape, k == SDLK_RIGHT ? 1 : -1);
        if (k == SDLK_F) replayAction(ReplayRate, 0);
        return;
    }
    if (k == SDLK_F8 && (page() == Page::Board || page() == Page::Settings)) {
        act(Quality);
        return;
    }
    if (page() == Page::Menu) {
        menuKey(k);
        return;
    }
    if (page() == Page::Collection) {
        const int count = architecture ? 6 : 8;
        if (k == SDLK_LEFT || k == SDLK_RIGHT) {
            act(CollectionItem, (specimen + count + (k == SDLK_LEFT ? -1 : 1)) % count);
            return;
        }
        if (k == SDLK_TAB) {
            act(CollectionMode, architecture ? 0 : 1);
            return;
        }
        if (k == SDLK_W) {
            act(CollectionLight);
            return;
        }
        if (k != SDLK_ESCAPE) return;
    }
    if (page() == Page::Quit && k == SDLK_RETURN) {
        act(Confirm);
        return;
    }
    if (online() && k == SDLK_N && page() != Page::Room) {
        act(Rooms);
        return;
    }
    if (page() == Page::Room && k != SDLK_ESCAPE) {
        roomKey(k);
        return;
    }
    if (k == SDLK_TAB && page() == Page::Ranking) {
        act(Close);
        return;
    }
    if (page() == Page::Board && (k == SDLK_LEFT || k == SDLK_RIGHT)) {
        act(RotateCity, k == SDLK_LEFT ? -1 : 1);
        return;
    }
    if (page() == Page::Board) {
        if (k == SDLK_UP || k == SDLK_DOWN) {
            act(CityZoom, k == SDLK_UP ? 1 : -1);
            return;
        }
        if (k == SDLK_HOME) {
            act(OrbitHome);
            return;
        }
        if (k == SDLK_X) {
            act(FollowCity);
            return;
        }
        if (k == SDLK_W) {
            act(Daylight);
            return;
        }
    }
    if (page() == Page::Board && (g.on(Module::Transport) || g.on(Module::Districts)) && k == SDLK_Y &&
        !deciding()) {
        act(Travel);
        return;
    }
    if (page() == Page::Board && deciding() &&
        (k == SDLK_P || k == SDLK_SPACE || k == SDLK_RETURN || (k >= SDLK_1 && k <= SDLK_4))) {
        travelKey(k);
        return;
    }
    if (page() == Page::Auction && k == SDLK_P && g.canBid(self()) && !observer()) {
        act(AuctionBid, 0);
        return;
    }
    if (k == SDLK_ESCAPE) {
        if (page() == Page::Board)
            act(Options);
        else
            act(Close);
    } else if (k == SDLK_SPACE || k == SDLK_RETURN)
        primary();
    else if (k == SDLK_M)
        act(Mute);
    else if (k == SDLK_G)
        act(Language);
    else if (k == SDLK_F)
        act(Speed);
    else if (k == SDLK_LEFT || k == SDLK_RIGHT)
        scroll(k == SDLK_LEFT ? -1 : 1);
    else if (page() == Page::Board) {
        if (k == SDLK_V && !online()) act(Replay);
        if (k == SDLK_C) act(CityView);
        if (k == SDLK_I) act(SmartView);
        if (g.advanced && k == SDLK_B) act(Store);
        if (g.advanced && k == SDLK_T && mine() && g.phase == Phase::Ready) act(Barter);
        if (g.advanced && k == SDLK_D) act(Develop);
        if (k == SDLK_TAB) act(Rank);
        if (k == SDLK_H) act(History);
        if (k == SDLK_N) act(Rooms);
        if (k == SDLK_R && !online()) {
            route = g.map;
            blueprint = g.layout;
            transitEnabled = g.traffic();
            routePlan = g.hasPlan() ? g.journey.map->plan : RoutePlan::standard(g.size());
            mode = g.skills ? 2 : g.advanced ? 1 : 0;
            challenge = g.difficulty;
            seats = g.count();
            sprint = g.race;
            act(Reset);
        }
        if (!mine() || !g.canManage()) return;
        if (k == SDLK_A) act(Properties);
        if (k == SDLK_S) act(Market);
        if (k == SDLK_L) act(Lotto);
        if (k == SDLK_K) act(Unlock);
        if (k == SDLK_P) act(Pass);
    }
}

void Table::box(Rect b, float radius, Color color) {
    b.y += slide;
    const float s = std::round(std::min({radius, b.w / 2, b.h / 2}));
    if (s <= 1) {
        r.fill(b, color);
        return;
    }
    // Stretch the middle without distorting the antialiased corners.
    if (b.w > 2 * s) r.fill({b.x + s, b.y, b.w - 2 * s, b.h}, color);
    if (b.h > 2 * s) {
        r.fill({b.x, b.y + s, s, b.h - 2 * s}, color);
        r.fill({b.x + b.w - s, b.y + s, s, b.h - 2 * s}, color);
    }
    for (int i = 0; i < 4; ++i) {
        const float u = float(i % 2), v = float(i / 2);
        r.image("pieces", {b.x + u * (b.w - s), b.y + v * (b.h - s), s, s}, color, 0, false,
                Rect{u * 100, v * 100, 100, 100});
    }
}

void Table::frame(Rect b, float radius, Color fill, float depth, Color edge) {
    box({b.x, b.y, b.w, b.h + depth}, radius, edge);
    if (depth > 0)
        box({b.x + 3, b.y + 3 + depth, b.w - 6, b.h - 6}, radius - 3,
            {uint8_t(fill.r * .77f), uint8_t(fill.g * .74f), uint8_t(fill.b * .68f)});
    box({b.x + 3, b.y + 3, b.w - 6, b.h - 6}, radius - 3, fill);
}

void Table::icon(int id, float x, float y, float size, double tilt, Color tint) {
    y += slide;
    if (id == Orb || id == Car || id == Siren) {
        r.image(id == Orb   ? "orb"
                : id == Car ? "car"
                            : "alarm",
                {x - size / 2, y - size / 2, size, size}, tint, tilt);
        return;
    }
    if (id == Coin) {
        models.coin(r, {x, y}, size, float(tilt));
        return;
    }
    if (id == SpeedIcon && tint.r == 255 && tint.g == 255 && size > 33) tint = blue;
    r.image("pieces", {x - size / 2, y - size / 2, size, size}, tint, tilt, false,
            Rect{float(id % 8 * 200 + 2), float(id / 8 * 200 + 2), 196, 196});
}

void Table::face(int player, float x, float y, float size, double tilt) {
    models.token(r, g.actor(player), {x, y + slide}, size, float(tilt));
}

void Table::text(std::string_view str, float x, float y, int size, Color color, float align, float limit,
                 float tracking) {
    if (largeText && size >= 13) size = be::ui::fontSize(size, 1.18f, size + 5);
    be::TextStyle style{size, color, tracking};
    float w = r.measure(str, style).x;
    if (limit > 0 && w > limit) {
        style.size = std::max(9, int(size * limit / w));
        w = r.measure(str, style).x;
    }
    r.text(str, {std::round(x - align * w), std::round(y + slide - .51f * style.size)}, style);
}

bool Table::hot(Rect b) const {
    b.y += slide;
    return b.contains(mouse);
}
void Table::hit(Rect b, Action action, int value) {
    b.y += slide;
    buttons.add(b.x, b.y, b.w, b.h, {action, value});
}

void Table::button(Rect b, std::string_view label, Action action, Color fill, bool enabled, int value, int size) {
    if (enabled) hit(b, action, value);
    const bool over = enabled && hot(b);
    if (over) b.y -= 2;
    if (!enabled) fill = rgb(0xd0dbe1);
    frame(b, std::min(15.f, b.h * .32f), fill, over ? 6.f : 4.f, over ? blue : ink);
    const bool light = enabled && (fill.r < 60 || (fill.g < 105 && fill.b < 135));
    text(label, b.x + b.w / 2, b.y + b.h / 2 - 1, size,
         !enabled ? rgb(0x8394a0)
         : light  ? white
                  : ink,
         .5f, b.w - 15);
}

void Table::circleButton(float x, float y, int sprite, Action a, bool on) {
    const Rect b{x - 25, y - 25, 50, 50};
    const bool over = page() == Page::Board && hot(b);
    hit(b, a);
    icon(Dot, x, y + 3, 53, 0, navy);
    icon(Dot, x, y, 53, 0, on ? gold : over ? white : rgb(0x57839d));
    icon(Dot, x, y, 48, 0, on ? gold : over ? rgb(0x306483) : rgb(0x204663));
    icon(sprite, x, y, 30, 0, on ? ink : white);
}
} // namespace rich
