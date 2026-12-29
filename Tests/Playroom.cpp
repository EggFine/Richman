#include "Table.hpp"
#include <SDL3/SDL_main.h>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace rich;
#define CHECK(x)                                                                                                 \
    do {                                                                                                         \
        if (!(x)) throw std::runtime_error(std::to_string(__LINE__) + " " + #x);                                 \
    } while (false)
int main(int argc, char** argv) try {
    be::VideoSystem video;
    be::Window window("Family guide", canvas);
    be::Renderer2D r(window, canvas);
    auto output = argc > 1 ? be::fromUtf8(argv[1]) : fs::path{};
    if (!output.empty()) fs::create_directories(output);
    const bool reel = argc > 2 && std::string_view(argv[2]) == "--reel";
    Sound audio(be::basePath() / "Assets");
    std::ofstream track;
    if (reel) track.open(output / "audio.f32le", std::ios::binary);
    int index = 0;
    auto frame = [&](Table& t, const char* name, int frames = 24) {
        t.pointer({-1, -1});
        for (int i = 0; i < (reel ? frames : 1); ++i) {
            t.tick(reel ? 1.f / 30 : .34f);
            t.draw();
            if (reel) {
                std::array<float, 3200> samples;
                audio.mixer().feed();
                audio.mixer().render(samples.data(), 1600);
                track.write(reinterpret_cast<const char*>(samples.data()), sizeof(samples));
                r.capture(output / (std::to_string(index++) + ".png"));
            } else if (!output.empty())
                r.capture(output / (std::string(name) + ".png"));
            r.present();
        }
    };
    Game g(91);
    Table t(r, g, {}, reel ? &audio : nullptr);
    t.openMenu(false);
    frame(t, "menu", 52);
    t.click({198, 694});
    CHECK(t.page() == Page::Roster);
    frame(t, "roster", 40);
    t.click({571, 199});
    CHECK(t.acceptsName());
    t.enterText("小雨");
    t.key(SDLK_RETURN);
    frame(t, "named", 19);
    t.click({877, 268});
    frame(t, "swapped", 18);
    t.click({1130, 269});
    frame(t, "colors", 15);
    t.click({967, 785});
    CHECK(t.page() == Page::Room);
    frame(t, "setup", 34);
    t.click({776, 181});
    CHECK(t.page() == Page::Switchboard);
    frame(t, "switches", 45);
    t.click({235, 557});
    CHECK(t.page() == Page::Confirmation);
    frame(t, "changes", 34);
    t.click({510, 603});
    frame(t, "minimal", 10);
    t.click({833, 266});
    CHECK(t.page() == Page::Handbook);
    frame(t, "info", 48);
    t.key(SDLK_ESCAPE);
    CHECK(t.page() == Page::Switchboard);
    frame(t, "extras", 12);
    t.click({1107, 795});
    CHECK(t.page() == Page::Room);
    frame(t, "basic", 20);
    t.click({714, 551});
    CHECK(t.page() == Page::PassPad && t.state().hotSeat() && !t.state().rules.flags && t.state().map == 0);
    CHECK(t.state().rules.styles[0].nickname == "小雨" && t.state().actor(1) == 2 && t.state().color(1) == 2);
    frame(t, "handoff", 56);
    t.navigate(be::Navigation::Confirm);
    CHECK(t.page() == Page::Board);
    frame(t, "home", 50);
    for (auto k : {SDLK_Y, SDLK_B, SDLK_S, SDLK_T, SDLK_D, SDLK_L}) {
        t.key(k);
        CHECK(t.page() == Page::Board);
    }
    auto state = t.state().save();
    t.key(SDLK_F1);
    frame(t, "context", 45);
    t.key(SDLK_ESCAPE);
    CHECK(t.page() == Page::Board);
    frame(t, "returned", 10);
    t.click({939, 835});
    CHECK(t.page() == Page::Shelf);
    frame(t, "more", 38);
    t.key(SDLK_ESCAPE);
    t.key(SDLK_F6);
    frame(t, "large", 23);
    t.key(SDLK_F6);
    t.key(SDLK_F1);
    frame(t, "base-guide", 9);
    t.click({968, 769});
    CHECK(t.page() == Page::Exercise);
    frame(t, "lesson", 49);
    t.key(SDLK_SPACE);
    frame(t, "rolling", 30);
    frame(t, "rolling-two", 81);
    if (!reel)
        for (int i = 0; i < 50; ++i) t.tick(.1f);
    frame(t, "lesson-buy", 44);
    t.key(SDLK_2);
    frame(t, "retry", 24);
    t.key(SDLK_1);
    frame(t, "correct", 21);
    t.key(SDLK_SPACE);
    frame(t, "learn-rent", 53);
    t.key(SDLK_ESCAPE);
    CHECK(t.page() == Page::Handbook);
    t.key(SDLK_ESCAPE);
    CHECK(t.page() == Page::Board && t.state().save() == state);
    frame(t, "return", 12);
    t.key(SDLK_SPACE);
    CHECK(t.state().phase == Phase::Rolling);
    frame(t, "dice", 35);
    if (reel) {
        frame(t, "path", 83);
        frame(t, "dest", 67);
        std::cout << "Captured " << index << " gameplay frames\n";
        return 0;
    }
    for (int i = 0; i < 250 && t.page() != Page::PassPad; ++i) {
        t.tick(.15f);
        if (t.page() == Page::Card) t.key(SDLK_SPACE);
        if (t.state().phase == Phase::Offer) t.key(SDLK_P);
    }
    CHECK(t.page() == Page::PassPad && t.state().turn == 1);
    frame(t, "second");
    t.key(SDLK_SPACE);
    t.key(SDLK_SPACE);
    CHECK(t.state().phase == Phase::Rolling);
    Game city(91, bayMap, 8, 8);
    Family family;
    family.goal = Goal::Friendly;
    CHECK(city.configure(family));
    for (int i = 0; i < 8; ++i) city.players[i].space = i * 7;
    city.deeds[1].owner = 0;
    city.deeds[17] = {2, 2, false, Use::Home};
    city.deeds[23] = {5, 5, false, Use::Home};
    Table coast(r, city);
    frame(coast, "bay");
    coast.key(SDLK_C);
    coast.key(SDLK_C);
    frame(coast, "map");
    city.players[0].space = 2;
    city.phase = Phase::Offer;
    Table offer(r, city);
    frame(offer, "offer");
    offer.key(SDLK_A);
    frame(offer, "assets");
    offer.key(SDLK_F1);
    frame(offer, "asset-help");
    offer.key(SDLK_ESCAPE);
    CHECK(offer.page() == Page::Assets);
    offer.key(SDLK_ESCAPE);
    CHECK(offer.page() == Page::Board);
    auto auction = city;
    auction.rules.flags = bit(Module::Auctions);
    auction.phase = Phase::Offer;
    CHECK(auction.choose(false));
    Table bids(r, auction);
    for (int i = 0; i < 8; ++i) {
        CHECK(bids.page() == Page::Auction && bids.state().localSeat() == i);
        bids.key(SDLK_P);
        if (i < 7) {
            CHECK(bids.page() == Page::PassPad);
            bids.key(SDLK_SPACE);
        }
    }
    CHECK(bids.state().phase == Phase::Ending);
    Game game(91, 0, 2, 2);
    family.flags = bit(Module::Trading);
    CHECK(game.configure(family));
    game.deeds[3].owner = 1;
    CHECK(game.propose({1, -1, 3, 1000, 0}));
    Table deal(r, game);
    frame(deal, "proposal");
    CHECK(deal.page() == Page::Negotiation && deal.state().localSeat() == 1);
    deal.click({518, 634});
    CHECK(deal.page() == Page::PassPad && deal.state().localSeat() == 0);
    Table help(r, Game(22));
    help.openMenu(false);
    frame(help, "title");
    help.click({210, 606});
    CHECK(help.page() == Page::Help);
    frame(help, "guide");
    help.click({685, 445});
    frame(help, "metro-info");
    CHECK(help.page() == Page::Handbook);
    help.click({544, 771});
    CHECK(help.page() == Page::Exercise);
    frame(help, "demo");
    help.key(SDLK_SPACE);
    for (int i = 0; i < 55; ++i) help.tick(.1f);
    frame(help, "paused");
    help.key(SDLK_SPACE);
    for (int i = 0; i < 51; ++i) help.tick(.1f);
    frame(help, "metro-demo");
    help.key(SDLK_ESCAPE);
    help.key(SDLK_ESCAPE);
    help.key(SDLK_ESCAPE);
    CHECK(help.page() == Page::Menu);
    help.navigate(be::Navigation::Down);
    frame(help, "focus");
    help.navigate(be::Navigation::Confirm);
    CHECK(help.page() == Page::Room);
    frame(help, "solo");
    help.click({712, 450});
    CHECK(help.page() == Page::GoalSelect);
    frame(help, "goals");
    help.key(SDLK_ESCAPE);
    help.key(SDLK_ESCAPE);
    help.key(SDLK_G);
    help.key(SDLK_F2);
    frame(help, "english");
    CHECK(help.page() == Page::Exercise);
    Game familyEight(4, 0, 8, 8);
    Family all;
    all.flags = Switches::all;
    CHECK(familyEight.configure(all));
    familyEight.players[0].keys = 1;
    Table group(r, familyEight);
    frame(group, "open");
    group.key(SDLK_B);
    frame(group, "shop");
    group.key(SDLK_F1);
    frame(group, "item-help");
    group.key(SDLK_ESCAPE);
    CHECK(group.page() == Page::Shop);
    group.key(SDLK_ESCAPE);
    frame(group, "wide");
    group.click({944, 824});
    frame(group, "all-features");
    CHECK(group.page() == Page::Shelf);
    group.key(SDLK_ESCAPE);
    group.key(SDLK_Y);
    frame(group, "travel");
    group.key(SDLK_ESCAPE);
    // Use physical hand-off controls through a complete local round.
    Game round(81, 0, 8, 8);
    CHECK(round.configure(Family{}));
    Table local(r, round);
    for (int i = 0; i < 8; ++i) {
        CHECK(local.state().turn == i);
        if (i > 0) CHECK(local.page() == Page::PassPad);
        if (local.page() == Page::PassPad) local.navigate(be::Navigation::Confirm);
        local.key(SDLK_SPACE);
        CHECK(local.state().phase == Phase::Rolling);
        for (int k = 0; k < 175 && local.page() != Page::PassPad; ++k) {
            local.tick(.18f);
            if (local.page() == Page::Card) local.key(SDLK_SPACE);
            if (local.state().phase == Phase::Offer) local.key(SDLK_P);
        }
    }
    CHECK(local.state().day == 2 && local.page() == Page::PassPad && local.state().turn == 0);
    local.key(SDLK_SPACE);
    auto snapshot = local.state().save();
    local.key(SDLK_V);
    CHECK(local.inReplay());
    local.key(SDLK_LEFT);
    local.key(SDLK_ESCAPE);
    CHECK(!local.inReplay() && snapshot == local.state().save());
    std::cout << "Hot seats, roster, trades, private auctions, guide, practice and input passed.\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
