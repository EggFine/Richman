#include "Table.hpp"
#include <algorithm>
#include <cmath>

namespace rich {
using enum Action;

void Table::openMenu(bool hasSave) {
    if (!menuLoaded) {
        const auto root = be::basePath() / "Assets";
        r.loadImage("coast", root / "Seaside.png");
        menuLoaded = true;
        accessPrefs(false);
        loadReplay();
        loadRoomReplay();
        if (!file.empty()) {
            try {
                const auto view = file.parent_path() / "view.txt";
                if (fs::exists(view)) {
                    const auto pref = be::readFile(view, 8);
                    initialCamera = pref.starts_with("Free")                            ? 1
                                    : pref.starts_with("Map") || pref.starts_with("2D") ? 2
                                                                                        : 0;
                    highQuality = pref.ends_with(" HQ");
                }
            } catch (const std::exception&) {
                saveFailed = true;
            }
        }
        if (!file.empty()) {
            try {
                const auto path = file.parent_path() / "settings.txt";
                if (fs::exists(path)) {
                    const auto prefs = be::readFile(path, 32);
                    if ((prefs.size() == 3 || prefs.size() == 7) && (prefs[0] == '0' || prefs[0] == '1') &&
                        (prefs[1] == '0' || prefs[1] == '1') && prefs[2] >= '0' && prefs[2] <= '3') {
                        g.english = prefs[0] == '1';
                        g.muted = prefs[1] == '1';
                        g.pace = Pace(prefs[2] - '0');
                        const auto readLevel = [&](size_t index, int fallback) {
                            if (prefs.size() != 7 || prefs[index] < '0' || prefs[index] > '1' ||
                                prefs[index + 1] < '0' || prefs[index + 1] > '9')
                                return fallback;
                            int v = (prefs[index] - '0') * 10 + prefs[index + 1] - '0';
                            return v <= 10 ? v : fallback;
                        };
                        musicLevel = readLevel(3, 6);
                        effectLevel = readLevel(5, 8);
                    }
                }
            } catch (const std::exception&) {
                saveFailed = true;
            }
        }
    }
    cameraMode(initialCamera);
    resumable = hasSave;
    atTitle = true;
    choice = -1;
    show(Page::Board);
    syncSound();
}

void Table::saveOptions() {
    if (solo) {
        solo->english = g.english;
        solo->muted = g.muted;
    }
    if (file.empty()) return;
    try {
        const std::string prefs{
            char('0' + g.english),       char('0' + g.muted),         char('0' + int(solo ? solo->pace : g.pace)),
            char('0' + musicLevel / 10), char('0' + musicLevel % 10), char('0' + effectLevel / 10),
            char('0' + effectLevel % 10)};
        be::writeFileReplacing(file.parent_path() / "settings.txt", prefs);
    } catch (const std::exception&) {
        saveFailed = true;
    }
}

void Table::newGame() {
    Game fresh(std::random_device{}(), route, seats, 1, sprint, mode > 0, mode == 2);
    if (!blueprint.empty()) fresh.setLayout(blueprint);
    tape = {};
    tapeFull = false;
    fresh.difficulty = challenge;
    if (familySetup) {
        if (!fresh.configure(settings, routePlan)) {
            saveFailed = true;
            return;
        }
        for (int i = 1; i < seats; ++i) fresh.players[i].bot = computer[i];
    } else if (mode > 0 && transitEnabled)
        fresh.enableTraffic(routePlan);
    fresh.english = g.english;
    fresh.muted = g.muted;
    fresh.pace = g.pace;
    g = std::move(fresh);
    atTitle = false;
    resumable = true;
    resetView();
    remember();
    checkpoint();
    announce();
    transfer();
}

void Table::startSession() {
    fromTitle = atTitle;
    recordedSeat = observer() ? -1 : self();
    soloFull = tapeFull;
    soloTape = std::move(tape);
    tape = {};
    tapeFull = false;
    atTitle = false;
    resetView();
    remember();
}

void Table::menuKey(SDL_Keycode k) {
    if (k == SDLK_B) {
        act(OpenCollection);
        return;
    }
    if (k == SDLK_V) {
        act(Replay);
        return;
    }
    if (k == SDLK_J) {
        act(NetworkReplay);
        return;
    }
    constexpr Action actions[]{Resume, Solo, Multiplayer, Help, Options, Quit};
    const int first = resumable ? 0 : 1;
    if (k == SDLK_UP || k == SDLK_LEFT || k == SDLK_DOWN || k == SDLK_RIGHT || k == SDLK_TAB) {
        const int direction = (k == SDLK_UP || k == SDLK_LEFT) ? -1 : 1;
        choice = choice < first ? first : be::ui::wrapFocus(choice, direction, first, 6);
        mouse = {-1, -1};
        sound(Cue::Select, .65f);
    } else if (k == SDLK_RETURN || k == SDLK_SPACE || k == SDLK_KP_ENTER)
        act(actions[std::max(first, choice)]);
    else if (k == SDLK_N)
        act(Multiplayer);
    else if (k == SDLK_ESCAPE)
        act(Quit);
    else if (k == SDLK_M)
        act(Mute);
    else if (k == SDLK_G)
        act(Language);
    else if (k == SDLK_F)
        act(Speed);
}

void Table::menu() {
    r.image("coast", {0, 0, 1400, 900});
    const float lift = 3 * std::sin(time * 1.7f);
    const float titleTop = (resumable ? 34.f : 57.f) + lift;
    r.image("title", {45, titleTop, 544, 280});
    for (int i = 0; i < 12; ++i) {
        constexpr Point glints[]{{96, 173},   {526, 83},   {288, 52},  {515, 223}, {116, 279}, {734, 524},
                                 {1256, 625}, {1065, 765}, {910, 259}, {615, 516}, {522, 411}, {1310, 362}};
        const float v = std::sin(time * 2.1f + i * 4.7f);
        if (v > 0) icon(Spark, glints[i].x, glints[i].y, (i < 5 ? 30.f : 21.f) * v, time * 12);
    }
    const bool active = page() == Page::Menu;
    const auto control = [&](Rect b, Action a, int index, std::string_view label, Color fill, int symbol,
                             bool compact = false) {
        const bool focus = active && (hot(b) || choice == index);
        hit(b, a);
        const float y = b.y;
        if (focus) b.y -= 4;
        const float middle = b.y + b.h * .5f;
        const bool bright = fill.r < 80;
        box({b.x + 2, y + 10, b.w, b.h + 5}, compact ? 23.f : 30.f, rgb(0x045077, 83));
        frame(b, compact ? 22.f : 29.f, fill, focus ? 10.f : 7.f, focus ? white : ink);
        box({b.x + 22, b.y + 5, b.w - 44, 4}, 2, rgb(0xffffff, 122));
        if (a == Solo)
            r.image("brand", {b.x + 18, middle - 30, 60, 60}, {}, focus ? -11 : 0);
        else if (a == Resume)
            face(0, b.x + 47, middle, 73);
        else if (a == Multiplayer) {
            face(1, b.x + 61, middle, 54);
            face(0, b.x + 33, middle + 2, 56);
        } else
            icon(symbol, b.x + 38, middle, 33, 0, symbol == Gear ? blue : white);
        if (compact) {
            text(label, b.x + b.w * .60f, middle - 1, 22, ink, .5f, b.w - 69);
        } else {
            const float cx = b.x + b.w * .53f;
            text(label, cx, middle - (a == Resume ? 13 : 2), a == Resume ? 30 : 31, bright ? white : ink, .5f,
                 b.w - 145, g.english ? 0.f : 2.f);
            if (a == Resume) {
                const auto info = std::string(routes[g.map](g.english)) + "   " + tr("第 ", "Day ") +
                                  number(g.day) + tr(" 天", "");
                text(info, cx, middle + 19, 16, ink, .5f, b.w - 120);
            }
            icon(Arrow, b.x + b.w - 37 + (focus ? 3 * std::sin(time * 7) : 0), middle, 26, 0,
                 bright ? white : ink);
        }
    };
    if (resumable) control({92, 323, 435, 86}, Resume, 0, tr("继续游戏", "Continue"), gold, House);
    const float y = resumable ? 432.f : 369.f;
    const float h = resumable ? 73.f : 83.f;
    control({92, y, 435, h}, Solo, 1, resumable ? tr("本地新局", "New game") : tr("开始游戏", "Start game"),
            resumable ? paper : gold, House);
    control({92, y + h + 23, 435, h}, Multiplayer, 2, tr("局域网联机", "LAN game"), rgb(0x1775da), Car);
    const float last = y + 2 * h + 47;
    control({92, last, 209, 62}, Help, 3, tr("游戏百科", "Guide"), paper, Book, true);
    control({319, last, 208, 62}, Options, 4, tr("游戏设置", "Settings"), paper, Gear, true);
    const auto topButton = [&](float x, Action action, int symbol) {
        const Rect area{x - 29, 21, 58, 58};
        hit(area, action);
        const bool over = active && (hot(area) || (action == Quit && choice == 5));
        icon(Dot, x, 54, 61, 0, rgb(0x0a497d, 119));
        icon(Dot, x, 50, 60, 0, ink);
        icon(Dot, x, 50, 54, 0, over ? gold : paper);
        icon(symbol, x, 50, 31, 0, ink);
    };
    button({92, last + 80, 209, 53}, tr("同屏多人", "Pass & play"), Couch, rgb(0x87e1cc), true, 0, 20);
    button({319, last + 80, 208, 53}, tr("新手教学", "Tutorial"), Learn, gold, true, 0, 20);
    if (tape.size() > 1)
        button({92, 813, 209, 49}, tr("单机回放   V", "Solo replay   V"), Replay, ice, true, 0, 18);
    if (lanTape.size() > 1)
        button({319, 813, 208, 49}, tr("联机回放   J", "LAN replay   J"), NetworkReplay, ice, true, 0, 18);
    button({1034, 25, 182, 49}, tr("城市图鉴   B", "Collection   B"), OpenCollection, paper, true, 0, 18);
    box({35, 27, 194, 44}, 18, rgb(0x0f3751, 216));
    text(tr("9.1   欢乐家庭", "9.1   Family time"), 132, 48, 18, gold);
    topButton(1265, Mute, g.muted ? Silent : Volume);
    topButton(1340, Quit, Cross);
}
} // namespace rich
