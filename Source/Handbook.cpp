#include "Table.hpp"
#include <algorithm>
#include <cmath>

namespace rich {
using enum Action;
namespace {
constexpr int guides[]{Die + 4, Spark, Crown, Car,      Pin,     Arrow, Chart,    TicketIcon, House,
                       Car,     Crown, Bars,  Calendar, Die + 3, House, Question, Car,        Crown};
}
int Table::currentTopic() const {
    switch (page()) {
    case Page::Stocks: return int(Module::Stocks);
    case Page::Assets:
    case Page::Info: return estates;
    case Page::Ranking:
    case Page::Winner:
    case Page::Debt: return victory;
    case Page::Lotto:
    case Page::Result: return int(Module::Lottery);
    case Page::Card: return cards;
    case Page::Negotiation: return int(Module::Trading);
    case Page::Shop:
    case Page::Defense: return int(Module::Items);
    case Page::Business: return int(Module::Development);
    case Page::Auction: return int(g.journey.tender >= 0 ? Module::Licences : Module::Auctions);
    case Page::TravelDesk:
        return int(deskTab == 3                            ? Module::Districts
                   : deskTab == 2                          ? Module::Licences
                   : deskTab == 0 && g.on(Module::Freight) ? Module::Freight
                                                           : Module::Transport);
    case Page::Bulletin: return int(Module::Economy);
    case Page::Roster:
    case Page::Room: return controls;
    default: break;
    }
    if (g.phase == Phase::Dock) return int(Module::Freight);
    if (g.phase == Phase::Junction)
        return int(g.options().size() > 1 && g.options()[1].ride == Ride::Branch ? Module::Branches
                                                                                 : Module::Transport);
    if (g.inTransit()) return int(Module::Transport);
    if (g.phase == Phase::Offer) return estates;
    if (g.current().prison) return cards;
    return tutorial;
}
void Table::helpButton(float x, float y) {
    const int id = currentTopic();
    if (id < 0 || id >= topics) return;
    if (firstTips && !(seenTips & (Flags{1} << id))) {
        box({305, y - 2, 794, 41}, 17, ink);
        const auto& detail = topic(id);
        text(detail.action(g.english), 702, y + 17, 17, paper, .5f, 755);
    }
    button({x, y, 135, 39}, tr("帮助  F1", "Help  F1"), HowTo, gold, true, id, 17);
}
void Table::openArticle(int id) {
    returnTopic = page() == Page::Help ? id : -1;
    activeTopic = std::clamp(id, 0, topics - 1);
    show(Page::Handbook);
}
void Table::catalog() {
    panel({92, 30, 1216, 830}, tr("游戏百科", "Game guide"), Book);
    if (!atTitle)
        button({814, 48, 387, 48},
               fullGuide ? tr("只看本局", "This match only") : tr("查看全部玩法", "All rules"), Browse, ice, true,
               0, 19);
    else
        text(tr("选择一项，查看图解或亲手试一试", "Choose a topic to read, watch or practise."), 1209, 72, 19,
             grey, 1, 620);
    const auto row = [&](int id, float x, float y, float width, float height, bool basic) {
        const bool enabled = !basic && (atTitle ? settings.has(Module(id)) : g.on(Module(id)));
        const auto& data = topic(id);
        const Rect b{x, y, width, height};
        const Color tint = id == tutorial ? gold
                           : hot(b)       ? ice
                           : enabled      ? rgb(0xd2f5e2)
                           : basic        ? rgb(0xffecbc)
                                          : rgb(0xe7f0f4);
        box(b, 17, tint);
        hit(b, Chapter, id);
        if (basic) {
            icon(guides[id], x + width * .5f, y + 36, 49, 0, ink);
            text(data.title(g.english), x + width * .5f, y + 85, 20, ink, .5f, width - 23);
        } else {
            icon(guides[id], x + 36, y + height * .5f, 36, 0, ink);
            text(data.title(g.english), x + 72, y + 25, 20, ink, 0, width - 105);
            text(data.purpose(g.english), x + 72, y + height - 22, 16, grey, 0, width - 90);
            if (enabled) icon(Dot, x + width - 23, y + 23, 14, 0, green);
        }
    };
    for (int i = 0; i < 5; ++i) row(baseTopic + i, 133.f + i * 229, 135, 213, 119, true);
    text(!atTitle && !fullGuide ? tr("本局扩展", "In this game") : tr("扩展玩法", "Optional features"), 141, 290,
         22, grey, 0);
    std::vector<int> ids;
    for (int i = 0; i < baseTopic; ++i)
        if (atTitle || fullGuide || g.on(Module(i))) ids.push_back(i);
    for (int i = 0; i < int(ids.size()); ++i)
        row(ids[i], 131.f + i % 3 * 382, 320.f + i / 3 * 89, 365, 77, false);
    if (ids.empty()) {
        models.exhibit(r, {421, 340 + slide, 558, 243}, g.actor(g.turn), false, 0, -.64f + .27f * std::sin(time),
                       time, false, highQuality);
        text(tr("本局只用基础规则。掷骰、买地、收租就能玩。",
                "Base rules only. Roll, buy plots and collect rent."),
             700, 622, 24);
    }
    button({148, 781, 294, 52}, tr("返回", "Back"), Close, ice, true, 0, 19);
    if (!online())
        button({924, 777, 318, 58}, tr("开始新手教学", "Start tutorial"), Learn, gold);
    else
        text(tr("联机计时继续，练习请返回主菜单。", "The LAN clock continues. Practice from the menu."), 1228,
             804, 19, grey, 1, 710);
}
void Table::article() {
    const auto& info = topic(activeTopic);
    const bool setup = returnPage == Page::Switchboard;
    const bool enabled = activeTopic >= baseTopic ||
                         (setup || atTitle ? settings.has(Module(activeTopic)) : g.on(Module(activeTopic)));
    panel({119, 39, 1162, 814}, info.title(g.english), guides[activeTopic]);
    text(activeTopic >= baseTopic ? tr("基础玩法", "Basics")
         : enabled                ? tr("已开启", "Enabled")
                                  : tr("可选玩法", "Optional"),
         1165, 79, 20, green, 1);
    box({159, 141, 1082, 112}, 21, ink);
    icon(guides[activeTopic], 226, 196, 67, 0, gold);
    text(info.purpose(g.english), 295, 194, 28, white, 0, 891);
    const Label labels[]{{"什么时候用", "When"}, {"怎么操作", "How"}, {"举个例子", "Example"}, {"小提示", "Tip"}};
    const Label body[]{info.when, info.action, info.example, info.tip};
    for (int j = 0; j < 4; ++j) {
        const float y = 277.f + j * 98;
        box({161, y, 1077, 84}, 16, j == 2 ? rgb(0xffedbc) : rgb(0xe7f2f6));
        text(labels[j](g.english), 256, y + 41, 21, j == 2 ? rgb(0x965310) : blue, .5f, 151);
        auto content = std::string(body[j](g.english));
        if (activeTopic == int(Module::Transport) && j == 1 && !atTitle && g.bulletin() == Bulletin::Fuel)
            content = tr("油价上涨中，地铁 $300、轮渡 $300，机票为平时的 1.5 倍。",
                         "Fuel surge. Metro $300, ferry $300, air fares cost 50% more.");
        if (activeTopic == victory && j == 0 && !atTitle && g.modern)
            content = tr("本局  ", "This game   ") + std::string(endings[int(g.rules.goal)](g.english));
        if (activeTopic == estates && !atTitle && !g.modern && j < 2)
            content = tr("本局沿用旧规则，经营模式下同侧两处营业地产有租金加成。",
                         "Legacy game. Business mode rewards two active properties on the same side.");
        const float w = 854;
        if (r.measure(content, {largeText ? 25 : 21, ink, 0}).x <= w)
            text(content, 356, y + 41, 21, ink, 0, w);
        else {
            size_t split = content.size() / 2;
            if (g.english) {
                const auto boundary = content.find(' ', split);
                if (boundary != std::string::npos) split = boundary;
            }
            while (split > 0 && (static_cast<unsigned char>(content[split]) & 192) == 128) --split;
            text(content.substr(0, split), 356, y + 24, 20, ink, 0, w);
            text(content.substr(split), 356, y + 59, 20, ink, 0, w);
        }
    }
    if (setup && activeTopic < baseTopic)
        button({732, 51, 262, 49}, enabled ? tr("关闭这项玩法", "Disable") : tr("开启这项玩法", "Enable"),
               ToggleModule, enabled ? ice : gold, true, activeTopic, 19);
    button({167, 744, 213, 64}, tr("返回", "Back"), Close, ice);
    if (online())
        text(tr("联机对局仍在计时。演示和练习可从主菜单打开。", "The match is live. Use the menu for practice."),
             809, 775, 22, grey, .5f, 762);
    else {
        button({406, 744, 360, 64}, tr("观看操作演示", "Watch demo"), Demonstrate, white);
        button({787, 744, 451, 64},
               activeTopic == tutorial ? tr("开始新手教学", "Start tutorial")
                                       : tr("亲手试一试", "Try it yourself"),
               Learn, gold);
        text(tr("练习使用独立棋盘，不会改变你的进度",
                "Practice uses a separate board and keeps your progress intact."),
             700, 697, 18, grey);
    }
}
void Table::startLesson(int id, bool automatic) {
    if (online()) return;
    lesson.emplace(id, automatic, g.english);
    lessonDirector.reset();
    lessonDirector.weather = Conditions::Noon;
    show(Page::Exercise);
    lessonTick(.02f);
}
void Table::lessonTick(float seconds) {
    if (!lesson) return;
    auto& l = *lesson;
    const auto phase = l.game.phase;
    const auto prev = l.guide.index();
    l.update(seconds);
    if (phase != l.game.phase || prev != l.guide.index()) {
        buttons.reset();
        if (phase == Phase::Walking)
            sound(Cue::Step, .48f);
        else if (l.game.phase == Phase::Rolling)
            sound(Cue::Roll, .5f);
        else if (l.guide.done() && !l.moving)
            sound(Cue::Prize, .58f);
        else
            sound(Cue::Select, .5f);
    }
    auto& d = lessonDirector;
    d.frame.highQuality = highQuality;
    d.frame.wide = false;
    d.frame.upgrade = l.building >= 0 && l.game.deeds[l.building].level > 0;
    d.update(l.game, seconds, l.clock, l.progress(), l.progress(), 1, l.building, l.construction,
             l.guide.paused());
}
void Table::lessonView() {
    if (!lesson) return;
    const auto& l = *lesson;
    const auto& demo = l.game;
    const bool done = l.guide.done() && !l.moving;
    const bool autoPlay = l.autoplay;
    r.gradient({0, 0, 1400, 900}, rgb(0x8fddfc), rgb(0x64cfcc));
    frame({10, 10, 880, 875}, 23, ice, 5);
    r.gradient({18, 18, 864, 864}, lessonDirector.frame.subterranean ? rgb(0x0b2749) : rgb(0x54c6eb),
               rgb(0x96f3df));
    models.city(r, demo, lessonDirector.frame);
    box({42, 42, 427, 68}, 19, ink);
    icon(guides[l.topicId], 83, 76, 42, 0, gold);
    text(topic(l.topicId).title(g.english), 129, 75, 25, white, 0, 317);
    button({662, 47, 192, 53}, tr("退出练习", "Exit lesson"), EndDemo, paper, true, 0, 19);
    frame({903, 15, 482, 866}, 28, paper, 5);
    text(done       ? tr("做到了！", "Well done!")
         : autoPlay ? tr("操作演示", "Demonstration")
                    : tr("跟着做", "Your turn"),
         1144, 78, 32);
    const auto idx = std::min(l.count, int(l.guide.index()) + (l.moving ? 0 : 1));
    text(tr("第 ", "Step ") + number(idx) + " / " + number(l.count) + tr(" 步", ""), 1144, 138, 21, grey);
    for (int j = 0; j < l.count; ++j) {
        float w = 397.f / l.count;
        box({947 + w * j, 175, w - 5, 11}, 5, j < idx ? green : ice);
    }
    for (int i = 0; i < 2; ++i) {
        float y = 217.f + 91 * i;
        box({933, y, 421, 77}, 19, demo.turn == i ? rgb(0xffe594) : rgb(0xe0eef4));
        models.token(r, demo.actor(i), {978, y + 35}, 68, 0);
        text(i == 0 ? tr("你", "You") : tr("猫老板", "Boss Cat"), 1026, y + 38, 22, ink, 0, 123);
        text(cash(demo.players[i].cash), 1335, y + 38, 23, ink, 1, 164);
    }
    const auto n = demo.position();
    auto status = std::string(demo.tiles[n].name(g.english));
    if (demo.phase == Phase::Rolling) status = tr("掷骰中…", "Rolling…");
    if (demo.phase == Phase::Walking || demo.phase == Phase::Rolled)
        status = tr("剩余 ", "Left  ") + number(demo.steps) + tr(" 步", " steps");
    if (done && demo.phase == Phase::Over)
        status = demo.champion == 0 ? tr("你获胜了", "You won") : tr("猫老板获胜", "The cat won");
    if (done && l.topicId == int(Module::Lottery)) status = ticketText(demo.lastDraw);
    text(status, 1144, 445, 26, blue, .5f, 390);
    text(done       ? l.result(g.english)
         : l.moving ? tr("观察棋盘上的变化", "Watch the board")
                    : l.hint(g.english),
         1144, 521, 20, ink, .5f, 417);
    if (done) {
        icon(Crown, 1144, 600, 82);
        button({948, 667, 395, 64}, tr("再来一次", "Replay lesson"), ReplayDemo, ice);
    } else if (!l.moving) {
        const bool choosing = l.hasChoice();
        const bool canTry = !choosing || l.choice == l.solution();
        if (choosing) {
            for (int k = 0; k < 2; ++k) {
                const Rect b{942.f + 205 * k, 558, 196, 55};
                const auto color = l.choice == k ? (l.retry ? rgb(0xffccbb) : rgb(0x92e6c6)) : ice;
                if (!autoPlay)
                    button(b, number(k + 1) + "  " + std::string(l.option(k)(g.english)), PickLesson, color, true,
                           k, 18);
                else {
                    box(b, 14, color);
                    text(l.option(k)(g.english), b.x + 98, 585, 19, ink, .5f, 168);
                }
            }
        }
        const Rect target{946, choosing ? 640.f : 593.f, 395, choosing ? 67.f : 78.f};
        if (!autoPlay) {
            for (auto p : be::ui::spotlight({924, target.y - 19, 438, target.h + 46},
                                            {target.x - 7, target.y - 7, target.w + 14, target.h + 18})) {
                if (p.w > 0 && p.h > 0) r.fill({p.x, p.y, p.w, p.h}, rgb(0xfdcc3a, 54));
            }
            button(target, choosing ? tr("确认选择", "Confirm choice") : std::string(l.action(g.english)),
                   TryStep, gold, canTry, 0, 24);
            text(l.retry && l.topicId == tutorial && l.guide.index() == 1
                     ? tr("先买地，下一步才能收租。再试一次。", "Buy the plot to collect rent next. Try again.")
                 : l.retry ? tr("再看看上面的提示，选另一项试试", "Read the hint and try the other option.")
                 : !canTry ? tr("先选 1 或 2，选错可以重试", "Choose 1 or 2. You can retry.")
                           : tr("点黄色按钮或按空格", "Click yellow or press Space"),
                 1144, 751, 19, l.retry ? red : grey, .5f, 420);
        } else {
            box(target, 18, gold);
            text(l.action(g.english), 1144, target.y + target.h * .5f, 24, ink, .5f, 351);
            box({947, target.y + target.h + 13, 393 * l.guide.fraction(), 8}, 4, green);
            icon(Arrow,
                 choosing && l.guide.fraction() < .55f ? 1097.f + 205 * l.solution()
                                                       : 1304 - 135 * l.guide.fraction(),
                 choosing && l.guide.fraction() < .55f ? 598.f : target.y + target.h - 12, 32, 120, blue);
        }
    }
    if (autoPlay && !done)
        button({957, 751, 374, 57}, l.guide.paused() ? tr("继续", "Resume") : tr("暂停", "Pause"), PauseDemo,
               ice);
    else if (done)
        button({948, 757, 395, 65}, tr("完成", "Done"), EndDemo, gold);
    else
        text(tr("本次练习不会写入存档", "Your save is untouched"), 1144, 817, 18, grey);
    if (l.assets) {
        frame({142, 535, 616, 243}, 22, paper, 6);
        text(tr("我的资产", "My assets"), 450, 583, 25);
        text(tr("现金   ", "Cash   ") + cash(demo.players[0].cash) + tr("     地产   ", "    Deeds   ") +
                 number(demo.propertyCount(0)),
             450, 651, 23);
        text(tr("总资产   ", "Net worth   ") + cash(demo.netWorth(0)), 450, 716, 28, green);
    } else {
        box({52, 759, 797, 81}, 18, ink);
        const auto& e = demo.log.back();
        std::string line =
            tr("练习局    按提示操作，可以随时退出", "Practice game. Follow the prompt or leave any time.");
        switch (e.type) {
        case Event::Buy:
        case Event::Upgrade: line = tr("租金  ", "Rent  ") + cash(demo.rent(e.index)); break;
        case Event::Salary: line = tr("领取工资  ", "Salary  ") + cash(e.amount); break;
        case Event::Rent:
            line = (e.player ? tr("你收到租金  ", "You collected  ") : tr("你支付租金  ", "You paid  ")) +
                   cash(e.amount);
            break;
        case Event::Cash: line = tr("现金变化  ", "Cash change  ") + cash(e.amount); break;
        case Event::Delivered: line = tr("交货奖励  ", "Reward  ") + cash(e.amount); break;
        case Event::Rescued: line = tr("获得援助  ", "Aid  ") + cash(e.amount); break;
        case Event::Roll:
            line =
                number(demo.dice[0]) + " + " + number(demo.dice[1]) + " = " + number(demo.dice[0] + demo.dice[1]);
            break;
        default: break;
        }
        text(line, 450, 800, 22, paper, .5f, 744);
    }
}
} // namespace rich
