#include "Sound.hpp"

#include <algorithm>
#include <utility>

namespace rich {
using be::audio::Bus;
namespace {
constexpr auto names = std::to_array<const char*>(
    {"Tap",  "Open",   "Back",    "Select", "Join",    "Turn",  "Roll",  "Land",  "Step",    "Arrive",
     "Flip", "Ticket", "Shuffle", "Coin",   "Collect", "Pay",   "Trade", "Build", "Upgrade", "Shield",
     "Jail", "Key",    "Train",   "Ferry",  "Boost",   "Magic", "Debt",  "Prize", "Win",     "Loss"});
static_assert(names.size() == size_t(Cue::Count));
} // namespace

Sound::Sound(std::filesystem::path assets) : root(std::move(assets)) {
    for (size_t i = 0; i < clips.size(); ++i)
        clips[i] = be::audio::loadClip(root / (std::string(names[i]) + ".wav"));
    for (Cue id : {Cue::Step, Cue::Arrive, Cue::Build, Cue::Upgrade, Cue::Land, Cue::Train, Cue::Ferry})
        mono[size_t(id)] = be::audio::mixdown(clips[size_t(id)]);
    levels(6, 8, false);
}

void Sound::setMusicLevel() {
    mix.volume(Bus::Music, musicLevel * .073f * (soft ? .42f : 1.f));
}

void Sound::levels(int music, int effects, bool muted) {
    if (musicLevel != music) {
        musicLevel = std::clamp(music, 0, 10);
        setMusicLevel();
    }
    if (effectsLevel != effects) {
        effectsLevel = std::clamp(effects, 0, 10);
        mix.volume(Bus::Effects, effectsLevel * .097f);
    }
    if (silent != muted) {
        silent = muted;
        mix.master(silent ? 0.f : 1.f);
    }
}

void Sound::scene(Score next, bool subdued) {
    if (soft != subdued) {
        soft = subdued;
        setMusicLevel();
    }
    if (current == next && mix.playing(loop)) return;
    // Queue the incoming decoder first. If all stream slots are still fading,
    // keep the outgoing loop and try again on the next update.
    const auto id = mix.stream(root / themes.at(size_t(next)), {.bus = Bus::Music,
                                                                .gain = next == Score::Express ? 1.28f : 1.f,
                                                                .loop = true,
                                                                .fadeIn = loop ? .86f : .32f,
                                                                .priority = 50});
    if (!id) return;
    if (loop) mix.stop(loop, .86f);
    loop = id;
    current = next;
}

void Sound::position(glm::vec3 location, glm::vec3 line, glm::vec3 actor) {
    spatial = true;
    actorPoint = {actor.x, actor.y, actor.z};
    mix.listener({.position = {location.x, location.y, location.z}, .forward = {-line.x, -line.y, -line.z}});
}

void Sound::play(Cue id, float gain, float pitch, float delay) {
    if (silent || effectsLevel == 0) return;
    const int priority = id == Cue::Win || id == Cue::Loss || id == Cue::Prize ? 20 : id == Cue::Step ? 0 : 4;
    const bool placed = spatial && !mono.at(size_t(id)).samples.empty();
    mix.play({.clip = placed ? &mono.at(size_t(id)) : &clips.at(size_t(id)),
              .bus = Bus::Effects,
              .gain = gain,
              .pitch = pitch,
              .delay = delay,
              .priority = priority,
              .placed = placed,
              .position = actorPoint,
              .near = 6.5f,
              .far = 34.f});
}

std::optional<Cue> Sound::eventSound(Event e, int map, Money value) {
    switch (e) {
    case Event::RouteChosen: return value ? Cue::Ticket : Cue::Select;
    case Event::TicketIssued:
    case Event::Loaded: return Cue::Ticket;
    case Event::Depart: return Cue::Boost;
    case Event::NextPort: return Cue::Arrive;
    case Event::Delivered:
    case Event::Commission: return Cue::Collect;
    case Event::Expired: return Cue::Pay;
    case Event::Licensed: return Cue::Prize;
    case Event::Tender: return Cue::Open;
    case Event::TransitNews:
    case Event::Rescued:
    case Event::Extension: return Cue::Magic;
    case Event::BidWon:
    case Event::Zoned:
    case Event::Takeover:
    case Event::Buy: return Cue::Build;
    case Event::AuctionOpened:
    case Event::Countered:
    case Event::Proposed: return Cue::Open;
    case Event::Accepted:
    case Event::BoughtItem: return Cue::Trade;
    case Event::Declined:
    case Event::Unsold: return Cue::Back;
    case Event::Income:
    case Event::Perk: return Cue::Coin;
    case Event::Guided:
    case Event::Placed:
    case Event::News: return Cue::Magic;
    case Event::Stopped:
    case Event::Closed: return Cue::Land;
    case Event::Discounted: return Cue::Shield;
    case Event::Upgrade:
    case Event::Renovate: return Cue::Upgrade;
    case Event::Pass:
    case Event::Skip: return Cue::Back;
    case Event::Rent:
    case Event::Toll:
    case Event::Redeem: return Cue::Pay;
    case Event::Free:
    case Event::Park:
    case Event::Visit: return Cue::Select;
    case Event::Arrest: return Cue::Jail;
    case Event::Key:
    case Event::UsedKey: return Cue::Key;
    case Event::TicketBought: return Cue::Ticket;
    case Event::Prize:
    case Event::Payout: return Cue::Prize;
    case Event::Draw: return Cue::Shuffle;
    case Event::Card: return Cue::Flip;
    case Event::Travel:
    case Event::Pot: return Cue::Magic;
    case Event::Salary: return Cue::Collect;
    case Event::Cash:
    case Event::Interest:
    case Event::Mortgage:
    case Event::Sale:
        if (!value) return Cue::Select;
        return value < 0 ? Cue::Pay : value >= 1000 ? Cue::Collect : Cue::Coin;
    case Event::StockBuy:
    case Event::StockSell:
    case Event::Portfolio: return Cue::Trade;
    case Event::Debt: return Cue::Debt;
    case Event::Cleared: return Cue::Join;
    case Event::Out: return Cue::Loss;
    case Event::Express: return map == 2 ? Cue::Ferry : Cue::Train;
    case Event::Block:
    case Event::Shield: return Cue::Shield;
    case Event::Boost: return Cue::Boost;
    case Event::Start:
    case Event::Roll:
    case Event::Limit:
    case Event::Stayed: return {};
    }
    return {};
}

void Sound::transition(const Game& old, const Game& g, int seat) {
    if (old.phase != g.phase && g.phase == Phase::Over) {
        play(g.champion == seat ? Cue::Win : Cue::Loss, .91f);
        return;
    }
    if (old.turn != g.turn) {
        const bool draw = old.day != g.day && g.untilDraw == 7 && !old.players[seat].tickets.empty();
        if (draw) play(g.players[seat].cash > old.players[seat].cash ? Cue::Prize : Cue::Shuffle);
        play(Cue::Turn, g.turn == seat ? .92f : .55f, g.turn == seat ? 1.f : .85f, draw ? .68f : 0.f);
        return;
    }
    if (old.phase != g.phase) {
        if (g.phase == Phase::Rolling) {
            const float pitch = g.pace == Pace::Fast ? 1.55f : g.pace == Pace::Normal ? 1.2f : 1.f;
            play(Cue::Roll, .71f, pitch);
            return;
        }
        if (g.phase == Phase::Rolled) {
            play(Cue::Select, .68f, 1.08f);
            return;
        }
        if (g.phase == Phase::Lottery) {
            play(Cue::Open);
            return;
        }
        if (g.phase == Phase::Debt) {
            play(Cue::Debt);
            return;
        }
    }
    if (g.inTransit() && old.phase != g.phase) {
        play(g.phase == Phase::Flying       ? Cue::Boost
             : g.journey.ride == Ride::Boat ? Cue::Ferry
                                            : Cue::Train,
             .82f);
        return;
    }
    if (old.phase == Phase::Walking && old.position() != g.position()) {
        if (g.phase == Phase::Arrived)
            play(Cue::Arrive, .78f);
        else
            play(Cue::Step, .74f, .96f + .035f * (g.steps % 4));
    }
    // Do not replay an unchanged entry when the host sends a settings update,
    // or when the player lands exactly on Start after collecting a salary.
    const auto& last = g.log.back();
    if (old.current().cash == g.current().cash && old.log.size() == g.log.size() &&
        old.log.back().type == last.type && old.log.back().index == last.index &&
        old.log.back().amount == last.amount && old.log.back().day == last.day &&
        old.log.back().player == last.player)
        return;
    if (old.phase == Phase::Walking && g.position() != 0) return;
    if (last.type == Event::Rent && g.players[seat].cash > old.players[seat].cash) {
        play(Cue::Collect);
        return;
    }
    if (auto cue = eventSound(last.type, g.map, last.amount)) {
        const float pitch = last.type == Event::StockSell ? .84f : 1.f;
        play(*cue, 1, pitch);
    }
}
} // namespace rich
