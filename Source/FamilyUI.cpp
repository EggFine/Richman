#include "Table.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <utility>

namespace rich {
using enum Action;
void Table::enterSetup() {
    familySetup = true;
    settings = {};
    computer.fill(true);
    computer[0] = false;
    if (couch) computer[1] = false;
    seats = 2;
    sprint = false;
    mode = 1;
    challenge = 1;
    seenTips = 0;
    selectMap(0);
}
void Table::restoreSetup() {
    familySetup = g.modern;
    if (!familySetup) return;
    settings = g.rules;
    computer.fill(true);
    for (int i = 0; i < g.count(); ++i) computer[i] = g.players[i].bot;
    // Reconstruct the unused part of each permutation after a reload.
    for (auto member : {&SeatStyle::actor, &SeatStyle::color}) {
        int n = seats;
        for (int i = 0; i < maxPlayers; ++i) {
            bool used = false;
            for (int j = 0; j < seats; ++j) used |= settings.styles[j].*member == i;
            if (!used) settings.styles[n++].*member = i;
        }
    }
    seenTips = 0;
}
void Table::accessPrefs(bool save) {
    if (file.empty()) return;
    try {
        auto path = file.parent_path() / "access.txt";
        if (save)
            be::writeFileReplacing(
                path, std::string{char('0' + largeText), char('0' + narrator), char('0' + firstTips)});
        else if (fs::exists(path)) {
            auto v = be::readFile(path, 8);
            if (v.size() == 3 && v.find_first_not_of("01") == std::string::npos) {
                largeText = v[0] == '1';
                narrator = v[1] == '1';
                firstTips = v[2] == '1';
            }
        }
    } catch (const std::exception&) {
        saveFailed = true;
    }
}
void Table::announce() {
    if (!narrator || g.muted) return;
    if (page() == Page::PassPad)
        speech = tr("请交给", "Pass to ") + name(self());
    else if (g.phase == Phase::Ready)
        speech = name(g.turn) + tr("，轮到你掷骰子", " to roll");
    else if (g.phase == Phase::Offer)
        speech = tileName(g.position()) + tr("，需要支付", " costs ") + number(g.priceToBuild(g.position()));
    else if (g.phase == Phase::Rolled)
        speech = number(g.steps) + tr(" 步", " steps");
    else if (g.phase == Phase::Ending && !g.log.empty())
        speech = caption(g.log.back());
}
std::string Table::readAloud() {
    if (!narrator || g.muted) {
        speech.clear();
        return "-";
    }
    return std::exchange(speech, {});
}
void Table::transfer() {
    if (online() || !g.hotSeat() || replaying() || atTitle || g.phase == Phase::Over || g.phase == Phase::Ending)
        return;
    const int i = self();
    if (g.players[i].out || g.players[i].bot) return;
    if (g.phase == Phase::Auction) {
        if (!g.canBid(i)) return;
        bidAmount = g.reserve();
    } else if (g.phase == Phase::Deal) {
        if (g.responding() != i) return;
    } else if (g.current().bot || g.turn != i)
        return;
    ++controllerEpoch;
    show(Page::PassPad);
    announce();
}
void Table::navigate(be::Navigation nav) {
    using N = be::Navigation;
    mouse = {-1, -1};
    choice = -1;
    if (nav == N::Back) {
        key(SDLK_ESCAPE);
        return;
    }
    if (nav == N::Confirm) {
        if (auto button = buttons.focus())
            act(button->action, button->value);
        else if (page() == Page::Menu)
            menuKey(SDLK_RETURN);
        else if (page() == Page::Board && !deciding())
            primary();
        else if (page() == Page::PassPad)
            act(TakeSeat);
        else
            buttons.move(1);
        return;
    }
    const auto before = buttons.focus();
    buttons.steer(int(nav == N::Right) - int(nav == N::Left), int(nav == N::Down) - int(nav == N::Up));
    if (before == buttons.focus()) buttons.move(nav == N::Right || nav == N::Down ? 1 : -1);
    if (before != buttons.focus()) sound(Cue::Select, .5f);
}
void Table::focusBorder() {
    const auto focus = buttons.focus();
    if (!focus) return;
    if (auto b = buttons.bounds(*focus)) {
        const auto [x, y, w, h] = *b;
        for (float q : {0.f, 2.f}) {
            const Color c = q ? gold : ink;
            r.fill({x - 4 - q, y - 4 - q, w + 8 + 2 * q, 2}, c);
            r.fill({x - 4 - q, y + h + 2 + q, w + 8 + 2 * q, 2}, c);
            r.fill({x - 4 - q, y - 4 - q, 2, h + 8 + 2 * q}, c);
            r.fill({x + w + 2 + q, y - 4 - q, 2, h + 8 + 2 * q}, c);
        }
    }
}
void Table::enterText(std::string_view input) {
    if (!acceptsName()) return;
    while (!input.empty()) {
        const size_t n = static_cast<unsigned char>(input[0]) < 128 ? 1 : 3;
        if (input.size() < n) break;
        auto next = editingName + std::string(input.substr(0, n));
        if (validNickname(next)) editingName = std::move(next);
        input.remove_prefix(n);
    }
}
bool Table::gate(Action action) const {
    switch (action) {
    case Market: return g.on(Module::Stocks);
    case Lotto: return g.on(Module::Lottery);
    case Store: return g.on(Module::Items);
    case Develop: return g.on(Module::Development);
    case Barter: return g.on(Module::Trading);
    case ReadNews: return g.on(Module::Economy);
    case Travel: return g.on(Module::Transport) || g.on(Module::Districts);
    default: return true;
    }
}
bool Table::familyKey(SDL_Keycode k) {
    if (acceptsName()) {
        if (k == SDLK_BACKSPACE && !editingName.empty()) {
            auto n = editingName.size() - 1;
            while (n && (static_cast<unsigned char>(editingName[n]) & 192) == 128) --n;
            editingName.resize(n);
        } else if (k == SDLK_ESCAPE)
            nameEntry = -1;
        else if (k == SDLK_RETURN || k == SDLK_KP_ENTER)
            act(FinishName);
        else if (k == SDLK_DELETE)
            editingName.clear();
        return true;
    }
    const auto p = page();
    if (k == SDLK_F1 && !replaying() && p != Page::Exercise && p != Page::PassPad) {
        if (p == Page::Help || p == Page::Handbook)
            act(Close);
        else if (p == Page::Menu || p == Page::Settings || p == Page::Room)
            act(Help);
        else
            act(HowTo, currentTopic());
        return true;
    }
    if (k == SDLK_F2 && !replaying() && p == Page::Menu) {
        act(Learn);
        return true;
    }
    if (k == SDLK_F6) {
        act(TextScale);
        return true;
    }
    if (p == Page::PassPad) {
        if (k == SDLK_RETURN || k == SDLK_SPACE)
            act(TakeSeat);
        else if (k == SDLK_ESCAPE)
            act(Home);
        return true;
    }
    if ((p >= Page::Switchboard || p == Page::Help || p == Page::Room || buttons.focus()) && !replaying()) {
        if (p != Page::Room || (!editing && !pinEntry)) {
            if (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN) {
                navigate(be::menuKey(k));
                return true;
            }
            if ((k == SDLK_SPACE || k == SDLK_RETURN) && buttons.focus()) {
                navigate(be::Navigation::Confirm);
                return true;
            }
        }
        if (p == Page::Exercise && lesson && !lesson->autoplay && lesson->hasChoice() &&
            (k == SDLK_1 || k == SDLK_2)) {
            act(PickLesson, int(k - SDLK_1));
            return true;
        }
        if (p == Page::Exercise && (k == SDLK_SPACE || k == SDLK_RETURN) && lesson) {
            if (lesson->guide.done() && !lesson->moving)
                act(EndDemo);
            else
                act(lesson->autoplay ? PauseDemo : TryStep);
            return true;
        }
    }
    if (k == SDLK_F5 && !replaying()) {
        buttons.move(1);
        mouse = {-1, -1};
        return true;
    }
    return false;
}
void Table::familyAction(Action a, int value) {
    auto panelPage = page();
    if (acceptsName() && a != FinishName) {
        if (a == Close) {
            nameEntry = -1;
            return;
        }
        familyAction(FinishName, 0);
    }
    switch (a) {
    case Couch:
        couch = true;
        lanMenu = false;
        roomAction(Rooms, 0);
        show(Page::Roster);
        break;
    case Roster: show(Page::Roster); break;
    case Loadout: show(Page::Switchboard); break;
    case SetGoal: show(Page::GoalSelect); break;
    case ChoosePreset:
        if (panelPage == Page::GoalSelect) {
            settings.goal = Goal(value);
            sprint = settings.goal != Goal::Classic;
            show(Page::Room);
        } else if (value >= 0 && value < 4)
            settings.flags = presets[value];
        break;
    case ChangeSeat:
        if (value > 0) computer[value] = !computer[value];
        break;
    case ChangeFace:
    case ChangeColor: {
        auto member = a == ChangeFace ? &SeatStyle::actor : &SeatStyle::color;
        auto& here = settings.styles[value].*member;
        for (auto& s : settings.styles)
            if (s.*member == (here + 1) % maxPlayers) {
                std::swap(here, s.*member);
                break;
            }
        break;
    }
    case ChangeName:
        nameEntry = value;
        editingName = settings.styles[value].nickname;
        break;
    case FinishName:
        if (nameEntry >= 0)
            settings.styles[nameEntry].nickname =
                editingName.find_first_not_of(' ') == std::string::npos ? "" : editingName;
        nameEntry = -1;
        break;
    case ToggleModule: {
        if (panelPage == Page::Handbook) show(Page::Switchboard);
        auto flag = bit(Module(value));
        suggested = settings.flags & flag ? modules.exclude(settings.flags, flag)
                                          : modules.include(settings.flags | flag);
        if ((suggested ^ settings.flags) != flag)
            show(Page::Confirmation);
        else
            settings.flags = suggested;
        break;
    }
    case ApplyModules:
        settings.flags = suggested;
        show(Page::Switchboard);
        break;
    case TakeSeat:
        show(Page::Board);
        turnTime = elapsed = 0;
        announce();
        break;
    case Shelf: show(Page::Shelf); break;
    case TextScale:
        largeText = !largeText;
        accessPrefs(true);
        break;
    case Narrate:
        narrator = !narrator;
        accessPrefs(true);
        speech = tr("已开启语音播报", "Announcements enabled");
        break;
    case Tips:
        firstTips = !firstTips;
        accessPrefs(true);
        break;
    case Browse: fullGuide = !fullGuide; break;
    case HowTo:
        returnPage = overlay;
        openArticle(value);
        break;
    case Chapter: openArticle(value); break;
    case Learn:
    case Demonstrate:
        lessonReturn = overlay;
        startLesson(panelPage == Page::Handbook ? activeTopic : tutorial, a == Demonstrate);
        break;
    case ReplayDemo:
        if (lesson) startLesson(lesson->topicId, lesson->autoplay);
        break;
    case PickLesson:
        if (lesson) lesson->select(value);
        break;
    case TryStep:
        if (lesson && !lesson->autoplay && !lesson->moving && !lesson->guide.done()) {
            if (lesson->hasChoice() && lesson->choice != lesson->solution()) {
                lesson->retry = true;
                return;
            }
            lesson->apply();
            sound(Cue::Tap, .65f);
        }
        break;
    case PauseDemo:
        if (lesson) lesson->guide.pause(!lesson->guide.paused());
        break;
    case EndDemo:
    case Close: helpBack(); break;
    default: break;
    }
}
void Table::helpBack() {
    switch (page()) {
    case Page::Confirmation: show(Page::Switchboard); break;
    case Page::Switchboard:
    case Page::Roster:
    case Page::GoalSelect: show(Page::Room); break;
    case Page::Exercise:
        lesson.reset();
        show(lessonReturn);
        break;
    case Page::Handbook: show(returnTopic >= 0 ? Page::Help : returnPage); break;
    case Page::Help: show(returnPage); break;
    default: show(Page::Board); break;
    }
}
void Table::familyView() {
    switch (page()) {
    case Page::Help: catalog(); break;
    case Page::Handbook: article(); break;
    case Page::Switchboard: switchesView(); break;
    case Page::Roster: rosterView(); break;
    case Page::GoalSelect: customGoal(); break;
    case Page::Confirmation: {
        frame({330, 205, 740, 490}, 29, paper, 8);
        const bool adding = (suggested & ~settings.flags) != 0;
        text(adding ? tr("需要一起开启", "Enable together") : tr("将一起关闭", "Turn off together"), 700, 275,
             32);
        int n = 0;
        for (int j = 0; j < baseTopic; ++j)
            if ((suggested ^ settings.flags) & bit(Module(j))) {
                text(topic(j).title(g.english), 700, 356.f + 48 * n++, 25, adding ? green : red);
            }
        button({410, 565, 241, 65}, tr("取消", "Cancel"), Close, ice);
        button({672, 565, 315, 65}, tr("确认更改", "Apply changes"), ApplyModules, gold);
        break;
    }
    case Page::PassPad: seatPanel(); break;
    case Page::Shelf: quickShelf(); break;
    default: break;
    }
}
void Table::customGoal() {
    panel({244, 86, 912, 720}, tr("选择获胜方式", "How to win"), Crown);
    for (int i = 0; i < int(std::size(goals)); ++i) {
        const bool active = int(settings.goal) == i;
        float y = 200.f + i * 112;
        Rect b{290, y, 820, 89};
        frame(b, 20, active ? gold : hot(b) ? ice : white, 4, active ? ink : grey);
        hit(b, ChoosePreset, i);
        icon(i == 2 ? Coin : i == 3 ? House : Crown, 339, y + 45, 47);
        text(goals[i](g.english), 389, y + 43, 24, ink, 0, 166);
        text(endings[i](g.english), 582, y + 44, 21, grey, 0, 470);
        icon(Arrow, 1069, y + 43, 23, 0, ink);
    }
}
void Table::rosterView() {
    panel({123, 28, 1154, 833}, tr("同屏玩家", "Pass & play"), Car);
    button({912, 47, 60, 43}, "-", Seats, ice, seats > 2, -1);
    text(number(seats) + tr(" 人", " seats"), 1030, 68, 21);
    button({1089, 47, 60, 43}, "+", Seats, gold, seats < 8, 1);
    text(tr("点按钮换角色和颜色，点昵称可输入 8 个汉字或英文字母。",
            "Change the driver and color or type a nickname of up to 8 letters."),
         700, 139, 20, grey, .5f, 1010);
    for (int i = 0; i < seats; ++i) {
        const auto& s = settings.styles[i];
        float y = 171.f + 69 * i;
        box({169, y, 1063, 61}, 16, computer[i] ? rgb(0xe2edec) : rgb(0xffedbf));
        text(number(i + 1), 200, y + 30, 22);
        models.token(r, s.actor, {256, y + 24 + slide}, 60, .12f * std::sin(time * 2 + i));
        if (i == 0) {
            box({306, y + 6, 158, 46}, 14, ink);
            text(tr("真人  1", "Human 1"), 385, y + 29, 18, white);
        } else
            button({306, y + 6, 158, 46}, computer[i] ? tr("电脑", "Computer") : tr("真人", "Human"), ChangeSeat,
                   computer[i] ? ice : gold, i != 0, i, 19);
        const auto label = s.nickname.empty() ? (computer[i] ? std::string(actors[s.actor](g.english))
                                                             : tr("玩家 ", "Player ") + number(i + 1))
                                              : s.nickname;
        button({479, y + 6, 285, 46}, nameEntry == i ? editingName + "|" : label, ChangeName,
               nameEntry == i ? gold : white, true, i, 19);
        button({779, y + 6, 201, 46}, actors[s.actor](g.english), ChangeFace, white, true, i, 19);
        icon(Dot, 1019, y + 29, 33, 0, team[s.color]);
        button({1051, y + 6, 160, 46}, tr("换颜色", "Color"), ChangeColor, white, true, i, 18);
    }
    if (seats <= 5) {
        const float y = seats * 69.f + 185;
        const float width = 1063.f / seats;
        const float height = 723 - y;
        for (int j = 0; j < seats; ++j) {
            const auto& seat = settings.styles[j];
            const float x = 169 + width * j + 6, mid = x + width * .5f - 6;
            const auto shade = team[seat.color];
            box({x, y, width - 12, height}, 20, rgb(0xe1f2f6));
            box({x + 12, y + 10, width - 36, 6}, 3, shade);
            for (int k = 0; k < 3; ++k)
                box({mid - width * (.29f - k * .025f), y + height * .66f + k * 5, width * (.58f - k * .05f),
                     height * .104f},
                    20, rgb(0x142f4c, 25));
            models.exhibit(r, {x + 6, y + 13 + slide, width - 24, height - 70}, seat.actor, false, 0,
                           -.63f + std::sin(time * .7f) * .33f, time, false, highQuality);
            auto label = seat.nickname.empty() ? std::string(actors[seat.actor](g.english)) : seat.nickname;
            icon(Dot, mid - 69, y + height - 34, 22, 0, shade);
            text(number(j + 1) + "  " + label, mid + 12, y + height - 34, 20, ink, .5f, width - 98);
        }
    }
    text(tr("轮到下一位时，先交接，再操作。", "Hand over the controls at each turn."), 185, 787, 21, grey, 0,
         575);
    button({787, 751, 417, 68}, nameEntry >= 0 ? tr("保存昵称", "Save nickname") : tr("完成设置", "Done"),
           nameEntry >= 0 ? FinishName : Close, gold);
}
void Table::seatPanel() {
    const int i = self();
    box({0, 0, 1400, 900}, 0, rgb(0x123858, 227));
    frame({315, 141, 770, 618}, 34, paper, 10, team[g.color(i)]);
    text(tr("请把操作交给", "Pass the controls to"), 700, 210, 26, grey);
    text(name(i), 700, 282, 43, team[g.color(i)], .5f, 635);
    models.exhibit(r, {455, 321 + slide, 490, 228}, g.actor(i), false, 0, -.57f + std::sin(time * .9f) * .4f,
                   time, false, highQuality);
    text(g.phase == Phase::Auction ? tr("轮到你秘密出价", "Your private bid")
         : g.phase == Phase::Deal  ? tr("有一份交易等你回应", "Review a trade")
                                   : tr("准备好就开始你的回合", "Ready for your turn?"),
         700, 580, 25);
    button({482, 639, 436, 67}, tr("我准备好了", "I'm ready"), TakeSeat, gold);
}
} // namespace rich
