#include "Table.hpp"
#include <SDL3/SDL_main.h>
#include <iostream>
#include <fstream>
#include <algorithm>
#include <stdexcept>
using namespace rich;
#define CHECK(x)                                                                                                 \
    do {                                                                                                         \
        if (!(x)) throw std::runtime_error(std::to_string(__LINE__) + " " + #x);                                 \
    } while (false)

// A repeatable montage of actual controls. Each segment begins in a legal
// match state so transport can be inspected without waiting for a dice seed.
void demonstration(be::Renderer2D& renderer, const fs::path& dir) {
    Sound audio(be::basePath() / "Assets");
    std::ofstream track(dir / "audio.f32le", std::ios::binary);
    track.exceptions(std::ios::badbit | std::ios::failbit);
    int index = 0;
    const auto render = [&](Table& t, int n) {
        for (int j = 0; j < n; ++j) {
            t.tick(1.f / 30);
            t.draw();
            std::array<float, 3200> stereo;
            audio.mixer().feed();
            audio.mixer().render(stereo.data(), 1600);
            track.write(reinterpret_cast<const char*>(stereo.data()), sizeof(stereo));
            renderer.capture(dir / (std::to_string(index++) + ".png"));
            renderer.present();
        }
    };
    Game base(90, bayMap, 8, 1, true, true, true);
    base.day = 7;
    for (int i = 1; i < 8; ++i) base.players[i].space = i * 7;
    for (int i = 6; i < base.size(); ++i)
        if (base.city(i) && i % 4 == 0) base.deeds[i] = {i % 7 + 1, i % 5, false, Use(i % 6)};
    base.journey.volume = {5, 10, 6, 9};
    CHECK(base.shop(0) && base.use(0, 5));
    {
        Table t(renderer, base, {}, &audio);
        t.openMenu(true);
        render(t, 26);
        t.key(SDLK_RETURN);
        t.key(SDLK_F8);
        render(t, 86);
        t.key(SDLK_C);
        t.key(SDLK_C);
        render(t, 40);
        t.key(SDLK_C);
        render(t, 21);
        t.key(SDLK_SPACE);
        render(t, 145);
        CHECK(t.state().phase == Phase::Junction);
        t.pointer({1210, 471});
        render(t, 17);
        t.key(SDLK_2);
        t.pointer({-1, -1});
        render(t, 114);
        CHECK(t.state().position() == 15 && t.state().phase == Phase::Offer);
        t.key(SDLK_SPACE);
        render(t, 49);
    }
    base.guided = 0;
    base.usedItem = false;
    base.players[0].space = 2;
    base.dice = {3, 3};
    base.steps = 6;
    base.phase = Phase::Rolled;
    {
        Table t(renderer, base, {}, &audio);
        t.key(SDLK_F8);
        t.tick(2);
        render(t, 47);
        t.key(SDLK_2);
        render(t, 111);
    }
    base.players[0].space = 9;
    base.phase = Phase::Walking;
    {
        Table t(renderer, base, {}, &audio);
        t.key(SDLK_F8);
        t.tick(.41f);
        render(t, 42);
        t.key(SDLK_1);
        render(t, 36);
        t.key(SDLK_2);
        render(t, 123);
    }
    base.players[0].space = 3;
    base.players[0].boarding = 3;
    base.phase = Phase::Ready;
    base.dice = {};
    base.steps = 0;
    {
        Table t(renderer, base, {}, &audio);
        t.key(SDLK_F8);
        t.key(SDLK_Y);
        render(t, 27);
        t.click({556, 185});
        render(t, 40);
        t.click({973, 519});
        CHECK(t.state().phase == Phase::Flying);
        render(t, 164);
        t.key(SDLK_W);
        t.key(SDLK_W);
        render(t, 44);
    }
    std::cout << "Captured " << index << " frames\n";
}
int main(int argc, char** argv) try {
    be::VideoSystem video;
    be::Window window("Network pilot", canvas);
    be::Renderer2D renderer(window, canvas);
    const auto output = argc > 1 ? be::fromUtf8(argv[1]) : fs::path();
    if (!output.empty()) fs::create_directories(output);
    if (argc == 3 && std::string_view(argv[2]) == "--reel") {
        demonstration(renderer, output);
        return 0;
    }
    const auto shot = [&](Table& t, const std::string& name) {
        t.draw();
        if (!output.empty()) renderer.capture(output / (name + ".png"));
        renderer.present();
    };
    Game g(77, 0, 2, 1, true, true, true);
    CHECK(g.enableTraffic());
    g.players[0].space = 1;
    g.players[1].space = 13;
    g.phase = Phase::Rolled;
    g.dice = {2, 3};
    g.steps = 5;
    Table t(renderer, g);
    t.tick(2.5f);
    t.tick(.92f);
    CHECK(t.state().phase == Phase::Junction);
    shot(t, "branch");
    t.key(SDLK_1);
    t.tick(.46f);
    t.tick(.76f);
    CHECK(t.state().phase == Phase::Junction && t.state().position() == 2);
    shot(t, "choose");
    t.key(SDLK_2);
    t.tick(.57f);
    shot(t, "platform");
    t.tick(.92f);
    shot(t, "train");
    CHECK(t.state().current().cash == 14700);
    t.tick(2.6f);
    CHECK(t.state().position() == 9 && t.state().steps == 3);
    g.players[0].space = 5;
    g.phase = Phase::Walking;
    g.steps = 2;
    Table port(renderer, g);
    port.tick(.5f);
    port.tick(.72f);
    CHECK(port.state().phase == Phase::Dock);
    shot(port, "orders");
    port.key(SDLK_1);
    CHECK(port.state().phase == Phase::Junction);
    port.key(SDLK_2);
    port.tick(1.47f);
    CHECK(port.state().journey.ride == Ride::Boat);
    shot(port, "harbour");
    port.tick(3);
    CHECK(port.state().position() == 13 && port.state().phase == Phase::Arrived);
    Game air(1, 0, 2, 1, true, true, true);
    CHECK(air.enableTraffic());
    air.players[0].boarding = 3;
    Table flight(renderer, air);
    flight.key(SDLK_Y);
    flight.tick(.4f);
    shot(flight, "desk");
    flight.click({554, 176});
    shot(flight, "tickets");
    flight.click({936, 519});
    flight.tick(2);
    CHECK(flight.state().phase == Phase::Flying);
    shot(flight, "air");
    flight.tick(3);
    CHECK(flight.state().phase == Phase::Ready && flight.state().position() == 10);
    Game bayGame(90, 3, 8, 1, true, true, true);
    CHECK(bayGame.traffic() && bayGame.size() == 64);
    bayGame.day = 7;
    for (int i = 1; i < 8; ++i) bayGame.players[i].space = i * 7;
    for (int i = 0; i < bayGame.size(); ++i)
        if (bayGame.city(i) && i % 3 == 0) bayGame.deeds[i] = {i % 8, i % 5, false, Use(i % 6)};
    Table bayTable(renderer, bayGame);
    bayTable.tick(3);
    shot(bayTable, "bay");
    const auto live = bayTable.state().save();
    bayTable.key(SDLK_C);
    bayTable.key(SDLK_C);
    bayTable.tick(2);
    shot(bayTable, "strategy");
    CHECK(bayTable.camera() == 2 && bayTable.state().save() == live);
    bayTable.key(SDLK_C);
    bayTable.key(SDLK_Y);
    bayTable.tick(.3f);
    shot(bayTable, "trade");
    bayTable.click({1068, 176});
    shot(bayTable, "economy");
    bayTable.click({814, 176});
    shot(bayTable, "concessions");
    bayTable.click({1044, 258});
    CHECK(bayTable.state().phase == Phase::Auction);
    bayTable.tick(.3f);
    shot(bayTable, "licence");
    bayTable.key(SDLK_P);
    CHECK(bayTable.state().phase == Phase::Ready);
    Table setup(renderer, Game(1));
    setup.openMenu(false);
    shot(setup, "menu");
    setup.click({220, 405});
    setup.tick(.4f);
    CHECK(setup.page() == Page::Room);
    shot(setup, "family-setup");
    setup.click({1014, 272});
    shot(setup, "bay-setup");
    setup.click({796, 182});
    shot(setup, "modules");
    CHECK(setup.page() == Page::Switchboard);
    setup.click({827, 156});
    shot(setup, "travel-preset");
    setup.click({1088, 792});
    setup.tick(.4f);
    shot(setup, "setup");
    setup.click({534, 180});
    setup.tick(.4f);
    CHECK(setup.page() == Page::Editor);
    shot(setup, "tiles");
    setup.click({770, 88});
    shot(setup, "editor");
    setup.click({1042, 250});
    shot(setup, "adjusted");
    setup.click({1012, 84});
    shot(setup, "stations");
    setup.click({475, 220});
    shot(setup, "moved");
    setup.click({624, 220});
    shot(setup, "swapped");
    setup.click({1184, 761});
    CHECK(setup.page() == Page::Room);
    shot(setup, "custom");
    setup.click({741, 550});
    CHECK(setup.state().traffic() && setup.state().journey.map->plan.exits[0] == 10);
    CHECK(setup.state().hub(2) == Hub::Airport && setup.state().hub(3) == Hub::Metro);
    Game town(123, bayMap, 8, 1, true, true, true);
    town.day = 8;
    for (int i = 1; i < 8; ++i) town.players[i].space = 7 * i;
    town.players[0].space = 1;
    town.dice = {3, 3};
    town.steps = 6;
    town.phase = Phase::Rolled;
    Table street(renderer, town);
    street.tick(2);
    street.tick(2);
    shot(street, "fork");
    street.key(SDLK_2);
    street.tick(.6f);
    shot(street, "bridge");
    CHECK(street.state().journey.ride == Ride::Branch);
    street.tick(1);
    CHECK(street.state().position() == 12 && street.state().steps == 5);
    auto saved = street.state().save();
    street.key(SDLK_V);
    CHECK(street.inReplay());
    street.key(SDLK_RIGHT);
    street.key(SDLK_RIGHT);
    street.tick(.1f);
    shot(street, "route-replay");
    street.key(SDLK_ESCAPE);
    CHECK(!street.inReplay() && street.state().save() == saved);
    town.players[0].space = 2;
    Table train(renderer, town);
    train.tick(2);
    train.tick(.92f);
    shot(train, "subway");
    train.key(SDLK_2);
    train.tick(.61f);
    shot(train, "doors");
    train.tick(.99f);
    shot(train, "underground");
    CHECK(train.state().inTransit() && train.state().current().cash == 14700);
    town.players[0].space = 9;
    town.phase = Phase::Walking;
    Table cruise(renderer, town);
    cruise.tick(.39f);
    cruise.tick(1);
    shot(cruise, "shipments");
    cruise.key(SDLK_2);
    CHECK(cruise.state().phase == Phase::Junction && cruise.state().current().cargo.type == 1);
    cruise.key(SDLK_2);
    cruise.tick(1.32f);
    shot(cruise, "ferry");
    CHECK(cruise.state().journey.ride == Ride::Boat);
    town.players[0].space = 3;
    town.players[0].boarding = 3;
    town.phase = Phase::Ready;
    town.dice = {};
    town.steps = 0;
    Table airliner(renderer, town);
    airliner.key(SDLK_Y);
    airliner.tick(.35f);
    shot(airliner, "traffic");
    airliner.click({540, 180});
    shot(airliner, "terminal");
    airliner.click({958, 512});
    airliner.tick(1.8f);
    shot(airliner, "flight");
    CHECK(airliner.state().phase == Phase::Flying && airliner.state().current().cash == 13800);
    std::cout << "Traffic corridor playable end to end.\n";
    return 0;
} catch (const std::exception& ex) {
    std::cerr << ex.what() << '\n';
    return 1;
}
