#include "Table.hpp"
#include "Audio/Output.hpp"
#include "Platform/Input.hpp"
#include "Platform/SharedPads.hpp"
#include "Narration.hpp"
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <stdexcept>

namespace {
using namespace rich;
using Clock = std::chrono::steady_clock;

be::Extent initialSize() {
    SDL_Rect area{};
    if (!SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &area)) return {1260, 810};
    const int unit = std::clamp(std::min((area.w - 60) / 14, (area.h - 90) / 9), 46, 115);
    return {14 * unit, 9 * unit};
}

void run(Table& table, be::Window& window, be::Renderer2D& renderer) {
    std::unique_ptr<SDL_Cursor, decltype(&SDL_DestroyCursor)> hand(
        SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_POINTER), SDL_DestroyCursor);
    be::SharedPads pads;
    Narration voice;
    bool writing = false;
    int epoch = table.inputRound();
    auto last = Clock::now();
    table.draw();
    renderer.present();
    window.show();
    while (!table.quitting()) {
        const auto start = Clock::now();
        SDL_Event event;
        while (window.pollEvent(event)) {
            if (epoch != table.inputRound()) {
                pads.handOff();
                epoch = table.inputRound();
            }
            if (auto nav = pads.read(event); nav != be::Navigation::None) table.navigate(nav);
            switch (event.type) {
            case SDL_EVENT_TEXT_INPUT: table.enterText(event.text.text); break;
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED: return;
            case SDL_EVENT_KEY_DOWN:
                if (be::fullscreenShortcut(event.key))
                    window.toggleFullscreen();
                else if (!event.key.repeat)
                    table.key(event.key.key);
                break;
            case SDL_EVENT_MOUSE_MOTION:
                table.pointer(renderer.fromWindow(event.motion.x, event.motion.y));
                if (event.motion.state & SDL_BUTTON_RMASK) {
                    const auto current = renderer.fromWindow(event.motion.x, event.motion.y);
                    const auto previous = renderer.fromWindow(event.motion.x - event.motion.xrel,
                                                              event.motion.y - event.motion.yrel);
                    table.pan({current.x - previous.x, current.y - previous.y});
                }
                if (event.motion.state & SDL_BUTTON_LMASK)
                    table.scrub(renderer.fromWindow(event.motion.x, event.motion.y));
                break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                if (event.button.button == SDL_BUTTON_LEFT)
                    table.click(renderer.fromWindow(event.button.x, event.button.y));
                break;
            case SDL_EVENT_MOUSE_WHEEL:
                if (be::wheelY(event.wheel)) table.scroll(be::wheelY(event.wheel) > 0 ? -1 : 1);
                break;
            case SDL_EVENT_WINDOW_MOUSE_LEAVE: table.pointer({-1, -1}); break;
            default: break;
            }
        }
        if (writing != table.acceptsName()) {
            writing = !writing;
            if (writing)
                SDL_StartTextInput(window.handle());
            else
                SDL_StopTextInput(window.handle());
        }
        if (window.isMinimized()) {
            if (table.connected()) table.tick(.05f);
            SDL_Delay(table.connected() ? 50 : 100);
            last = Clock::now();
            continue;
        }
        table.tick(std::min(.1f, std::chrono::duration<float>(start - last).count()));
        last = start;
        table.draw();
        voice.update(table.readAloud());
        auto cursor = table.clickable() && hand ? hand.get() : SDL_GetDefaultCursor();
        if (SDL_GetCursor() != cursor) SDL_SetCursor(cursor);
        renderer.present();
        const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start).count();
        if (ns < 16666667) SDL_DelayNS(Uint64(16666667 - ns));
    }
}
} // namespace

int main(int argc, char** argv) {
    bool smoke = false, citySmoke = false, guideSmoke = false, guest = false, failed = false, hasSave = false;
    try {
        fs::path screenshot, file;
        for (int i = 1; i < argc; ++i) {
            const std::string_view arg(argv[i]);
            if (arg == "--smoke-test" || arg == "--smoke-city" || arg == "--smoke-guide") {
                citySmoke = arg == "--smoke-city";
                guideSmoke = arg == "--smoke-guide";
                smoke = true;
                if (i + 1 < argc) screenshot = be::fromUtf8(argv[++i]);
            } else if (arg == "--guest")
                guest = true;
            else
                throw std::runtime_error(
                    "Richman [--guest] [--smoke-test|--smoke-city [image.png]|--smoke-guide [image.png]]");
        }
        be::VideoSystem video;
        be::Window window("大富翁  |  RICHMAN", smoke ? canvas : initialSize());
        be::Renderer2D renderer(window, canvas);
        Sound audio(be::basePath() / "Assets");
        be::audio::Output output(audio.mixer());
        Game game(smoke ? 1 : std::random_device{}());
        if (citySmoke) {
            game = Game(90, 3, 8, 1, true, true, true);
            Family profile;
            profile.flags = Switches::all;
            profile.goal = Goal::Season;
            if (!game.configure(profile)) throw std::runtime_error("Cannot prepare city");
            game.day = 13;
            game.deeds[1] = {0, 1, false, Use::Shop};
            game.deeds[9] = {1, 2, false, Use::Factory};
            game.deeds[17] = {2, 4, false, Use::Landmark};
            game.deeds[23] = {3, 3, false, Use::Hotel};
            game.deeds[39] = {4, 5, false, Use::Bank};
            for (int i = 1; i < game.count(); ++i) game.players[i].space = 7 * i;
            hasSave = true;
        }
        if (!guest && !smoke) {
            try {
                file = be::prefPath("Richman") / "game.sav";
                if (fs::exists(file)) {
                    const auto bytes = be::readFile(file, 512 * 1024);
                    if (auto saved = Game::load(bytes)) {
                        game = std::move(*saved);
                        hasSave = game.phase != Phase::Over;
                    } else {
                        // Keep the failed save available for recovery before starting again.
                        const auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
                        be::writeFileReplacing(file.parent_path() / ("damaged-" + std::to_string(stamp) + ".sav"),
                                               bytes);
                        failed = true;
                    }
                }
            } catch (const std::exception&) {
                file.clear();
                failed = true;
            }
        }
        Table table(renderer, std::move(game), file, output.available() ? &audio : nullptr);
        table.openMenu(hasSave);
        if (failed) table.warn();
        if (smoke) {
            if (guideSmoke) {
                table.key(SDLK_F2);
                table.tick(.4f);
                table.key(SDLK_SPACE);
                table.tick(.86f);
                if (table.page() != Page::Exercise) throw std::runtime_error("Guide unavailable");
            }
            if (citySmoke) {
                table.key(SDLK_RETURN);
                table.tick(3);
                if (table.page() != Page::Board) throw std::runtime_error("City view is unavailable");
            }
            table.draw();
            if (!screenshot.empty()) renderer.capture(screenshot);
            renderer.present();
        } else
            run(table, window, renderer);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        if (!smoke) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Richman", e.what(), nullptr);
        return 1;
    }
}
