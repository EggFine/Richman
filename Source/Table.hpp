#pragma once

#include "Lan.hpp"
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
    Info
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
    Next
};
struct Button {
    Rect box;
    Action action;
    int value;
};

std::string number(Money n);
std::string cash(Money n);
std::string ticketText(Ticket t);
Rect cell(int i, int size = spaces);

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
    void pointer(Point at) {
        mouse = at;
        if (atTitle && at.x >= 0) choice = -1;
    }
    bool clickable() const;
    void click(Point at);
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
    int self() const { return online() ? lan.seat() : 0; }
    bool mine() const { return self() == g.turn && !g.current().out && !g.current().bot; }
    bool menuLoaded{}, atTitle{}, resumable = true, stopping{}, fromTitle{}, lanMenu{}, helpFromMenu{},
                                  resetFromRoom{};
    int choice{};
    void menu();
    void menuKey(SDL_Keycode);
    void backdrop();
    void saveOptions();
    void newGame();
    void startSession();
    void actorBadge();
    void turnPanel();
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
    Rect square(int i) const { return cell(i, g.size()); }
    void standings();
    void ranking();
    int occupancy(int i) const;
    void effects();
    void scenery(float edge);
    void particles(Point center, float t, int count, bool shower = false);
    int burstTile = -1;
    float burst{}, landTime{}, pageTime = 1, turnTime = 1;
    std::array<float, 40> hover{};
    Page painted = Page::Board;
    float slide{};
    bool spectatorCard{};

    fs::path file;
    Sound* audio;
    Point mouse{-1, -1};
    std::vector<Button> buttons;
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

    void boardView();
    void tile(int);
    void center();
    void tokens();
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
