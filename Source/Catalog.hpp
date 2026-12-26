#pragma once

#include <array>
#include <span>
#include <cstdint>
#include <string_view>

namespace rich {
using Money = std::int64_t;
struct Label {
    std::string_view zh, en;
    constexpr std::string_view operator()(bool english) const { return english ? en : zh; }
};

enum class Kind {
    Start,
    City,
    Lotto,
    Fate,
    Chance,
    Jail,
    Park,
    Arrest,
    Ferry,
    Shield,
    Savings,
    Toll,
    Pool,
    Boost
};
struct Tile {
    Label name;
    Kind kind;
    int price{}, rent{};
    bool destination() const {
        return kind == Kind::City || kind == Kind::Start || kind == Kind::Park || kind == Kind::Lotto;
    }
};

// Clockwise from the bottom right. Indices are also used in save files.
inline constexpr std::array<Tile, 28> board{{
    {{"起点", "Start"}, Kind::Start},
    {{"台北", "Taipei"}, Kind::City, 800, 60},
    {{"大乐透", "Lotto"}, Kind::Lotto},
    {{"高雄", "Kaohsiung"}, Kind::City, 900, 70},
    {{"命运", "Fate"}, Kind::Fate},
    {{"香港", "Hong Kong"}, Kind::City, 1500, 120},
    {{"澳门", "Macao"}, Kind::City, 1400, 110},
    {{"监狱", "Jail"}, Kind::Jail},
    {{"深圳", "Shenzhen"}, Kind::City, 2000, 160},
    {{"广州", "Guangzhou"}, Kind::City, 1800, 150},
    {{"机会", "Chance"}, Kind::Chance},
    {{"长沙", "Changsha"}, Kind::City, 1600, 130},
    {{"武汉", "Wuhan"}, Kind::City, 1700, 140},
    {{"大乐透", "Lotto"}, Kind::Lotto},
    {{"免费停车", "Parking"}, Kind::Park},
    {{"成都", "Chengdu"}, Kind::City, 2200, 180},
    {{"重庆", "Chongqing"}, Kind::City, 2300, 190},
    {{"命运", "Fate"}, Kind::Fate},
    {{"西安", "Xi'an"}, Kind::City, 2400, 200},
    {{"南京", "Nanjing"}, Kind::City, 2600, 220},
    {{"杭州", "Hangzhou"}, Kind::City, 2800, 240},
    {{"被捕入狱", "Go to jail"}, Kind::Arrest},
    {{"青岛", "Qingdao"}, Kind::City, 3000, 260},
    {{"大连", "Dalian"}, Kind::City, 3200, 280},
    {{"机会", "Chance"}, Kind::Chance},
    {{"天津", "Tianjin"}, Kind::City, 3500, 300},
    {{"上海", "Shanghai"}, Kind::City, 4500, 400},
    {{"北京", "Beijing"}, Kind::City, 5000, 500},
}};
inline constexpr int maxPlayers = 8;
inline constexpr int seasonDays = 30;
inline constexpr Label routes[]{{"经典环线", "Classic"}, {"神州高铁", "Grand Tour"}, {"海岛假日", "Island Hop"}};
inline constexpr Tile ferry{{"快线", "Express"}, Kind::Ferry}, shield{{"保险", "Shield"}, Kind::Shield},
    bank{{"银行", "Bank"}, Kind::Savings}, toll{{"路桥费", "Toll"}, Kind::Toll},
    pool{{"聚宝盆", "Fund"}, Kind::Pool}, boost{{"加速", "Boost"}, Kind::Boost};
inline constexpr std::array<Tile, 40> rail{{board[0],
                                            board[1],
                                            board[2],
                                            {{"厦门", "Xiamen"}, Kind::City, 1100, 85},
                                            board[4],
                                            board[5],
                                            shield,
                                            board[6],
                                            {{"泉州", "Quanzhou"}, Kind::City, 1550, 125},
                                            ferry,
                                            board[7],
                                            board[8],
                                            board[9],
                                            board[10],
                                            toll,
                                            board[11],
                                            board[12],
                                            {{"南昌", "Nanchang"}, Kind::City, 1850, 150},
                                            board[13],
                                            bank,
                                            board[14],
                                            board[15],
                                            board[16],
                                            board[17],
                                            boost,
                                            board[18],
                                            board[19],
                                            board[20],
                                            {{"苏州", "Suzhou"}, Kind::City, 2900, 250},
                                            ferry,
                                            board[21],
                                            board[22],
                                            board[23],
                                            pool,
                                            board[24],
                                            board[25],
                                            shield,
                                            {{"济南", "Jinan"}, Kind::City, 3800, 330},
                                            board[26],
                                            board[27]}};
inline constexpr std::array<Tile, 36> islands{{board[0],
                                               {{"海口", "Haikou"}, Kind::City, 700, 60},
                                               shield,
                                               board[3],
                                               board[10],
                                               board[5],
                                               ferry,
                                               {{"三亚", "Sanya"}, Kind::City, 1550, 130},
                                               board[2],
                                               board[7],
                                               {{"北海", "Beihai"}, Kind::City, 1550, 120},
                                               board[4],
                                               toll,
                                               board[6],
                                               boost,
                                               {{"珠海", "Zhuhai"}, Kind::City, 1800, 140},
                                               board[8],
                                               bank,
                                               board[14],
                                               board[1],
                                               {{"花莲", "Hualien"}, Kind::City, 2100, 170},
                                               board[10],
                                               pool,
                                               {{"基隆", "Keelung"}, Kind::City, 2350, 190},
                                               ferry,
                                               board[13],
                                               {{"宁波", "Ningbo"}, Kind::City, 2900, 260},
                                               board[21],
                                               {{"舟山", "Zhoushan"}, Kind::City, 2900, 250},
                                               board[22],
                                               shield,
                                               board[23],
                                               board[4],
                                               toll,
                                               {{"烟台", "Yantai"}, Kind::City, 3900, 320},
                                               board[26]}};
inline constexpr std::span<const Tile> maps[]{board, rail, islands};
inline constexpr int spaces = int(board.size());
inline constexpr int jail = 7;
inline constexpr int salary = 2000;
inline constexpr int maxLevel = 5;
inline constexpr int ticketCost = 300;
inline constexpr int basePot = 5000;

struct Stock {
    Label name;
    int price, volatility; // Percent
};
inline constexpr std::array<Stock, 12> listings{{
    {{"企鹅科技", "Penguin Tech"}, 28, 15},
    {{"菊花手机", "Petal Mobile"}, 35, 18},
    {{"字节蹦蹦", "Byte Jump"}, 42, 20},
    {{"福报电商", "Fubo Mall"}, 18, 12},
    {{"东哥快递", "Dong Express"}, 22, 14},
    {{"酱香白酒", "Moutai Liquor"}, 50, 5},
    {{"奶茶之光", "Milky Tea"}, 15, 16},
    {{"新能源车", "New Energy Auto"}, 12, 25},
    {{"光伏能源", "Solar Energy"}, 8, 22},
    {{"宇宙银行", "Universe Bank"}, 6, 3},
    {{"平安保险", "Safe Insurance"}, 10, 6},
    {{"神奇制药", "Wonder Pharma"}, 32, 18},
}};
inline constexpr int stocks = int(listings.size());

enum class Effect { Cash, Collect, Shares, Travel, Key, Upgrade, Arrest, Repairs, Pay, Steps, Pot };
struct Card {
    Label title, detail;
    Effect effect;
    int amount{};
};
inline constexpr int perDeck = 18;
inline constexpr std::array<Card, 2 * perDeck> deck{{
    {{"彩票头奖", "Lucky ticket"}, {"赢得头奖，领取 $3,000", "Collect a $3,000 prize."}, Effect::Cash, 3000},
    {{"神秘遗产", "Inheritance"},
     {"远方亲戚留下了 $2,500", "Inherit $2,500 from a relative."},
     Effect::Cash,
     2500},
    {{"生日快乐", "Happy birthday"},
     {"对手送你 $500 生日礼金", "Receive $500 from your rival."},
     Effect::Collect,
     500},
    {{"股票分红", "Dividend"}, {"每股获得 $50 分红", "Receive $50 per share."}, Effect::Shares, 50},
    {{"穿越时空", "Time travel"}, {"时空隧道通往", "The portal leads to "}, Effect::Travel, 1},
    {{"免费度假", "Free holiday"}, {"免费前往", "Free holiday in "}, Effect::Travel, 1},
    {{"政府退税", "Tax refund"}, {"收到退税 $1,500", "Collect a $1,500 tax refund."}, Effect::Cash, 1500},
    {{"出狱自由卡", "Jail pass"},
     {"获得一张出狱卡，可免除剩余刑期", "Keep a pass to leave jail early."},
     Effect::Key},
    {{"房产升值", "Urban renewal"},
     {"随机升级一处房产，无可升级时获 $1,000", "Upgrade a property or get $1,000."},
     Effect::Upgrade},
    {{"慈善晚宴", "Charity dinner"},
     {"对手向你捐赠 $300", "Receive $300 from your rival."},
     Effect::Collect,
     300},
    {{"医疗费用", "Hospital bill"}, {"支付医疗费 $1,500", "Pay $1,500 in medical fees."}, Effect::Cash, -1500},
    {{"绑架入狱", "Kidnapped"}, {"被关进监狱，暂停两回合", "Go to jail for two turns."}, Effect::Arrest},
    {{"股市崩盘", "Market crash"}, {"每股损失 $30", "Lose $30 per share."}, Effect::Shares, -30},
    {{"车祸事故", "Collision"}, {"支付修车费 $800", "Pay $800 for car repairs."}, Effect::Cash, -800},
    {{"房产维修", "Typhoon repairs"},
     {"每处房产支付 $200 维修费", "Pay $200 per property."},
     Effect::Repairs,
     200},
    {{"诈骗陷阱", "Phone scam"}, {"遭遇诈骗，损失 $1,200", "Lose $1,200 to a scam."}, Effect::Cash, -1200},
    {{"败家一日", "Shopping spree"}, {"向对手支付 $400", "Give your rival $400."}, Effect::Pay, 400},
    {{"倒霉透顶", "Bad luck"}, {"后退三格", "Move back three spaces."}, Effect::Steps, -3},

    {{"投资回报", "Investment return"}, {"早期投资回报 $2,000", "Receive a $2,000 return."}, Effect::Cash, 2000},
    {{"彩票奖池膨胀", "Bigger jackpot"},
     {"彩票奖池增加 $3,000", "Add $3,000 to the jackpot."},
     Effect::Pot,
     3000},
    {{"神秘航班", "Mystery flight"}, {"搭乘免费航班飞往", "Free flight to "}, Effect::Travel, 1},
    {{"路边捡钱", "Street luck"}, {"捡到钱包，获得 $500", "Find $500 on the street."}, Effect::Cash, 500},
    {{"粉丝打赏", "Fan tips"}, {"对手为你的直播打赏 $250", "Your rival tips you $250."}, Effect::Collect, 250},
    {{"幸运前行", "Lucky leap"}, {"前进三格", "Advance three spaces."}, Effect::Steps, 3},
    {{"基金赎回", "Fund payout"}, {"定投到期，获得 $1,800", "Collect $1,800 from a fund."}, Effect::Cash, 1800},
    {{"出狱自由卡", "Jail pass"}, {"律师送你一张出狱卡", "Keep a pass to leave jail early."}, Effect::Key},
    {{"工程中标", "Winning bid"}, {"工程中标，获利 $2,200", "Collect $2,200 for a project."}, Effect::Cash, 2200},
    {{"地产翻新", "Renovation"},
     {"随机升级一处房产，无可升级时获 $1,000", "Upgrade a property or get $1,000."},
     Effect::Upgrade},
    {{"超速罚单", "Speeding ticket"}, {"超速罚款 $600", "Pay a $600 fine."}, Effect::Cash, -600},
    {{"酒驾入狱", "DUI arrest"}, {"被捕入狱，暂停两回合", "Go to jail for two turns."}, Effect::Arrest},
    {{"学区房税", "School tax"}, {"每处房产缴税 $150", "Pay $150 per property."}, Effect::Repairs, 150},
    {{"投资失败", "Bad investment"}, {"投资亏损 $1,000", "Lose $1,000 on a bad tip."}, Effect::Cash, -1000},
    {{"请客吃饭", "Dinner party"}, {"为对手买单，支付 $300", "Pay your rival $300."}, Effect::Pay, 300},
    {{"保险理赔", "Insurance premium"}, {"补交保费 $700", "Pay a $700 premium."}, Effect::Cash, -700},
    {{"迷路困扰", "Lost your way"}, {"后退两格", "Move back two spaces."}, Effect::Steps, -2},
    {{"强制遣返", "Deportation"}, {"不领工资，直接返回", "No salary. Return to "}, Effect::Travel, 0},
}};
} // namespace rich
