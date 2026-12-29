#include "Table.hpp"
#include <algorithm>
#include <bit>

namespace rich {
using enum Action;

std::string Table::name(int i) const {
    if (g.modern && !online() && !(replaying() && replayLan)) {
        const auto& nick = g.rules.styles[i].nickname;
        if (!nick.empty()) return nick;
        if (g.hotSeat() && !g.players[i].bot) return tr("玩家 ", "Player ") + number(i + 1);
    }
    if (!observer() && i == self()) return tr("你", "You");
    if (g.players[i].bot) return std::string(actors[g.actor(i)](g.english));
    return tr("玩家 ", "Player ") + number(i + 1);
}

void Table::resetView() {
    director.reset();
    cityClock = 0;
    buildTime = 1;
    buildPlot = -1;
    burst = landTime = turnTime = elapsed = flash = decisionTime = 0;
    restartClock();
    if (g.phase == Phase::Auction) bidAmount = g.reserve();
    burstTile = -1;
    cameraMode(initialCamera);
    picks = {};
    spectatorCard = false;
    stock = offset = selected = 0;
    increment = quantity = 1;
    show(Page::Board);
}

void Table::leaveRoom() {
    lan.leave();
    if (solo) {
        g = std::move(*solo);
        solo.reset();
        archiveRoom();
        atTitle = fromTitle;
    }
    route = g.map;
    seats = g.count();
    sprint = g.race;
    resetView();
}

void Table::discovery(float seconds) {
    if (preferredPort != gamePort) return;
    if (lan.owner() && (lan.status() == Lan::Status::Lobby || online())) {
        if (!beacon) beacon = std::make_unique<be::net::Beacon>();
        announcement -= seconds;
        if (announcement <= 0) {
            beacon->announce(gamePort + 1, "RICHMAN/91");
            announcement = 1;
        }
        return;
    }
    if (overlay != Page::Room || lan.status() != Lan::Status::Offline) {
        beacon.reset();
        rooms.clear();
        roomIndex = 0;
        return;
    }
    if (!beacon) {
        beacon = std::make_unique<be::net::Beacon>();
        beacon->listen(gamePort + 1);
    }
    for (int j = 0; j < 10; ++j) {
        auto a = beacon->receive();
        if (!a) break;
        if (a->message == "RICHMAN/91" && rooms.size() < 32 &&
            std::ranges::find(rooms, a->address) == rooms.end())
            rooms.push_back(a->address);
    }
}

void Table::network() {
    if (lan.status() == Lan::Status::Offline) return;
    const bool playing = online();
    const Game before = g;
    const auto was = lan.status();
    const int peers = lan.connected();
    const bool updated = lan.poll(g);
    if (lan.status() == Lan::Status::Offline) {
        sound(Cue::Debt, .7f);
        if (solo) {
            g = std::move(*solo);
            solo.reset();
            archiveRoom();
            atTitle = fromTitle;
            resetView();
        }
        show(Page::Room);
        return;
    }
    if (was != lan.status()) buttons.reset();
    if (lan.connected() > peers || (!playing && online()))
        sound(Cue::Join);
    else if (lan.connected() < peers)
        sound(Cue::Back);
    if (!updated) return;
    if (!playing && online()) {
        solo = before;
        startSession();
        return;
    }
    if (before.players[self()].tickets.size() < g.players[self()].tickets.size()) {
        picks = {};
        offset = 0;
    }
    if (overlay == Page::Assets) scroll(0);
    changed(before);
}

void Table::roomAction(Action action, int value) {
    const bool idle = lan.status() == Lan::Status::Offline;
    editing = false;
    switch (action) {
    case Rooms:
        pinEntry = false;
        editing = false;
        if (idle) enterSetup();
        show(Page::Room);
        break;
    case Route:
        if (idle) selectMap(value);
        break;
    case Seats:
        if (idle) seats = std::clamp(seats + value, 2, maxPlayers);
        break;
    case Race:
        if (idle) {
            settings.goal = Goal((int(settings.goal) + 1) % int(std::size(goals)));
            sprint = settings.goal != Goal::Classic;
        }
        break;
    case Local:
        if (idle) {
            if (atTitle && !resumable)
                newGame();
            else {
                resetFromRoom = true;
                show(Page::Reset);
            }
        }
        break;
    case Host:
        if (idle && lan.host(route, seats, sprint, preferredPort, mode > 0, mode == 2, pin, challenge)) {
            address = Lan::address();
            lan.layout(blueprint);
            lan.configure(settings);
            lan.transport(routePlan);
        }
        break;
    case Join:
        if (idle) lan.join(ip, preferredPort, false, pin);
        break;
    case EditIP:
        editing = idle;
        pinEntry = false;
        break;
    case Launch:
        if (lan.owner()) {
            const Game before = g;
            if (lan.start(g, std::random_device{}())) {
                solo = before;
                startSession();
            }
        }
        break;
    case Leave: leaveRoom(); break;
    default: break;
    }
}

void Table::roomKey(SDL_Keycode k) {
    if (lan.status() != Lan::Status::Offline) return;
    if (atTitle && !lanMenu) {
        if (k == SDLK_RETURN) act(Local);
        return;
    }
    if (pinEntry) {
        if (k == SDLK_BACKSPACE && !pin.empty())
            pin.pop_back();
        else if (k == SDLK_DELETE)
            pin.clear();
        else if (k >= SDLK_0 && k <= SDLK_9 && pin.size() < 8)
            pin.push_back(char('0' + k - SDLK_0));
        else if (k >= SDLK_KP_1 && k <= SDLK_KP_9 && pin.size() < 8)
            pin.push_back(char('1' + k - SDLK_KP_1));
        else if (k == SDLK_KP_0 && pin.size() < 8)
            pin += '0';
        else if (k == SDLK_RETURN)
            pinEntry = false;
        return;
    }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        act(Join);
        return;
    }
    if (k == SDLK_BACKSPACE && !ip.empty()) {
        ip.pop_back();
        editing = true;
    }
    if (k == SDLK_DELETE) {
        ip.clear();
        editing = true;
    }
    if (ip.size() >= 15) return;
    if (k >= SDLK_0 && k <= SDLK_9)
        ip.push_back(char('0' + k - SDLK_0));
    else if (k >= SDLK_KP_1 && k <= SDLK_KP_9)
        ip.push_back(char('1' + k - SDLK_KP_1));
    else if (k == SDLK_KP_0)
        ip += '0';
    else if (k == SDLK_PERIOD || k == SDLK_KP_PERIOD)
        ip += '.';
    else
        return;
    editing = true;
}

void Table::roomView() {
    const bool idle = lan.status() == Lan::Status::Offline;
    const bool single = atTitle && !lanMenu && idle;
    panel({232, 64, 936, single ? 733.f : 785.f},
          atTitle ? (single ? tr("本地游戏", "Local game") : tr("局域网联机", "LAN game"))
                  : tr("地图与局域网", "Game room"),
          House);
    if (idle) {
        text(tr("选择地图", "Map"), 281, 183, 21, grey, 0);
        button({460, 159, 205, 41}, tr("编辑地图", "Edit board"), EditBoard, white, true, 0, 17);
        const Label levels[]{{"AI 轻松", "Easy AI"}, {"AI 标准", "Normal AI"}, {"AI 挑战", "Expert AI"}};
        button({971, 159, 147, 41}, levels[challenge](g.english), Difficulty, ice, true, 0, 17);
        button({681, 159, 278, 41}, tr("玩法  ", "Rules  ") + std::string(playsets[settings.preset()](g.english)),
               Loadout, gold, true, 0, 18);
        for (int i = 0; i < 4; ++i) {
            const float x = 274.f + 216 * i;
            Rect b{x, 216, 200, 132};
            hit(b, Route, i);
            frame(b, 21, i == route ? rgb(0xffe595) : ice, 5, hot(b) ? blue : ink);
            if (i == bayMap)
                models.building(r, 2, {x + 48, 277 + slide}, 86, -.52f, Use::Landmark);
            else if (i == 0)
                models.building(r, 1, {x + 47, 276 + slide}, 80);
            else
                r.image(i == 1 ? "train" : "islet", {x + 8, 238 + slide, 76, 76});
            text(routes[i](g.english), x + 87, 258, 19, ink, 0, 106);
            text(number(Money(maps[i].size())) + tr(" 格", " spaces"), x + 87, 299, 17, grey, 0, 103);
        }
        const Label descriptions[]{{"经典城市、机会与命运", "Classic cities and cards"},
                                   {"高铁环城，银行发放利息", "Railways and bank interest"},
                                   {"海岸度假区与奖池", "Coastal resorts and jackpots"},
                                   {"四大城区，海景与内街", "Four districts and waterfront streets"}};
        text(descriptions[route](g.english), 281, 388, 19, grey, 0, 522);
        if (single) {
            int humans = int(std::count(computer.begin(), computer.begin() + seats, false));
            button({811, 363, 309, 49},
                   tr("同屏玩家  ", "Local seats  ") + number(humans) + tr(" 人   编辑", "   Edit"), Roster,
                   humans > 1 ? gold : ice, true, 0, 18);
        } else
            button({811, 363, 309, 49}, tr("可选玩法  ", "Extras  ") + number(std::popcount(settings.flags)),
                   Loadout, ice, true, 0, 18);
        text(tr("总席位", "Seats"), 282, 459, 21, ink, 0);
        button({389, 435, 62, 48}, "-", Seats, ice, seats > 2, -1);
        text(number(seats), 502, 456, 29);
        button({553, 435, 62, 48}, "+", Seats, ice, seats < 8, 1);
        const int id = int(settings.goal);
        button({654, 435, 467, 48},
               std::string(goals[id](g.english)) + "   " + std::string(endings[id](g.english)), SetGoal, white,
               true, 0, 18);
        if (single) {
            button({269, 527, 197, 65}, tr("玩家设置", "Players"), Roster, ice);
            button({484, 527, 432, 65}, tr("开始游戏", "Start game"), Local, gold);
            button({935, 527, 197, 65}, tr("自选玩法", "Customize"), Loadout, ice);
            text(tr("想和家人一起玩？在玩家设置中把电脑改为真人，轮流操作。",
                    "Use Players to replace AI seats with people on this device."),
                 700, 724, 19, grey, .5f, 845);
            button({484, 617, 432, 48},
                   initialCamera == 0   ? tr("电影跟随", "Follow camera")
                   : initialCamera == 1 ? tr("自由视角", "Free camera")
                                        : tr("策略俯视", "Strategy view"),
                   ViewChoice, ice, true, 0, 18);
            return;
        }
        if (!atTitle)
            button({280, 527, 396, 65}, tr("单机开局", "Play offline"), Local, ice);
        else
            button({280, 527, 396, 65}, tr("旁观比赛", "Spectate"), WatchRoom, ice, !ip.empty());
        button({699, 527, 422, 65}, tr("创建局域网房间", "Host LAN game"), Host);
        button({279, 615, 246, 42},
               pinEntry      ? tr("输入数字  ", "Digits  ") + pin + "|"
               : pin.empty() ? tr("房间码（可选）", "PIN (optional)")
                             : tr("房间码  ", "PIN  ") + pin,
               EditCode, white, true, 0, 16);
        button({536, 615, 288, 42},
               rooms.empty() ? tr("发现局域网房间", "Find LAN rooms")
                             : tr("发现 ", "Found ") + number(rooms.size()) + tr(" 间，切换", " rooms / next"),
               Discover, ice, true, 0, 16);
        button({835, 615, 285, 42}, tr("重连原座位", "Rejoin seat"), Rejoin, gold, lan.canReturn(), 0, 17);
        const Rect field{280, 676, 513, 63};
        hit(field, EditIP);
        frame(field, 14, white, 2, editing ? blue : grey);
        text(ip.empty() && !editing ? tr("输入房主的 IPv4 地址", "Enter host IPv4 address")
                                    : ip + (editing && std::fmod(time, 1.f) < .55f ? "|" : ""),
             302, 707, 23, ip.empty() ? grey : ink, 0, 463);
        button({815, 676, 306, 63}, tr("加入房间", "Join room"), Join, green, !ip.empty());
        const Label messages[]{
            {"同一可信局域网内使用 TCP 28463", "Use TCP 28463 on a trusted LAN."},
            {"请输入正确的 IPv4 地址", "Enter a valid IPv4 address."},
            {"监听失败，请检查端口 28463 是否被占用", "Could not listen on TCP 28463."},
            {"连接失败，请检查地址和防火墙", "Connection failed. Check the address and firewall."},
            {"房主已断开，已返回单机进度", "Host disconnected. Your solo game is restored."},
            {"未能加入，请检查版本、房间码和余位", "Check version, PIN and available seats."}};
        text(messages[int(lan.error())](g.english), 700, lan.error() == Lan::Error::None ? 786.f : 765.f, 17,
             lan.error() == Lan::Error::None ? grey : red);
        if (!atTitle) button({921, 787, 200, 39}, tr("观战", "Spectate"), WatchRoom, ice, !ip.empty(), 0, 16);
        return;
    }
    if (lan.status() == Lan::Status::Connecting) {
        text(tr("正在连接 ", "Connecting to ") + ip, 700, 430, 30);
        button({540, 603, 320, 62}, tr("取消", "Cancel"), Leave, ice);
        return;
    }
    text((lan.owner() ? tr("房主地址  ", "Host  ") : tr("已连接  ", "Connected  ")) +
             (lan.owner() ? (address.empty() ? tr("本机 IPv4", "Local IPv4") : address) : ip),
         700, 211, 28);
    text(std::string(routes[lan.route()](g.english)) + "     " +
             (lan.race() ? tr("限时赛", "Sprint") : tr("经典赛", "Classic")) + "     " + number(lan.connected()) +
             " / " + number(lan.capacity()),
         700, 272, 23, grey);
    for (int i = 0; i < lan.capacity(); ++i) {
        const float x = 393.f + 205 * (i % 4), y = 381.f + 148 * (i / 4);
        const bool taken = online() ? !g.players[i].bot : i < lan.connected();
        box({x - 90, y - 68, 180, 133}, 18, taken ? ice : rgb(0xebe8df));
        face(i, x, y - 17, 79);
        const std::string label = !lan.watching() && i == lan.seat() ? tr("你", "You")
                                  : i == 0                           ? tr("房主", "Host")
                                  : taken                            ? tr("玩家", "Player")
                                                                     : "AI";
        text(label + " " + number(i + 1), x, y + 39, 18, taken ? team[i] : grey);
    }
    text(lan.watching() ? tr("正在观战", "Spectating") : tr("观众 ", "Spectators ") + number(lan.viewers()), 700,
         605, 16, grey);
    text(online() ? tr("联机进行中。房主退出将结束对局。", "Leaving as host ends this match.")
                  : tr("至少两人连接即可开始，剩余空位由 AI 补齐",
                       "Start with at least two people. AI fills open seats."),
         700, 651, 19, grey);
    button({307, 707, 364, 63}, tr("退出房间", "Leave room"), Leave, white);
    if (online())
        button({705, 707, 388, 63}, tr("继续对局", "Resume"), Close);
    else
        button({705, 707, 388, 63}, lan.owner() ? tr("开始对局", "Start") : tr("等待房主", "Waiting for host"),
               Launch, gold, lan.owner() && lan.connected() >= 2);
}
} // namespace rich
