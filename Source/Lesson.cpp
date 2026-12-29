#include "Lesson.hpp"
#include <algorithm>
#include <stdexcept>

namespace rich {
namespace {
struct Prompt {
    Label hint, action;
};
constexpr Prompt first[]{
    {{"两颗骰子合起来，就是要走的步数。", "Add both dice to see how far you go."}, {"掷骰子", "Roll dice"}},
    {{"高雄还没有主人，花 $900 买下来。", "Kaohsiung is free. It costs $900."}, {"买地  $900", "Buy for $900"}},
    {{"轮到猫老板。它停在你的地上要付租金。", "The cat will land on your property."},
     {"让对手走棋", "Move the visitor"}},
    {{"收到 $70。再次停在高雄，升级让租金翻三倍。", "You earned $70. Upgrade to triple rent."},
     {"升级  $900", "Upgrade for $900"}},
    {{"来到命运格，看看这张退税卡。", "A tax refund card awaits you."}, {"翻卡领钱", "Collect refund"}},
    {{"对手拥有台北，停在这里要付 $60。", "Taipei belongs to your rival. Rent is $60."},
     {"经过台北并停下", "Land in Taipei"}},
    {{"看看你还有多少钱和几处地产。", "Check your cash and property."}, {"查看我的资产", "View my assets"}},
    {{"最后一轮，比较双方的总资产。", "Final round. Compare net worth."}, {"完成练习赛", "Finish the game"}}};
constexpr Prompt lessons[][2]{
    {{{"先到道具商店购买一颗遥控骰。", "Buy loaded dice at the shop."}, {"购买  $1,200", "Buy for $1,200"}},
     {{"指定 5 步再出发，目标是香港。", "Set a roll of 5 to reach Hong Kong."}, {"使用并掷骰", "Use and roll"}}},
    {{{"选择小青蛙，看看起点加成。", "Pick Froggy for a salary bonus."}, {"选择小青蛙", "Pick Froggy"}},
     {{"往前走两格，经过起点。", "Cross Start in two steps."}, {"掷骰领工资", "Roll for salary"}}},
    {{{"高雄地价 $900，拍卖底价 $540。", "Price $900. Reserve $540."}, {"放弃并拍卖", "Pass and auction"}},
     {{"对方愿付底价。报 $640 试试。", "The rival bids reserve. Offer $640."}, {"封标  $640", "Bid $640"}}},
    {{{"用 $1,000 向猫老板买下高雄。", "Offer $1,000 for Kaohsiung."}, {"发送提案", "Send offer"}},
     {{"现在扮演猫老板，确认这笔交易。", "Act as the cat and review the offer."}, {"同意交易", "Accept trade"}}},
    {{{"地铁站还有三步。花 $300 搭一站。", "Three steps left. Ride for $300."}, {"乘地铁", "Board metro"}},
     {{"练习下一次换乘。到港口，坐船用完余步。", "Next example. At the port use a ferry."},
      {"乘渡轮  $200", "Ferry for $200"}}},
    {{{"先掷出五步，在望潮湾看两条路。", "Roll five and compare the roads."}, {"掷骰子", "Roll dice"}},
     {{"选支路走完余下四步，停在船坞。", "Take the branch to Slipway."}, {"选择支路", "Take branch"}}},
    {{{"在股票市场买入第一种股票 10 股。", "Buy ten shares of the first stock."},
      {"买入 10 股", "Buy 10 shares"}},
     {{"此处模拟每股上涨 $20，再卖出。", "Assume a $20 gain per share. Sell all."}, {"全部卖出", "Sell all"}}},
    {{{"选中三个不同的号码，购买一注。", "Choose three numbers and buy a ticket."},
      {"购买  1  3  8", "Buy 1  3  8"}},
     {{"跳到开奖前一轮，看看开奖结果。", "Advance to the draw and check results."}, {"开奖", "Run draw"}}},
    {{{"把自己在高雄的地产改造成商场。", "Turn your deed into a mall."}, {"开商场  $550", "Build for $550"}},
     {{"让对手经过这里，观察营业收入。", "A visitor passes your mall."}, {"让顾客经过", "Send visitor"}}},
    {{{"在南码头交 $200 押金，接水果单。", "Pay a $200 bond at the south dock."}, {"接水果订单", "Load fruit"}},
     {{"示例跳到目标仓库前，经过时自动交货。", "Resume near the depot. Pass to deliver."},
      {"驶过仓库", "Pass depot"}}},
    {{{"选择地铁站经营权，发起七天拍卖。", "Choose a metro site for seven days."}, {"发起竞拍", "Start auction"}},
     {{"出底价 $400，本次对方弃标。", "Bid $400. Your rival will pass."}, {"封标  $400", "Seal bid $400"}}},
    {{{"同区已有商场。再把另一处地产改为工厂。", "Add a plant beside a mall in this area."},
      {"改为工厂", "Add a plant"}},
     {{"该区已有三点进度。供货加一点就升级。", "One supply point takes the area to level 1."},
      {"结算供货", "Supply shops"}}},
    {{{"来到第 5 轮末。市况每五轮更新。", "Round five ends. A market change is due."},
      {"更新市况", "Next round"}},
     {{"查看这次市况的名称。", "Check the new market headline."}, {"阅读快报", "Read bulletin"}}},
    {},
    {{{"台北已经是你的。高雄属于同一组。", "You own Taipei. Complete its set."}, {"买下高雄", "Buy Kaohsiung"}},
     {{"租金提高了。再升级一次看看。", "Now try upgrading this plot."}, {"升级房屋", "Upgrade home"}}},
    {{{"翻开命运卡，进入监狱。", "Turn the arrest card over."}, {"翻开卡片", "Flip card"}},
     {{"下回合有出狱卡时，先使用它。", "Use a pass before rolling next turn."}, {"使用出狱卡", "Use a pass"}}},
    {{{"一号位结束回合，把操作交给二号位。", "End the turn and hand over."}, {"结束回合", "End turn"}},
     {{"确认轮到猫老板，准备好后出发。", "The cat is ready for the second turn."},
      {"准备好，掷骰", "Ready and roll"}}},
    {{{"家庭友好模式下，试试付不起租金时会怎样。", "Try Together mode with too little cash."},
      {"支付租金", "Pay rent"}},
     {{"援助金到账。继续参加最后一轮结算。", "Aid received. Stay for the final result."},
      {"完成比赛", "Finish game"}}}};
} // namespace
Lesson::Lesson(int id, bool automatic, bool english)
    : game(91,
           id == int(Module::Transport) || id == int(Module::Branches) || id == int(Module::Freight) ? bayMap : 0,
           2, 2),
      topicId(id), count(id == tutorial                 ? 8
                         : id == int(Module::Transport) ? 3
                                                        : 2),
      autoplay(automatic) {
    if (id < 0 || id >= topics) throw std::invalid_argument("Unknown lesson");
    Family setup;
    setup.goal = id == victory ? Goal::Friendly : Goal::Short;
    if (id < baseTopic) setup.flags = modules.include(bit(Module(id)));
    if (id == int(Module::Abilities)) std::swap(setup.styles[0], setup.styles[2]);
    game.configure(setup);
    game.english = english;
    std::vector<be::ui::GuideStep> steps;
    for (int i = 0; i < count; ++i) steps.push_back({i, automatic ? 3.6f : 0.f});
    guide.start(steps);
    prepare();
}
void Lesson::prepare() {
    auto& g = game;
    auto& me = g.players[0];
    if (guide.done()) return;
    const int i = int(guide.index());
    choice = -1;
    retry = false;
    static constexpr Prompt flight{{"新回合，买 $1,200 机票飞往西岸。", "Fly west for $1,200 before rolling."},
                                   {"购买机票并起飞", "Book and fly"}};
    const auto& prompt = topicId == tutorial ? first[i] : i == 2 ? flight : lessons[topicId][i];
    hint = prompt.hint;
    action = prompt.action;
    if (topicId == tutorial) {
        if (i == 4) {
            me.space = 4;
            g.phase = Phase::Card;
            g.card = 6;
        }
        if (i == 5) g.deeds[1].owner = 1;
    }
    if (i) return;
    if (topicId == estates || topicId == int(Module::Auctions)) {
        if (topicId == estates) g.deeds[1].owner = 0;
        me.space = 3;
        g.phase = Phase::Offer;
    } else if (topicId == cards) {
        me.space = 4;
        g.phase = Phase::Card;
        g.card = 11;
        me.keys = 1;
    } else if (topicId == victory) {
        me.cash = 10;
        me.space = 1;
        g.deeds[1].owner = 1;
        g.phase = Phase::Arrived;
    } else if (topicId == int(Module::Trading))
        g.deeds[3].owner = 1;
    else if (topicId == int(Module::Abilities))
        me.space = 26;
    else if (topicId == int(Module::Transport)) {
        me.space = 2;
        g.phase = Phase::Junction;
        g.steps = 3;
        g.dice = {1, 2};
    } else if (topicId == int(Module::Freight)) {
        me.space = 10;
        g.phase = Phase::Dock;
        g.journey.offered = true;
    } else if (topicId == int(Module::Districts) || topicId == int(Module::Development)) {
        me.space = 3;
        g.deeds[3].owner = 0;
        if (topicId == int(Module::Districts)) {
            g.deeds[1] = {0, 1, false, Use::Shop};
            g.journey.volume[0] = 3;
        }
    }
}
void Lesson::apply() {
    if (moving || guide.done()) return;
    retry = false;
    const int step = guide.target();
    auto& g = game;
    auto& me = g.players[0];
    const auto roll = [&](int who, int from, int n) {
        g.turn = who;
        g.players[who].space = from;
        g.phase = Phase::Ready;
        g.guided = n;
        g.roll();
        moving = true;
    };
    const auto buy = [&]() {
        if (g.choose(true)) {
            building = g.position();
            construction = 0;
        }
    };
    const auto settle = [&](int day) {
        g.turn = 1;
        g.day = day;
        g.phase = Phase::Ending;
        g.advance();
    };
    building = -1;
    if (topicId == tutorial) {
        switch (step) {
        case 0: roll(0, 0, 3); break;
        case 1: buy(); break;
        case 2: roll(1, 0, 3); break;
        case 3:
            g.turn = 0;
            g.phase = Phase::Offer;
            buy();
            break;
        case 4: g.flip(); break;
        case 5: roll(0, 27, 2); break;
        case 6: assets = true; break;
        case 7: settle(15); break;
        }
        result = {"完成了第一局！", "First game complete!"};
    } else if (topicId == estates) {
        g.phase = Phase::Offer;
        buy();
        result = {"已集齐同色街区", "Property set complete"};
    } else if (topicId == cards) {
        if (!step)
            g.flip();
        else {
            g.phase = Phase::Ready;
            g.useKey();
        }
        result = {"恢复自由，下次可以出发。", "Free to move again."};
    } else if (topicId == controls) {
        if (!step) {
            g.phase = Phase::Ending;
            g.advance();
        } else
            roll(1, 0, 3);
        result = {"交接成功", "Turn handed over"};
    } else if (topicId == victory) {
        if (!step)
            g.advance();
        else
            settle(15);
        result = {"两位玩家一起完成了比赛", "Both players finished"};
    } else
        switch (Module(topicId)) {
        case Module::Items:
            if (!step)
                g.shop(0);
            else {
                g.use(0, 5);
                g.roll();
                moving = true;
            }
            result = {"准确抵达香港", "Reached Hong Kong"};
            break;
        case Module::Abilities:
            if (step) roll(0, 26, 2);
            result = {"起点工资共 $2,400", "Salary of $2,400"};
            break;
        case Module::Auctions:
            if (!step)
                g.choose(false);
            else {
                g.bid(0, 640);
                g.bid(1, 540);
                building = 3;
                construction = 0;
            }
            result = {"以 $640 买下高雄", "Won the plot for $640"};
            break;
        case Module::Trading:
            if (!step)
                g.propose({1, -1, 3, 1000, 0});
            else
                g.respond(1, true);
            result = {"交易完成，获得高雄", "Trade complete"};
            break;
        case Module::Transport:
            if (!step)
                g.routeChoice(Ride::Metro);
            else if (step == 1) {
                g.journey = {.map = g.journey.map};
                me.space = 10;
                g.phase = Phase::Junction;
                g.steps = 4;
                g.routeChoice(Ride::Boat);
            } else {
                g.journey = {.map = g.journey.map};
                g.phase = Phase::Ready;
                g.dice = {};
                g.steps = 0;
                me.boarding = 3;
                g.fly(19);
            }
            moving = true;
            result = {"落地后可以正常掷骰", "Roll after landing"};
            break;
        case Module::Branches:
            if (!step)
                roll(0, 0, 5);
            else {
                g.routeChoice(Ride::Branch);
                moving = true;
            }
            result = {"支路通往船坞", "Branch to Slipway"};
            break;
        case Module::Stocks:
            if (!step)
                g.trade(0, 10);
            else {
                g.market[0].history.back() += 20;
                g.trade(0, -10);
            }
            result = {"这笔投资赚了 $200", "Profit of $200"};
            break;
        case Module::Lottery:
            if (!step)
                g.buyTicket({1, 3, 8});
            else {
                g.untilDraw = 1;
                settle(7);
            }
            result = {"已自动核对中奖号码", "Draw complete"};
            break;
        case Module::Development:
            if (!step) {
                g.develop(3, int(Use::Shop));
                building = 3;
                construction = 0;
            } else
                roll(1, 0, 4);
            result = {"商场收入 $120", "Mall income $120"};
            break;
        case Module::Freight:
            if (!step)
                g.loadCargo(0);
            else {
                me.space = me.cargo.goal - 1;
                g.phase = Phase::Walking;
                g.steps = 1;
                moving = true;
            }
            result = {"押金已退，赚了 $800", "Bond returned and $800 earned"};
            break;
        case Module::Licences:
            if (!step)
                g.tender(2);
            else {
                g.bid(0, 400);
                g.bid(1, 0);
            }
            result = {"取得七天经营权", "Seven-day concession won"};
            break;
        case Module::Districts:
            if (!step) {
                g.develop(3, int(Use::Factory));
                building = 3;
                construction = 0;
            } else
                settle(1);
            result = {"城区升到一级", "District reached level 1"};
            break;
        case Module::Economy:
            if (!step) settle(5);
            result = headlines[g.news];
            break;
        default: break;
        }
    motion = 0;
    guide.accept(step);
    if (!moving) prepare();
}
float Lesson::progress() const {
    float d = game.phase == Phase::Rolling   ? 1.45f
              : game.phase == Phase::Rolled  ? 1.f
              : game.inTransit()             ? 3.85f
              : game.phase == Phase::Arrived ? .8f
                                             : .45f;
    return std::clamp(motion / d, 0.f, 1.f);
}
// Some lessons ask the player to choose a real amount, route or action.
bool Lesson::hasChoice() const {
    if (guide.done() || moving) return false;
    const auto i = guide.index();
    if (topicId == tutorial) return i == 1 || i == 3 || i == 6;
    if (topicId == estates || topicId == int(Module::Transport) || topicId == int(Module::Trading)) return true;
    if (topicId == int(Module::Freight) || topicId == int(Module::Development) ||
        topicId == int(Module::Districts) || topicId == int(Module::Stocks) || topicId == int(Module::Lottery))
        return !i;
    if (topicId == int(Module::Auctions) || topicId == int(Module::Items) || topicId == int(Module::Branches))
        return i == 1;
    return false;
}
int Lesson::solution() const {
    return (topicId + int(guide.index())) % 2;
}
Label Lesson::option(int n) const {
    const int i = int(guide.index());
    const bool correct = n == solution();
    if (topicId == tutorial || topicId == estates) {
        if (i == 6) return correct ? Label{"我的地产  A", "Properties  A"} : Label{"记录  H", "History  H"};
        return correct ? action : Label{"放弃", "Pass"};
    }
    if (topicId == int(Module::Items)) return correct ? Label{"5 步", "5 steps"} : Label{"8 步", "8 steps"};
    if (topicId == int(Module::Trading))
        return correct ? (i ? Label{"接受交易", "Accept"} : Label{"付 $1,000", "Pay $1,000"})
                       : (i ? Label{"拒绝交易", "Decline"} : Label{"收 $1,000", "Ask $1,000"});
    if (topicId == int(Module::Development) || topicId == int(Module::Districts))
        return correct ? action : Label{"建银行", "Build bank"};
    if (topicId == int(Module::Transport)) {
        if (i == 2) return correct ? Label{"$1,200", "$1,200"} : Label{"$2,500", "$2,500"};
        return correct ? action : Label{"继续步行", "Walk"};
    }
    if (topicId == int(Module::Branches)) return correct ? Label{"支路", "Branch"} : Label{"主路", "Main road"};
    if (topicId == int(Module::Stocks))
        return correct ? Label{"10 股", "10 shares"} : Label{"100 股", "100 shares"};
    if (topicId == int(Module::Lottery))
        return correct ? Label{"1、3、8", "1, 3, 8"} : Label{"1、1、8", "1, 1, 8"};
    if (topicId == int(Module::Freight))
        return correct ? Label{"水果  $200", "Fruit  $200"} : Label{"珠宝  $2,000", "Gems  $2,000"};
    return correct ? Label{"$640", "$640"} : Label{"$540", "$540"};
}
bool Lesson::select(int n) {
    if (!hasChoice() || autoplay || n < 0 || n > 1) return false;
    choice = n;
    retry = n != solution();
    return !retry;
}
void Lesson::update(float seconds) {
    if (guide.paused()) return;
    clock += seconds;
    construction = std::min(1.f, construction + seconds);
    if (!moving) {
        if (hasChoice() && autoplay && guide.fraction() > .31f) choice = solution();
        if (guide.advance(seconds)) apply();
        return;
    }
    motion += seconds;
    if (progress() < 1) return;
    motion = 0;
    game.advance();
    if (game.phase != Phase::Rolling && game.phase != Phase::Rolled && game.phase != Phase::Walking &&
        game.phase != Phase::Arrived) {
        moving = false;
        prepare();
    }
}
} // namespace rich
