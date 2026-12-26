#include "Sound.hpp"
#include "Platform/Paths.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace rich;
namespace {
void check(bool yes, const char* message) {
    if (!yes) throw std::runtime_error(message);
}

float render(Sound& audio, int frames) {
    auto& mixer = audio.mixer();
    std::array<float, 2048> block;
    float peak = 0;
    while (frames > 0) {
        const int n = std::min(frames, 1024);
        mixer.feed();
        mixer.render(block.data(), n);
        for (int i = 0; i < 2 * n; ++i) {
            check(std::isfinite(block[i]) && std::abs(block[i]) < 1, "invalid stereo sample");
            peak = std::max(peak, std::abs(block[i]));
        }
        frames -= n;
    }
    return peak;
}

void loops(const std::filesystem::path& assets) {
    Sound audio(assets);
    for (size_t i = 0; i < themes.size(); ++i) {
        const auto track = Score(i);
        const be::audio::VorbisFile file(assets / themes[i]);
        check(file.rate() == 48000 && file.frames() > 48000 * 30 && file.channels() == 2,
              "unexpected music file");
        audio.scene(track, false);
        check(render(audio, 12000) > .003f, "silent transition");
        check(audio.mixer().stats().playing == (i ? 2 : 1), "crossfade overlap");
        audio.scene(track, false);
        render(audio, int(file.frames()) - 24000);
        check(audio.mixer().stats().playing == 1, "same theme restarted or outgoing theme did not stop");
        check(render(audio, 12000) > .003f && render(audio, 12000) > .003f, "silent music loop");
        check(audio.mixer().stats().playing == 1, "loop stopped");
        std::cout << themes[i] << " looped at " << file.frames() << " samples\n";
    }
    const auto stats = audio.mixer().stats();
    check(stats.starved == 0 && stats.refused == 0, "missed streamed samples");
    audio.levels(6, 8, true);
    render(audio, 30000);
    check(render(audio, 12000) < .0001f, "master mute");
    audio.levels(6, 8, false);
    check(render(audio, 20000) > .01f, "music after unmute");
    audio.levels(0, 8, false);
    render(audio, 24000);
    check(render(audio, 12000) < .0001f, "music mute");
    audio.play(Cue::Collect);
    check(render(audio, 20000) > .01f, "effect muted along with music");
}

void effects(const std::filesystem::path& assets) {
    Sound audio(assets);
    for (int i = 0; i < int(Cue::Count); ++i) {
        audio.play(Cue(i));
        check(render(audio, 48000) > .008f, "empty cue");
        render(audio, 2 * 48000);
    }
    audio.levels(10, 0, false);
    audio.play(Cue::Win);
    check(render(audio, 24000) < .0001f, "effect mute");
    audio.levels(6, 8, false);
    audio.play(Cue::Flip);
    audio.play(Cue::Build);
    render(audio, 1024);
    check(audio.mixer().stats().playing == 2, "sound effects should overlap");
    render(audio, 48000);
    auto before = Game(19), after = before;
    check(after.roll(), "roll");
    audio.transition(before, after, 0);
    check(render(audio, 30000) > .01f, "dice cue");
    render(audio, 48000);
    audio.transition(after, after, 0);
    check(render(audio, 12000) < .0001f, "unrelated refresh played a cue");
    Game offer(7);
    offer.phase = Phase::Offer;
    offer.players[0].space = 1;
    auto purchase = offer;
    check(purchase.trade(0, 1), "trade while considering property");
    audio.transition(offer, purchase, 0);
    check(render(audio, 32000) > .01f, "trade audio on offer");
    check(Sound::eventSound(Event::Express, 1, 0) == Cue::Train, "train");
    check(Sound::eventSound(Event::Express, 2, 0) == Cue::Ferry, "ferry");
    check(Sound::eventSound(Event::Arrest, 0, 0) == Cue::Jail, "arrest");
    check(Sound::eventSound(Event::Cash, 0, -10) == Cue::Pay, "pay");
    check(Sound::eventSound(Event::Cash, 0, 100) == Cue::Coin, "coins");
    check(Sound::eventSound(Event::Prize, 0, 100) == Cue::Prize, "prize");
    check(Sound::eventSound(Event::Block, 1, 100) == Cue::Shield, "shield");
}
} // namespace
int main() try {
    const auto assets = be::basePath() / "Assets";
    effects(assets);
    loops(assets);
    std::cout << int(Cue::Count) << " cues, 4 themes, mute and crossfade passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
