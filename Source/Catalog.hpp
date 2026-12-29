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
inline constexpr Label routes[]{{"经典环线", "Classic"},
                                {"神州高铁", "Grand Tour"},
                                {"海岛假日", "Island Hop"},
                                {"海湾都市圈", "Bay Metropolis"}};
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
inline constexpr std::array<Tile, 64> bay = [] {
    constexpr Label names[]{{"海关", "Customs"},       {"望潮湾", "Tidewatch"},  {"海事馆", "Maritime"},
                            {"南湾", "Southport"},     {"货栈", "Quayside"},     {"珍珠湾", "Pearl Bay"},
                            {"启航路", "Sailing"},     {"海星湾", "Starfish"},   {"海风里", "Seabreeze"},
                            {"珊瑚湾", "Coral Bay"},   {"南码头", "South Dock"}, {"水手街", "Sailors"},
                            {"帆影路", "Sails"},       {"鱼市", "Fish Market"},  {"灯塔角", "Beacon"},
                            {"船坞", "Slipway"},       {"监狱", "Jail"},         {"西门", "West Gate"},
                            {"西站", "West Rail"},     {"机坪区", "Airfield"},   {"钢铁街", "Ironworks"},
                            {"车城", "Motor City"},    {"铸造街", "Foundry"},    {"新港", "New Port"},
                            {"齿轮街", "Gears"},       {"星火坊", "Spark"},      {"西码头", "West Dock"},
                            {"蓝领街", "Blue Collar"}, {"仓前街", "Front Yard"}, {"工场集市", "Works Market"},
                            {"窑湾", "Kiln Bay"},      {"旧厂房", "Old Mill"},   {"中央公园", "Central Park"},
                            {"凯旋门", "Victory"},     {"北站", "North Rail"},   {"云顶", "Summit"},
                            {"银库街", "Treasury"},    {"中央站", "Central"},    {"证券街", "Exchange"},
                            {"博物馆", "Museum"},      {"剧院路", "Theatre"},    {"大都会", "Metropolis"},
                            {"北码头", "North Dock"},  {"会展城", "Expo City"},  {"商务街", "Offices"},
                            {"黄金街", "Gold Street"}, {"新天地", "New Town"},   {"金融街", "Finance"},
                            {"警局", "Police"},        {"东门", "East Gate"},    {"东站", "East Rail"},
                            {"白沙湾", "White Bay"},   {"椰林区", "Coconut"},    {"蓝湾", "Blue Bay"},
                            {"彩虹滩", "Rainbow"},     {"日出湾", "Sunrise"},    {"海洋馆", "Aquarium"},
                            {"月亮岛", "Moon Isle"},   {"东码头", "East Dock"},  {"落日湾", "Sunset"},
                            {"花园街", "Gardens"},     {"度假村", "Resort"},     {"沙滩街", "Beach Walk"},
                            {"观景台", "Lookout"}};
    static_assert(std::size(names) == 64);
    std::array<Tile, 64> tiles{};
    for (int n = 0; n < 64; ++n) {
        const int district = n / 16;
        const int value = 900 + district * 570 + ((n * 13 + 3) % 16) * 110;
        tiles[n] = {names[n], Kind::City, value, value * 8 / 100};
    }
    tiles[0] = board[0];
    tiles[16] = board[7];
    tiles[32] = board[14];
    tiles[48] = board[21];
    for (int d = 0; d < 4; ++d) {
        const int b = d * 16;
        tiles[b + 6] = d % 2 == 0 ? board[4] : board[10];
        tiles[b + 8] = d == 0 ? toll : d == 1 ? shield : d == 2 ? bank : pool;
        tiles[b + 14] = d % 2 == 0 ? board[2] : board[10];
    }
    tiles[27] = boost;
    tiles[59] = shield;
    return tiles;
}();
inline constexpr std::span<const Tile> maps[]{board, rail, islands, bay};
inline constexpr int spaces = int(board.size());
inline constexpr int jail = 7;
inline constexpr int salary = 2000;
inline constexpr int maxLevel = 5;
inline constexpr int ticketCost = 300;
inline constexpr int basePot = 5000;

enum class Item { Dice, Barrier, Discount, Shield, Key, Seal, Takeover, Count };
struct Product {
    Label name, description;
    int price;
};
inline constexpr std::array<Product, int(Item::Count)> products{
    {{{"遥控骰", "Loaded dice"}, {"掷骰前指定 2 至 12 步", "Choose a total from 2 to 12."}, 1200},
     {{"路障", "Barricade"},
      {"放在前方 1 至 12 格，拦下首位经过的对手", "Stop the first rival to cross a chosen space."},
      650},
     {{"折租卡", "Half rent"}, {"付租时选择是否减半", "Decide when rent is due."}, 450},
     {{"免租卡", "Rent shield"}, {"付租时选择是否全免", "Cancel one rent payment."}, 1350},
     {{"出狱卡", "Jail pass"}, {"入狱后点击使用，免去剩余刑期", "Use before rolling to leave jail."}, 850},
     {{"停业卡", "Closure"}, {"暂停对手一处地产的下一次收租", "Close a rival property for one visit."}, 950},
     {{"收购卡", "Buyout"},
      {"按地价及等级估值的 150% 收购对手未抵押地产", "Acquire an active deed at 150% of its cost."},
      2400}}};
inline constexpr int itemCount = int(products.size());
enum class Use { Home, Shop, Hotel, Bank, Factory, Landmark };
struct Zoning {
    Label name, description;
    int cost;
};
inline constexpr std::array<Zoning, 6> developments{
    {{{"住宅", "Home"}, {"普通租金，无改造费", "Standard rent, no fee."}, 0},
     {{"商场", "Mall"}, {"对手经过时获得 $120 营业额", "Earn $120 per rival passing."}, 550},
     {{"酒店", "Hotel"}, {"租金增加 50%，节假日翻倍", "150% rent, doubled on holidays."}, 900},
     {{"银行", "Bank"}, {"每天获得 $100 利息", "Collect $100 daily interest."}, 1200},
     {{"工厂", "Factory"}, {"每天产值随新能源车股价变动", "Daily income tracks New Energy Auto."}, 900},
     {{"地标", "Landmark"}, {"同街区连片租金再加 25%，不叠加", "Add 25% rent to your district, once."}, 1800}}};
inline constexpr Label headlines[]{{"平稳市况", "Steady market"}, {"高铁开通", "New railway"},
                                   {"黄金假期", "Holiday rush"},  {"楼市升温", "Building boom"},
                                   {"股市回调", "Correction"},    {"沿海风暴", "Coastal storm"}};
inline constexpr Label actors[]{{"阿柴", "Shiba"}, {"猫老板", "Boss Cat"}, {"小青蛙", "Froggy"},
                                {"紫兔", "Bunny"}, {"橘虎", "Tiger"},      {"胖达", "Panda"},
                                {"小桃", "Peach"}, {"棕熊", "Bear"}};
inline constexpr Label perks[]{{"道具八折", "20% off items"},
                               {"每日持股分红", "Daily stock dividends"},
                               {"起点多领 $400", "Extra $400 salary"},
                               {"抽卡奖励 $200", "Cards give $200"},
                               {"升级八折", "20% off upgrades"},
                               {"银行利息翻倍", "Double bank interest"},
                               {"彩票优惠 $100", "Save $100 per ticket"},
                               {"实付租金八折", "Pay 20% less rent"}};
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
