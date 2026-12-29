#pragma once

#include "Lan.hpp"
#include "Animation/Timeline.hpp"
#include "Core/Replay.hpp"
#include "Network/Channel.hpp"
#include "UI/Guide.hpp"
#include "Platform/Gamepad.hpp"
#include "Lesson.hpp"
#include "Models.hpp"
#include "Sound.hpp"
#include "Platform/Paths.hpp"
#include "Renderer/Renderer2D.hpp"
#include <SDL3/SDL.h>
#include <filesystem>

namespace rich {
using Rect = be::Rect2D;
using Point = be::Point2D;
using Color = be::Color2D;
namespace fs = std::filesystem;
inline constexpr be::Extent canvas{1400, 900};

constexpr Color rgb(unsigned c, uint8_t a = 255) {
    return {uint8_t(c >> 16), uint8_t(c >> 8), uint8_t(c), a};
}
inline constexpr Color ink = rgb(0x152c4a), navy = rgb(0x0c203c), paper = rgb(0xfffbee), gold = rgb(0xffcf39),
                       blue = rgb(0x2381ed), red = rgb(0xe94650), grey = rgb(0x516883), green = rgb(0x07846b),
                       ice = rgb(0xcce2ef), white = rgb(0xffffff);
inline constexpr Color team[]{blue,          red,           rgb(0x079262), rgb(0x9352de),
                              rgb(0xe87918), rgb(0x008ba4), rgb(0xd44499), rgb(0x776343)};
enum Icon {
    Round,
    Dot,
    Die,
    Coin = 8,
    Orb,
    Question,
    TicketIcon,
    Car,
    Bars,
    Siren,
    Start,
    House,
    Chart,
    Calendar,
    Book,
    Volume,
    Silent,
    SpeedIcon,
    Gear,
    Cross,
    Arrow,
    Spark,
    Crown,
    Pin,
    Key
};
constexpr int symbolFor(Kind k) {
    constexpr int symbols[]{Start, House, TicketIcon, Orb,   Question, Bars,  Car,
                            Siren, Car,   Key,        Chart, Coin,     Crown, SpeedIcon};
    return symbols[int(k)];
}
enum class Page {
    Board,
    Menu,
    Quit,
    Room,
    Ranking,
    Stocks,
    Assets,
    Lotto,
    Result,
    Card,
    Debt,
    Winner,
    Settings,
    Reset,
    Forfeit,
    History,
    Help,
    Info,
    Shop,
    Negotiation,
    Auction,
    Defense,
    Business,
    Editor,
    Bulletin,
    Collection,
    TravelDesk,
    Switchboard,
    Roster,
    PassPad,
    Handbook,
    Exercise,
    Shelf,
    Confirmation,
    GoalSelect
};
enum class Action {
    Home,
    Resume,
    Solo,
    Multiplayer,
    Quit,
    Proceed,
    Rank,
    Rooms,
    Route,
    Seats,
    Race,
    Host,
    Join,
    Local,
    Launch,
    Leave,
    EditIP,
    Roll,
    Buy,
    Pass,
    Unlock,
    Flip,
    Close,
    Market,
    Properties,
    Lotto,
    Options,
    Help,
    History,
    Reset,
    Confirm,
    Forfeit,
    Language,
    Mute,
    MusicLevel,
    EffectLevel,
    Speed,
    Inspect,
    SelectStock,
    Fewer,
    More,
    Step,
    All,
    BuyShares,
    SellShares,
    Mortgage,
    Sell,
    Number,
    Pick,
    Purchase,
    Prev,
    Next,
    Store,
    Barter,
    Develop,
    AuctionBid,
    BidValue,
    Respond,
    DefenseChoice,
    ProductRow,
    BuyItem,
    UseItem,
    Aim,
    ChoosePeer,
    OfferPart,
    OfferMoney,
    SendDeal,
    DeedCycle,
    Zone,
    MoveTape,
    Replay,
    NetworkReplay,
    Playback,
    ReplayRate,
    ReplayExit,
    SmartView,
    RulesMode,
    CityView,
    RotateCity,
    CityPlot,
    FollowCity,
    OrbitHome,
    Quality,
    Daylight,
    CityZoom,
    EditBoard,
    LayoutCell,
    ResetLayout,
    WatchRoom,
    Rejoin,
    EditCode,
    Discover,
    ReadNews,
    Counter,
    Difficulty,
    ViewChoice,
    OpenCollection,
    CollectionItem,
    CollectionMode,
    CollectionLevel,
    CollectionLight,
    Travel,
    PickRide,
    TakeOrder,
    TakeFlight,
    LeaseBid,
    DeskTab,
    DeskPage,
    TrackEdit,
    RouteEdit,
    PathBend,
    ReverseRoute,
    SwapStation,
    ShareMap,
    PasteMap,
    ChangeCash,
    ChangeSalary,
    EditRoutes,
    Couch,
    Loadout,
    SetGoal,
    ChoosePreset,
    ToggleModule,
    ApplyModules,
    Roster,
    ChangeSeat,
    ChangeFace,
    ChangeColor,
    ChangeName,
    FinishName,
    TakeSeat,
    Shelf,
    HowTo,
    Chapter,
    Learn,
    Demonstrate,
    TryStep,
    PauseDemo,
    ReplayDemo,
    EndDemo,
    PickLesson,
    TextScale,
    Narrate,
    Browse,
    Tips
};
struct Button {
    Action action;
    int value;
    bool operator==(const Button&) const = default;
};

std::string number(Money n);
std::string cash(Money n);
std::string ticketText(Ticket t);

class Table {
  public:
    Table(be::Renderer2D&, Game, fs::path saveFile = {}, Sound* = nullptr, unsigned short port = gamePort);
    const Game& state() const { return g; }
    Page page() const;
    void openMenu(bool hasSave);
    bool quitting() const { return stopping; }
    void tick(float seconds);
    unsigned short roomPort() const { return lan.port(); }
    bool connected() const { return lan.status() != Lan::Status::Offline; }
    void draw();
    void scrub(Point at);
    void pan(Point delta);
    Point plotCenter(int index) const {
        const auto q = director.frame.view.project(plotPoint(index, g.size()) + glm::vec3(0, .42f, 0));
        return {q.x, q.y};
    }
    int camera() const { return director.strategy ? 2 : director.follow ? 0 : 1; }
    void navigate(be::Navigation);
    bool acceptsName() const { return page() == Page::Roster && nameEntry >= 0; }
    void enterText(std::string_view);
    int inputRound() const { return controllerEpoch; }
    std::string readAloud();
    bool largePrint() const { return largeText; }
    void pointer(Point at) {
        if (at.x >= 0) buttons.blur();
        mouse = at;
        if (atTitle && at.x >= 0) choice = -1;
    }
    bool clickable() const;
    void click(Point at);
    bool inReplay() const { return replaying(); }
    void key(SDL_Keycode key);
    void scroll(int direction);
    void warn() { saveFailed = true; }
    bool failed() const { return saveFailed; }

  private:
    be::Renderer2D& r;
    Game g;
    Models models;
    Lan lan;
    std::optional<Game> solo;
    unsigned short preferredPort;
    int route{}, seats = 2;
    bool sprint{}, editing{};
    std::string address, ip;
    bool online() const { return lan.status() == Lan::Status::Playing; }
    int self() const {
        return online()                                      ? lan.seat()
               : replaying() && replayLan && replaySeat >= 0 ? replaySeat
               : replaying()                                 ? 0
                                                             : g.localSeat();
    }
    bool mine() const {
        return !replaying() && !observer() && self() == g.turn && !g.current().out && !g.current().bot;
    }
    Family settings;
    std::array<bool, maxPlayers> computer{false, true, true, true, true, true, true, true};
    bool couch{}, largeText{}, narrator{}, firstTips = true, fullGuide{}, familySetup{};
    int nameEntry = -1, controllerEpoch{}, activeTopic = -1, returnTopic = -1;
    std::string editingName, speech;
    Flags suggested{}, seenTips{};
    Page returnPage = Page::Menu, lessonReturn = Page::Help;
    std::optional<Lesson> lesson;
    CityDirector lessonDirector;
    void familyView();
    void familyAction(Action, int);
    void rosterView();
    void switchesView();
    void familySide();
    void transfer();
    void seatPanel();
    void quickShelf();
    void article();
    void catalog();
    void openArticle(int);
    void startLesson(int, bool);
    void lessonTick(float);
    void lessonView();
    void focusBorder();
    bool familyKey(SDL_Keycode);
    void enterSetup();
    void helpBack();
    void restoreSetup();
    void accessPrefs(bool);
    bool gate(Action) const;
    void announce();
    void customGoal();
    int currentTopic() const;
    void helpButton(float, float);
    bool menuLoaded{}, atTitle{}, resumable = true, stopping{}, fromTitle{}, lanMenu{}, helpFromMenu{},
                                  resetFromRoom{};
    int choice{};
    void menu();
    void menuKey(SDL_Keycode);
    void backdrop();
    void saveOptions();
    void newGame();
    void startSession();
    void advanceTurn();
    bool canStep() const;
    bool manual() const { return g.pace == Pace::Step; }
    std::string paceLabel() const;
    void roomView();
    void roomAction(Action, int);
    void network();
    void leaveRoom();
    void resetView();
    void roomKey(SDL_Keycode);
    void standings();
    void ranking();
    void particles(Point center, float t, int count, bool shower = false);
    int burstTile = -1;
    float burst{}, landTime{}, pageTime = 1, turnTime = 1;
    Page painted = Page::Board;
    float slide{};
    bool spectatorCard{};

    fs::path file;
    Sound* audio;
    Point mouse{-1, -1};
    be::ui::Controls<Button> buttons;
    be::animation::Player animation;
    bool smart{}, transitEnabled = true;
    int initialCamera{}, previewRoute{}, deskTab{}, deskPage{}, editSide = -1;
    RoutePlan routePlan;
    std::string editorNotice;
    void cameraMode(int);
    void routing();
    void travelView();
    void transitLabels();
    void travelKey(SDL_Keycode);
    void travelAction(Action, int);
    bool deciding() const { return g.phase == Phase::Junction || g.phase == Phase::Dock; }
    std::string hubName(int) const;
    CityDirector director;
    float cityClock{}, buildTime = 1;
    int buildPlot = -1;
    bool upgrading{}, highQuality{};
    void simulate(float seconds);
    void toggleCity();
    void cityPanel();
    void cityWeather();
    void cityFocus(int index);
    void saveView();

    be::animation::Player liveClock;
    be::Replay lanTape;
    bool replayLan{}, soloFull{};
    int replaySeat = -1, recordedSeat = -1;
    void archiveRoom();
    void loadRoomReplay();

    float decisionTime{}, towards{};
    float dragX = -1;
    int mode = 2, challenge = 1;
    int product{}, aim = 6, property = -1;
    Money bidAmount{};
    Proposal draft;
    bool pinEntry{};
    std::string pin;
    std::unique_ptr<be::net::Beacon> beacon;
    std::vector<std::string> rooms;
    float announcement{};
    size_t roomIndex{};
    void discovery(float seconds);
    bool observer() const { return online() ? lan.watching() : replaying() && replayLan && replaySeat < 0; }
    void restartClock();
    void bulletin();
    void marketView();
    void shopView();
    void auctionView();
    void dealView();
    void businessView();
    void defenseView();
    void marketAction(Action, int);
    void submit(Order);
    int cycleDeed(int owner, int from, int direction, bool allowNone) const;
    void setProduct(int index);
    void openMarket(Page next);
    void cityView();
    void collection();
    int specimen{}, sampleLevel = 2;
    bool architecture{}, nightPreview{};
    float azimuth = -.64f;
    void editorView();
    void editRoutes();
    void editStations();
    void editorAction(Action, int);
    be::Replay tape;
    std::optional<be::Replay> soloTape;
    std::optional<Game> live;
    bool replayTitle{}, running{}, tapeFull{};
    size_t cursor{};
    float rate = 1;
    void remember();
    void loadReplay();
    void replayAction(Action, int);
    void playbackBar();
    void playbackTick(float seconds);
    void restoreFrame(size_t, bool);
    bool replaying() const { return live.has_value(); }
    void saveReplay();
    std::vector<int> blueprint;
    int swapFrom = -1;
    void selectMap(int routeId);
    void storeMap();
    void loadMap();
    Page overlay = Page::Board;
    float time{}, elapsed{}, flash{};
    Money amount[maxPlayers]{}, prize{};
    int issued{}, bestMatch{};
    int selected{}, stock{}, offset{};
    Money quantity = 1, increment = 1;
    Ticket picks{};
    bool saveFailed{};

    std::string tr(std::string_view zh, std::string_view en) const { return std::string(g.english ? en : zh); }
    std::string name(int i) const;
    std::string caption(const Entry&) const;
    std::string tileName(int i) const { return std::string(g.tiles[i].name(g.english)); }
    std::string stockName(int i) const { return std::string(listings[i].name(g.english)); }

    void show(Page);
    void act(Action, int value = 0);
    void primary();
    float duration() const;
    int musicLevel = 6, effectLevel = 8;
    void syncSound();
    void sound(Cue cue, float gain = 1, float pitch = 1);
    void uiSound(Action);
    void changed(const Game& before);
    void checkpoint();

    // Shared drawing primitives, in logical canvas coordinates.
    void box(Rect, float radius, Color);
    void frame(Rect, float radius, Color fill, float depth = 5, Color edge = navy);
    void icon(int id, float x, float y, float size, double tilt = 0, Color tint = white);
    void face(int player, float x, float y, float size, double tilt = 0);
    void text(std::string_view, float x, float y, int size, Color color = ink, float align = .5f, float limit = 0,
              float tracking = 0);
    bool hot(Rect) const;
    void hit(Rect, Action, int value = 0);
    void button(Rect, std::string_view, Action, Color fill = gold, bool enabled = true, int value = 0,
                int size = 22);
    void circleButton(float x, float y, int sprite, Action, bool on = false);

    void side();
    void player(int);
    void feed(bool expanded);
    void dialog();
    void panel(Rect bounds, std::string_view title, int sprite, bool close = true);
    void pagination(int count, int rows, float y);
    void stocksView();
    void graph(int i, Rect, Color);
    void assetsView();
    void lotteryView();
    void resultView();
    void eventView();
    void detailsView();
    void optionsView();
};
} // namespace rich
