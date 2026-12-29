#include "Table.hpp"
#include <algorithm>
#include <cmath>

namespace rich {
using enum Action;
void Table::restartClock() {
    using namespace be::animation;
    elapsed = 0;
    const float end = duration();
    Timeline clip;
    clip.tween(0, 0, 1, end);
    if (g.phase == Phase::Rolling) clip.at(.47f * end, 3).at(.61f * end, 1).at(.87f * end, 2);
    if (g.phase == Phase::Walking) clip.parallel(Timeline{}.tween(1, 0, 1, end * .87f, Ease::Smooth));
    if (g.phase == Phase::Offer || g.phase == Phase::Deal)
        clip.parallel(Timeline{}.tween(2, 18, 0, .17f, Ease::OutCubic));
    if (g.phase == Phase::Ending && g.log.back().type == Event::BidWon)
        clip.parallel(Timeline{}.wait(.08f).tween(3, 0, 1, .48f, Ease::OutBack));
    if (manual() && canStep()) clip.waitForInput();
    animation.play(std::move(clip));
}

void Table::remember() {
    if (replaying() || atTitle || tapeFull) return;
    auto state = g.save(true);
    if (state == tape.latest()) return;
    const auto kind = static_cast<uint32_t>(g.log.back().type);
    const auto ms = uint32_t(std::clamp(duration(), .25f, 2.5f) * 1000);
    if (!tape.append(state, {kind, ms})) tapeFull = true;
}
void Table::saveReplay() {
    if (file.empty() || online() || replaying() || tape.size() < 2 || atTitle) return;
    be::writeFileReplacing(file.parent_path() / "game.replay", tape.encode());
}
void Table::loadReplay() {
    if (file.empty()) return;
    try {
        auto path = file.parent_path() / "game.replay";
        if (!fs::exists(path)) return;
        auto data = be::Replay::decode(be::readFile(path, be::Replay::MaxBytes));
        if (data && data->size()) {
            auto state = Game::load(data->latest(), true);
            if (state && state->save(true) == g.save(true)) tape = std::move(*data);
        }
    } catch (const std::exception&) { /* A broken replay does not invalidate the save. */
    }
}

void Table::archiveRoom() {
    if (!soloTape) return;
    if (tape.size() > 1) {
        lanTape = std::move(tape);
        if (!file.empty()) try {
                // Persist only the public frames. A reconnect token never enters a tape.
                be::writeFileReplacing(file.parent_path() / "lan.replay",
                                       char('1' + recordedSeat) + lanTape.encode());
            } catch (const std::exception&) {
                saveFailed = true;
            }
        replaySeat = recordedSeat;
    }
    tape = std::move(*soloTape);
    soloTape.reset();
    tapeFull = soloFull;
}
void Table::loadRoomReplay() {
    if (file.empty() || lanTape.size() > 1) return;
    try {
        const auto path = file.parent_path() / "lan.replay";
        if (!fs::exists(path)) return;
        auto data = be::readFile(path, be::Replay::MaxBytes + 1);
        if (data.empty() || data[0] < '0' || data[0] > '8') return;
        auto recording = be::Replay::decode(std::string_view(data).substr(1));
        if (!recording || recording->size() < 2) return;
        auto match = Game::load(recording->latest(), true);
        if (!match || data[0] - '1' >= match->count()) return;
        replaySeat = data[0] - '1';
        lanTape = std::move(*recording);
    } catch (const std::exception&) {
    }
}

void Table::restoreFrame(size_t index, bool animate) {
    if (index >= tape.size() || !live) return;
    auto next = Game::load(tape.frame(index), true);
    if (!next || (replayLan ? (replaySeat >= next->count() ||
                               (animate && (g.count() != next->count() || g.map != next->map)))
                            : (next->count() != live->count() || next->map != live->map))) {
        running = false;
        return;
    }
    next->english = live->english;
    next->muted = live->muted;
    if (animate && audio) audio->transition(g, *next, self());
    buildTime = 1;
    if (animate)
        for (int i = 0; i < next->size(); ++i)
            if (next->deeds[i].owner >= 0 &&
                (g.deeds[i].owner != next->deeds[i].owner || g.deeds[i].level < next->deeds[i].level ||
                 g.deeds[i].use != next->deeds[i].use)) {
                buildTime = 0;
                upgrading = g.deeds[i].owner == next->deeds[i].owner && g.deeds[i].level < next->deeds[i].level;
                buildPlot = i;
            }
    if (g.turn != next->turn) turnTime = 0;
    director.selected = -1;
    cursor = index;
    g = std::move(*next);
    restartClock();
    buttons.reset();
    flash = burst = landTime = 0;
    if (!animate) {
        animation.seek(duration());
        elapsed = animation.time();
    } else if (g.phase == Phase::Ending && g.log.back().type == Event::BidWon) {
        burstTile = g.position();
        burst = 1;
    }
    towards = 0;
}
void Table::replayAction(Action a, int v) {
    if (a == Replay || a == NetworkReplay) {
        if (replaying() || connected() || (a == NetworkReplay ? lanTape : tape).size() < 2) return;
        replayLan = a == NetworkReplay;
        if (replayLan) std::swap(lanTape, tape);
        live = g;
        replayTitle = atTitle;
        atTitle = false;
        liveClock = std::move(animation);
        show(Page::Board);
        running = true;
        rate = 1;
        restoreFrame(0, false);
        return;
    }
    if (!live) return;
    if (a == ReplayExit) {
        g = std::move(*live);
        live.reset();
        atTitle = replayTitle;
        running = false;
        if (replayLan) std::swap(lanTape, tape);
        replayLan = false;
        animation = std::move(liveClock);
        buildTime = 1;
        director.selected = -1;
        elapsed = animation.time();
        flash = burst = landTime = 0;
        show(Page::Board);
        return;
    }
    if (a == Playback) {
        if (cursor + 1 == tape.size()) {
            restoreFrame(0, false);
            running = true;
        } else
            running = !running;
    } else if (a == ReplayRate)
        rate = rate >= 4 ? .5f : rate * 2;
    else if (a == MoveTape) {
        running = false;
        const int pos = v >= 1000 ? v - 1000 : int(cursor) + v;
        restoreFrame(size_t(std::clamp(pos, 0, int(tape.size()) - 1)), false);
    }
}
void Table::playbackTick(float dt) {
    if (!running) return;
    towards += dt * rate;
    animation.advance(dt * rate);
    elapsed = animation.time();
    if (cursor + 1 >= tape.size()) {
        running = false;
        return;
    }
    if (towards * 1000 >= tape.mark(cursor).milliseconds) restoreFrame(cursor + 1, true);
}
void Table::scrub(Point at) {
    if (page() == Page::Collection && dragX >= 0) {
        azimuth += (at.x - dragX) * .011f;
        dragX = at.x;
        return;
    }
    if (cityMode && page() == Page::Board && dragX >= 0 && !replaying()) {
        director.selected = -1;
        director.rig.goal.yaw += (dragX - at.x) * .008f;
        dragX = at.x;
        return;
    }
    if (replaying() && at.x >= 918 && at.x <= 1363 && at.y >= 752 && at.y <= 794) {
        running = false;
        restoreFrame(size_t(be::ui::sliderValue((at.x - 927) / 423, 0, int(tape.size()) - 1, 1)), false);
    }
}
void Table::playbackBar() {
    buttons.reset();
    frame({901, 670, 476, 209}, 19, ink, 4);
    text(tr("对局回放", "Replay"), 922, 701, 21, gold, 0);
    text(number(cursor + 1) + " / " + number(tape.size()), 1348, 699, 18, white, 1);
    text(caption(g.log.back()), 922, 735, 17, white, 0, 430);
    const float fraction = float(cursor) / float(tape.size() - 1);
    box({927, 769, 423, 8}, 4, grey);
    if (fraction > .02f) box({927, 769, 423 * fraction, 8}, 4, gold);
    icon(Dot, 927 + 423 * fraction, 773, 20, 0, gold);
    hit({918, 752, 445, 42}, MoveTape,
        1000 + be::ui::sliderValue((mouse.x - 927) / 423, 0, int(tape.size()) - 1, 1));
    button({920, 808, 53, 43}, "<", MoveTape, ice, cursor > 0, -1);
    button({980, 808, 109, 43}, running ? tr("暂停", "Pause") : tr("播放", "Play"), Playback, gold, true, 0, 17);
    button({1096, 808, 53, 43}, ">", MoveTape, ice, cursor + 1 < tape.size(), 1);
    button({1156, 808, 81, 43}, rate < 1 ? "0.5×" : number(int(rate)) + "×", ReplayRate, ice, true, 0, 17);
    button({1244, 808, 109, 43}, tr("退出", "Exit"), ReplayExit, white, true, 0, 17);
    if (cityMode) return;
    box({293, 692, 314, 57}, 18, ink);
    text(tr("回放  第 ", "Replay   Day ") + number(g.day) + tr(" 天   ", "   ") + name(g.turn), 450, 719, 20,
         white);
}
} // namespace rich
