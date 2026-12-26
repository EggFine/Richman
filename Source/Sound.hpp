#pragma once

#include "Game.hpp"
#include "Audio/Mixer.hpp"
#include <array>
#include <glm/vec3.hpp>
#include <filesystem>
#include <optional>

namespace rich {

enum class Cue {
    Tap,
    Open,
    Back,
    Select,
    Join,
    Turn,
    Roll,
    Land,
    Step,
    Arrive,
    Flip,
    Ticket,
    Shuffle,
    Coin,
    Collect,
    Pay,
    Trade,
    Build,
    Upgrade,
    Shield,
    Jail,
    Key,
    Train,
    Ferry,
    Boost,
    Magic,
    Debt,
    Prize,
    Win,
    Loss,
    Count
};
enum class Score { Marina, Arcade, Express, Lagoon };
inline constexpr std::array<const char*, 4> themes{"Marina.ogg", "Arcade.ogg", "Express.ogg", "Lagoon.ogg"};

// A single playback path for the live device and the offline mix tests.
// No random game state is consumed by sound variation.
class Sound {
  public:
    explicit Sound(std::filesystem::path assets);
    be::audio::Mixer& mixer() { return mix; }
    void levels(int music, int effects, bool muted);
    void scene(Score score, bool subdued);
    void position(glm::vec3 listener, glm::vec3 towardListener, glm::vec3 actor);
    void flat() { spatial = false; }
    void play(Cue, float gain = 1, float pitch = 1, float delay = 0);
    void transition(const Game& before, const Game& after, int seat);
    std::optional<Score> score() const { return current; }
    static std::optional<Cue> eventSound(Event event, int map, Money amount);

  private:
    std::filesystem::path root;
    std::array<be::audio::Clip, size_t(Cue::Count)> clips;
    std::array<be::audio::Clip, size_t(Cue::Count)> mono;
    be::audio::Vec3 actorPoint{};
    bool spatial{};
    be::audio::Mixer mix; // Retains references to the clips above.
    std::optional<Score> current;
    be::audio::Sound loop{};
    int musicLevel = -1, effectsLevel = -1;
    bool silent{}, soft{};
    void setMusicLevel();
};
} // namespace rich
