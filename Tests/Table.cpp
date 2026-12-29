#include "Table.hpp"
#include <SDL3/SDL_main.h>
#include <fstream>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <thread>
#include <stdexcept>

using namespace rich;
#define CHECK(condition)                                                                                         \
    do {                                                                                                         \
        if (!(condition)) throw std::runtime_error("line " + std::to_string(__LINE__) + " failed: " #condition); \
    } while (false)

namespace {
struct Harness {
    be::VideoSystem video;
    be::Window window;
    be::Renderer2D renderer{window, canvas};
    Sound audio{be::basePath() / "Assets"};
    fs::path shots;

    explicit Harness(bool small) : window("Richman tests", small ? be::Extent{1120, 720} : canvas) {
        const auto size = window.pixelSize();
        auto center = renderer.fromWindow(size.width * .5f, size.height * .5f);
        CHECK(std::abs(center.x - 700) < 1 && std::abs(center.y - 450) < 1);
    }

    void frame(Table& t, std::string_view scene = {}) {
        if (t.page() != Page::Board || t.state().phase == Phase::Offer) t.tick(.18f);
        t.pointer({-1, -1});
        t.draw();
        if (!shots.empty() && !scene.empty()) renderer.capture(shots / (std::string(scene) + ".png"));
        renderer.present();
    }

    void click(Table& t, float x, float y) {
        frame(t);
        t.pointer({x, y});
        if (!t.clickable())
            throw std::runtime_error("Missing target on page " + std::to_string(int(t.page())) + " at " +
                                     std::to_string(int(x)) + "," + std::to_string(int(y)));
        t.click({x, y});
    }

    void inspect(Table& table, int tileIndex) {
        table.key(SDLK_HOME);
        table.tick(3.2f);
        const auto spot = table.plotCenter(tileIndex);
        click(table, spot.x, spot.y);
        frame(table);
        click(table, std::clamp(spot.x, 182.f, 718.f), std::clamp(spot.y - 75, 158.f, 571.f));
        CHECK(table.page() == Page::Info);
    }
    void reel() {
        // One uninterrupted turn cycle, at the shipping speed, with a repeatable pair of purchases.
        unsigned seed = 1;
        for (; seed < 100000; ++seed) {
            Game trial(seed, 1, 8, 1, true);
            trial.roll();
            if (trial.steps != 5) continue;
            while (trial.automatic()) trial.advance();
            if (!trial.choose(true)) continue;
            while (trial.automatic() && trial.turn < 2 && trial.phase != Phase::Offer) trial.advance();
            if (trial.turn == 1 && trial.phase == Phase::Offer && trial.position() == 8) break;
        }
        CHECK(seed < 100000);
        Table table(renderer, Game(seed, 1, 8, 1, true), {}, &audio);
        std::ofstream recording(shots / "audio.f32le", std::ios::binary);
        recording.exceptions(std::ios::failbit | std::ios::badbit);
        table.openMenu(true);
        int frameIndex = 0, waiting = 0;
        auto draw = [&]() {
            auto old = table.state().phase;
            const auto steps = table.state().steps;
            table.tick(1.f / 30);
            if (old != table.state().phase || steps != table.state().steps)
                std::cout << frameIndex << " turn " << table.state().turn << " phase " << int(table.state().phase)
                          << " steps " << table.state().steps << "\n";
            table.draw();
            // Exactly one 30 fps frame of interleaved stereo, using the live mixer.
            std::array<float, 3200> stereo;
            audio.mixer().feed();
            audio.mixer().render(stereo.data(), 1600);
            recording.write(reinterpret_cast<const char*>(stereo.data()), sizeof(stereo));
            renderer.capture(shots / (std::to_string(frameIndex++) + ".png"));
            renderer.present();
        };
        for (int i = 0; i < 60; ++i) draw();
        table.key(SDLK_RETURN);
        for (int i = 0; i < 35; ++i) draw();
        table.key(SDLK_SPACE);
        while (table.state().turn != 2 && frameIndex < 1300) {
            if (!table.state().turn && table.state().phase == Phase::Offer && ++waiting == 49) {
                std::cout << frameIndex << " purchase\n";
                table.key(SDLK_RETURN);
            }
            draw();
        }
        CHECK(table.state().turn == 2 && table.state().deeds[8].owner == 1);
        for (int i = 0; i < 46; ++i) draw();
        CHECK(!audio.mixer().stats().starved && !audio.mixer().stats().refused);
    }

    // Reproducible mid-game fixture. From here on, only normal UI commands advance play.
    void marketReel(bool city = false) {
        Game g(121, 0, 6, 1, true, true, true);
        g.day = 11;
        g.news = 2;
        g.players[0].cash = 23500;
        g.deeds[1] = {0, 2};
        g.deeds[5] = {1, 0};
        g.deeds[8] = {2, 2, false, Use::Factory};
        g.deeds[11] = {1, 3, false, Use::Hotel};
        g.deeds[15] = {3, 4, false, Use::Landmark};
        g.deeds[18] = {4, 2, false, Use::Bank};
        g.deeds[23] = {5, 3, false, Use::Shop};
        g.deeds[26] = {0, 5};
        g.deeds[27] = {3, 1};
        for (int i = 1; i < 6; ++i) g.players[i].space = 4 * i;
        Table table(renderer, g, {}, &audio);
        std::ofstream recording(shots / "audio.f32le", std::ios::binary);
        recording.exceptions(std::ios::failbit | std::ios::badbit);
        int n = 0;
        const auto render = [&](int frames) {
            for (int i = 0; i < frames; ++i) {
                table.tick(1.f / 30);
                table.draw();
                std::array<float, 3200> stereo;
                audio.mixer().feed();
                audio.mixer().render(stereo.data(), 1600);
                recording.write(reinterpret_cast<const char*>(stereo.data()), sizeof(stereo));
                renderer.capture(shots / (std::to_string(n++) + ".png"));
                renderer.present();
            }
        };
        const auto press = [&](float x, float y, int frames) {
            table.pointer({x, y});
            render(4);
            CHECK(table.clickable());
            table.click({x, y});
            table.pointer({-1, -1});
            render(frames);
        };
        if (city) {
            table.openMenu(true);
            render(25);
            table.key(SDLK_B);
            CHECK(table.page() == Page::Collection);
            render(44);
            table.click({462, 421});
            for (int i = 0; i < 30; ++i) {
                table.scrub({462.f - i * 8.f, 421});
                render(1);
            }
            table.key(SDLK_RIGHT);
            render(24);
            table.key(SDLK_TAB);
            render(29);
            table.key(SDLK_RIGHT);
            render(24);
            table.key(SDLK_RIGHT);
            table.key(SDLK_W);
            render(29);
            table.key(SDLK_ESCAPE);
            render(10);
            table.key(SDLK_RETURN);
            render(22);
            table.key(SDLK_C);
            table.key(SDLK_F8);
            render(92);
            CHECK(table.camera() == 1);
            table.key(SDLK_RIGHT);
            render(30);
            table.key(SDLK_LEFT);
            render(35);
            press(116, 832, 22);
            press(748, 687, 13);
            press(1052, 685, 16);
            CHECK(table.state().guided == 6);
            table.key(SDLK_ESCAPE);
            render(14);
            press(721, 732, 238);
            CHECK(table.state().phase == Phase::Offer && table.camera() == 1);
            press(576, 727, 33);
            CHECK(table.page() == Page::Auction);
            press(1048, 566, 6);
            for (int i = 0; i < 4; ++i) press(901, 565, 3);
            press(776, 675, 68);
            CHECK(table.state().deeds[6].owner == 0);
            table.key(SDLK_W);
            table.key(SDLK_W);
            render(70);
            table.key(SDLK_W);
            render(54);
            table.key(SDLK_W);
            render(30);
            table.key(SDLK_C);
            render(26);
            table.key(SDLK_C);
            render(41);
            CHECK(!audio.mixer().stats().refused);
            std::cout << "Captured " << n << " frames in the city\n";
            return;
        }
        table.openMenu(true);
        render(35);
        table.key(SDLK_RETURN);
        render(31);
        table.key(SDLK_D);
        render(32);
        press(577, 527, 29);
        CHECK(table.state().deeds[1].use == Use::Hotel);
        table.key(SDLK_ESCAPE);
        render(13);
        table.key(SDLK_T);
        render(41);
        press(684, 742, 62);
        CHECK(table.state().deeds[5].owner == 0);
        table.key(SDLK_B);
        render(29);
        press(742, 688, 18);
        press(1019, 679, 17);
        CHECK(table.state().guided == 6);
        table.key(SDLK_ESCAPE);
        render(17);
        table.key(SDLK_SPACE);
        render(225);
        CHECK(table.state().phase == Phase::Offer);
        press(572, 738, 45);
        CHECK(table.page() == Page::Auction);
        press(1048, 566, 8);
        for (int i = 0; i < 3; ++i) press(901, 567, 4);
        press(779, 671, 55);
        CHECK(table.state().deeds[6].owner == 0);
        table.key(SDLK_C);
        render(42);
        table.key(SDLK_RIGHT);
        render(18);
        table.key(SDLK_RIGHT);
        render(18);
        press(393, 64, 12);
        press(393, 64, 35);
        table.scroll(-1);
        render(23);
        table.key(SDLK_LEFT);
        render(39);
        table.key(SDLK_C);
        render(9);
        table.key(SDLK_V);
        render(22);
        table.scrub({1250, 773});
        render(24);
        table.key(SDLK_SPACE);
        render(39);
        std::cout << "Captured " << n << " frames\n";
    }
    void expansion() {
        Game g(93, 0, 4, 1, false, true, true);
        g.deeds[1] = {0, 2};
        g.deeds[6] = {1, 1, false, Use::Factory};
        g.deeds[16] = {2, 4, false, Use::Landmark};
        g.deeds[23] = {3, 5, false, Use::Hotel};
        g.players[1].space = 6;
        g.players[2].space = 16;
        g.players[3].space = 23;
        Table t(renderer, g);
        frame(t, "market");
        click(t, 162, 136);
        CHECK(t.page() == Page::Bulletin);
        frame(t, "bulletin");
        t.key(SDLK_ESCAPE);
        click(t, 131, 834);
        CHECK(t.page() == Page::Shop);
        click(t, 770, 688);
        CHECK(t.state().current().stock(Item::Dice) == 1);
        frame(t, "shop");
        click(t, 1065, 686);
        CHECK(t.state().guided == 6);
        t.key(SDLK_ESCAPE);
        t.key(SDLK_D);
        CHECK(t.page() == Page::Business);
        frame(t, "business");
        click(t, 1042, 390);
        CHECK(t.state().deeds[1].use == Use::Shop);
        t.key(SDLK_ESCAPE);
        t.key(SDLK_T);
        CHECK(t.page() == Page::Negotiation);
        click(t, 1089, 582);
        frame(t, "deal");
        click(t, 705, 749);
        CHECK(t.state().phase == Phase::Deal);
        frame(t, "respond");
        t.tick(6.f);
        CHECK(t.state().phase == Phase::Ready);
        t.key(SDLK_C);
        CHECK(t.page() == Page::Board && t.camera() == 1);
        t.tick(2.f);
        t.tick(1.f);
        frame(t, "city");
        t.key(SDLK_RIGHT);
        t.scroll(-1);
        click(t, 393, 63);
        click(t, 393, 63);
        t.tick(1.f);
        frame(t, "night");
        t.key(SDLK_C);
        CHECK(t.camera() == 2);
        const auto original = t.state().save();
        t.key(SDLK_V);
        CHECK(t.inReplay());
        t.key(SDLK_RIGHT);
        frame(t, "replay");
        t.scrub({1325, 770});
        t.key(SDLK_ESCAPE);
        CHECK(!t.inReplay() && t.state().save() == original);
        Table setup(renderer, g);
        setup.openMenu(false);
        click(setup, 280, 408);
        click(setup, 526, 179);
        CHECK(setup.page() == Page::Editor);
        click(setup, 321, 229);
        frame(setup, "editor");
        click(setup, 620, 229);
        click(setup, 1180, 764);
        CHECK(setup.page() == Page::Room);
        g.players[0].space = 5;
        g.phase = Phase::Offer;
        CHECK(g.choose(false) && g.phase == Phase::Auction);
        Table auctionTable(renderer, g);
        frame(auctionTable, "auction");
        click(auctionTable, 904, 568);
        click(auctionTable, 844, 666);
        CHECK(auctionTable.state().phase == Phase::Ending);
        auctionTable.tick(.63f);
        frame(auctionTable, "settled");
        g.players[0].space = 6;
        g.phase = Phase::Defense;
        g.players[0].shields = 1;
        Table rentTable(renderer, g);
        frame(rentTable, "defense");
        click(rentTable, 932, 615);
        CHECK(rentTable.state().phase == Phase::Ending && !rentTable.state().current().shields);
    }

    void cityBenchmark(bool hq) {
        using Clock = std::chrono::steady_clock;
        for (int run = 0; run < 3; ++run) {
            Game g(83, 0, 6, 1, true, true, true);
            g.day = 13;
            for (int i = 1; i < g.count(); ++i) g.players[i].space = i * 4;
            g.deeds[1] = {0, 1, false, Use::Shop};
            g.deeds[8] = {1, 2, false, Use::Factory};
            g.deeds[16] = {2, 4, false, Use::Landmark};
            g.deeds[23] = {3, 3, false, Use::Hotel};
            g.deeds[26] = {4, 5, false, Use::Bank};
            CHECK(g.shop(0) && g.use(0, 5));
            Table t(renderer, g);
            t.key(SDLK_C);
            if (hq) t.key(SDLK_F8);
            for (int i = 0; i < 18; ++i) {
                t.tick(.14f);
                t.draw();
                renderer.present();
            }
            t.key(SDLK_SPACE);
            std::vector<double> samples;
            for (int j = 0; j < 120; ++j) {
                const auto start = Clock::now();
                t.tick(1.f / 15);
                t.draw();
                renderer.present();
                samples.push_back(std::chrono::duration<double, std::milli>(Clock::now() - start).count());
            }
            CHECK(t.state().phase == Phase::Offer);
            std::ranges::sort(samples);
            std::cout << "pass=" << run + 1 << " median=" << samples[59] << " p99=" << samples[118] << " ms"
                      << std::endl;
        }
    }
    void gallery() {
        Table t(renderer, Game(84));
        t.openMenu(false);
        frame(t, "menu84");
        click(t, 1117, 45);
        CHECK(t.page() == Page::Collection);
        for (int i = 0; i < 8; ++i) {
            if (i) t.key(SDLK_RIGHT);
            if (i == 0 || !shots.empty()) frame(t, "driver-" + std::to_string(i));
        }
        t.key(SDLK_TAB);
        for (int i = 0; i < 6; ++i) {
            if (i) t.key(SDLK_RIGHT);
            if (i == 0 || !shots.empty()) frame(t, "property-" + std::to_string(i));
        }
        click(t, 1152, 632);
        t.key(SDLK_W);
        frame(t, "night-spire");
        t.key(SDLK_ESCAPE);
        CHECK(t.page() == Page::Menu);
        Game eight(84, 1, 8, 1, true, true, true);
        Table parking(renderer, eight);
        parking.key(SDLK_C);
        parking.tick(.75f);
        frame(parking, "eight-cars");
        const auto saved = parking.state().save();
        parking.key(SDLK_F8);
        parking.tick(.24f);
        frame(parking, "eight-hq");
        CHECK(parking.state().save() == saved);
    }
    void cityPlay() {
        Game test(128, 0, 6, 1, true, true, true);
        test.day = 13;
        test.deeds[11] = {1, 2, false, Use::Hotel};
        test.deeds[16] = {2, 4, false, Use::Factory};
        test.deeds[19] = {3, 3, false, Use::Bank};
        test.deeds[23] = {4, 4, false, Use::Landmark};
        test.deeds[26] = {5, 1, false, Use::Shop};
        for (int i = 1; i < test.count(); ++i) test.players[i].space = i * 4;
        CHECK(test.shop(0) && test.use(0, 5));
        Table t(renderer, test);
        t.tick(3);
        CHECK(t.camera() == 0 && t.page() == Page::Board);
        frame(t, "standard");
        t.key(SDLK_F8);
        t.tick(.11f);
        frame(t, "overview");
        if (!shots.empty()) {
            for (int route = 1; route <= 2; ++route) {
                Table destination(renderer, Game(19, route, 4, 1, true, true, true));
                destination.key(SDLK_C);
                destination.tick(3);
                frame(destination, route == 1 ? "rail-city" : "island-city");
            }
            t.tick(.25f);
        }
        t.pan({-65, 13});
        t.tick(.35f);
        t.key(SDLK_UP);
        t.tick(.4f);
        frame(t, "pan");
        t.key(SDLK_HOME);
        t.tick(.51f);
        CHECK(t.state().save() == test.save());
        click(t, 714, 726);
        CHECK(t.state().phase == Phase::Rolling);
        t.tick(.68f);
        frame(t, "throw");
        const auto started = t.state().save();
        t.key(SDLK_C);
        CHECK(t.camera() == 1 && t.state().save() == started);
        t.key(SDLK_C);
        CHECK(t.camera() == 2 && t.state().save() == started);
        t.key(SDLK_C);
        CHECK(t.camera() == 0);
        for (int i = 0; i < 64 && t.state().phase == Phase::Rolling; ++i) t.tick(.05f);
        CHECK(t.state().phase == Phase::Rolled && t.state().steps == 5);
        t.tick(.53f);
        frame(t, "dice");
        for (int i = 0; i < 70 && t.state().phase != Phase::Walking; ++i) t.tick(.05f);
        CHECK(t.state().phase == Phase::Walking);
        for (int i = 0; i < 20; ++i) t.tick(.05f);
        frame(t, "drive");
        const auto moving = t.state().save();
        t.key(SDLK_C);
        frame(t, "switch-board");
        t.key(SDLK_C);
        CHECK(t.camera() == 2 && t.state().save() == moving);
        t.key(SDLK_C);
        for (int i = 0; i < 95 && t.state().phase != Phase::Offer; ++i) t.tick(.05f);
        CHECK(t.state().position() == 5 && t.state().phase == Phase::Offer);
        t.tick(.52f);
        frame(t, "city-offer");
        click(t, 762, 731);
        CHECK(t.state().phase == Phase::Ending && t.state().deeds[5].owner == 0);
        t.tick(.39f);
        frame(t, "worksite");
        t.tick(.92f);
        frame(t, "built");
        const auto completed = t.state().save();
        t.key(SDLK_V);
        CHECK(t.inReplay());
        t.scrub({1358, 775});
        frame(t, "city-replay");
        t.key(SDLK_ESCAPE);
        CHECK(t.state().save() == completed);
        t.tick(2.9f);
        CHECK(t.state().turn == 1);
        t.tick(.6f);
        frame(t, "new-driver");
        for (int i = 0; i < 2; ++i) t.key(SDLK_W);
        t.tick(.86f);
        frame(t, "night-drive");
        t.key(SDLK_W);
        t.tick(.45f);
        frame(t, "rain");
        t.key(SDLK_W);
        t.tick(.44f);
        frame(t, "snow");
        // Every route shares its spatial layout with ray picking and animation.
        for (int map = 0; map < 3; ++map) {
            Game match(123, map);
            CityDirector rig;
            rig.rig.goal.yaw = .77f;
            rig.update(match, 2.f, 2.f, 0, 0, 3.f, -1, 1, false);
            for (int i = 0; i < match.size(); ++i) {
                auto pos = rig.frame.view.project(plotPoint(i, match.size()) + glm::vec3(0, .12f, 0));
                CHECK(rig.pick(match, {pos.x, pos.y}) == i);
            }
        }
    }
    void campaign() {
        for (int map = 0; map < 4; ++map) {
            Game test(102 + map, map, std::min(8, 2 + 3 * map), 1, true, true, true);
            CHECK(test.enableTraffic());
            test.difficulty = std::min(map, 2);
            Table t(renderer, test);
            t.key(SDLK_C);
            t.tick(.1f);
            CHECK(t.camera() == 1);
            frame(t);
            bool visited = false;
            for (int k = 0; k < 12000 && t.state().phase != Phase::Over; ++k) {
                const auto& g = t.state();
                if (k % 97 == 0) {
                    auto restored = Game::load(g.save());
                    CHECK(restored && restored->save() == g.save());
                }
                if (g.automatic()) {
                    t.tick(8.f);
                    continue;
                }
                if (t.page() == Page::Result) {
                    t.key(SDLK_SPACE);
                    continue;
                }
                switch (g.phase) {
                case Phase::Junction: t.key(g.day % 2 ? SDLK_1 : SDLK_2); break;
                case Phase::Dock: t.key(SDLK_P); break;
                case Phase::Ready: t.key(SDLK_SPACE); break;
                case Phase::Offer:
                    if (!visited) {
                        frame(t);
                        visited = true;
                    }
                    t.key(g.canBuy() && g.current().cash > 3500 ? SDLK_SPACE : SDLK_P);
                    break;
                case Phase::Auction: t.key(SDLK_P); break;
                case Phase::Card:
                    t.tick(1);
                    t.key(SDLK_SPACE);
                    break;
                case Phase::Defense: click(t, 480, 618); break;
                case Phase::Deal: click(t, 520, 728); break;
                case Phase::Lottery: t.key(SDLK_ESCAPE); break;
                case Phase::Debt:
                    click(t, 684, 667);
                    click(t, 833, 538);
                    break;
                default: throw std::runtime_error("Unexpected manual phase in campaign");
                }
            }
            const auto& end = t.state();
            CHECK(t.camera() == 1 && end.phase == Phase::Over && end.champion >= 0 && Game::load(end.save()));
            frame(t);
            std::cout << "3D board " << map << ", seats " << end.count() << ", day " << end.day << ", winner "
                      << end.champion + 1 << "\n";
        }
    }
    void title() {
        Table t(renderer, Game(8));
        t.openMenu(false);
        CHECK(t.page() == Page::Menu);
        frame(t, "menu");
        click(t, 425, 609);
        CHECK(t.page() == Page::Settings);
        click(t, 806, 255);
        t.key(SDLK_ESCAPE);
        CHECK(t.page() == Page::Menu && t.state().english);
        frame(t, "menu-en");
        t.key(SDLK_G);
        click(t, 196, 610);
        CHECK(t.page() == Page::Help);
        t.key(SDLK_ESCAPE);
        CHECK(t.page() == Page::Menu);
        click(t, 274, 515);
        CHECK(t.page() == Page::Room);
        frame(t, "menu-lan");
        t.key(SDLK_ESCAPE);
        click(t, 280, 408);
        CHECK(t.page() == Page::Room);
        frame(t, "menu-solo");
        click(t, 807, 277);
        click(t, 580, 454);
        click(t, 727, 551);
        CHECK(t.page() == Page::Board && t.state().map == 2 && t.state().count() == 3);
        t.key(SDLK_SPACE);
        CHECK(t.state().phase == Phase::Rolling);
        t.key(SDLK_ESCAPE);
        click(t, 596, 605);
        CHECK(t.page() == Page::Menu);
        const auto prev = t.state().save();
        t.tick(90);
        CHECK(t.state().save() == prev);
        frame(t, "menu-resume");
        click(t, 267, 460);
        click(t, 704, 556);
        CHECK(t.page() == Page::Reset);
        t.key(SDLK_ESCAPE);
        CHECK(t.page() == Page::Room);
        t.key(SDLK_ESCAPE);
        t.key(SDLK_RETURN);
        CHECK(t.page() == Page::Board && t.state().save() == prev);
        t.key(SDLK_ESCAPE);
        click(t, 596, 605);
        t.key(SDLK_ESCAPE);
        CHECK(t.page() == Page::Quit);
        t.key(SDLK_RETURN);
        CHECK(t.quitting());
    }

    void pacing() {
        Game g(53, 1, 8, 1);
        g.turn = 1;
        Table t(renderer, g);
        t.tick(1.8f);
        CHECK(t.state().phase == Phase::Ready && t.state().log.size() == 1);
        frame(t, "ai-turn");
        t.tick(.4f);
        CHECK(t.state().phase == Phase::Trading && t.state().dice == Dice{});
        frame(t, "ai-trading");
        t.tick(2.2f);
        CHECK(t.state().phase == Phase::Rolling && t.state().log.back().type != Event::Roll);
        t.tick(1.4f);
        CHECK(t.state().phase == Phase::Rolling);
        t.tick(.18f);
        CHECK(t.state().phase == Phase::Rolled && t.state().log.back().type == Event::Roll);
        frame(t, "ai-result");
        t.tick(1.65f);
        CHECK(t.state().position() == 0 && t.state().phase == Phase::Rolled);
        t.tick(.3f);
        CHECK(t.state().phase == Phase::Walking);
        t.tick(.30f);
        CHECK(t.state().position() == 0);
        t.tick(.05f);
        CHECK(t.state().position() == 1);
        while (t.state().phase == Phase::Walking) t.tick(.36f);
        CHECK(t.state().phase == Phase::Arrived);
        t.tick(.95f);
        CHECK(t.state().phase == Phase::Arrived);
        frame(t, "ai-arrived");

        g.phase = Phase::Offer;
        g.players[1].space = 8;
        Table ai(renderer, g);
        ai.tick(2.f);
        CHECK(ai.state().deeds[8].owner < 0);
        frame(ai, "ai-offer");
        ai.tick(.45f);
        CHECK(ai.state().phase == Phase::Ending && ai.state().deeds[8].owner == 1);
        ai.tick(2.2f);
        CHECK(ai.state().turn == 1);
        frame(ai, "ai-purchase");
        ai.tick(.4f);
        CHECK(ai.state().turn == 2);
        for (int i = 0; i < 3; ++i) ai.key(SDLK_F);
        CHECK(ai.state().pace == Pace::Step);
        const auto save = ai.state().save();
        ai.tick(70);
        CHECK(ai.state().save() == save);
        ai.key(SDLK_SPACE);
        CHECK(ai.state().phase == Phase::Trading);
        ai.tick(30);
        CHECK(ai.state().phase == Phase::Trading);
        frame(ai, "ai-step");
        ai.key(SDLK_SPACE);
        ai.tick(2);
        ai.tick(8);
        CHECK(ai.state().phase == Phase::Rolled);
        ai.key(SDLK_SPACE);
        CHECK(ai.state().phase == Phase::Walking);
    }

    void flow() {
        const auto sandbox = fs::temp_directory_path() / ("richman-test-" + std::to_string(SDL_GetTicksNS()));
        CHECK(fs::create_directory(sandbox));
        const auto save = sandbox / "game.sav";
        Table t(renderer, Game(17), save, &audio);
        frame(t, "board");
        click(t, 1350, 66);
        CHECK(t.page() == Page::Settings);
        frame(t, "settings");
        CHECK(audio.score() == Score::Arcade);
        click(t, 666, 311);
        click(t, 956, 372);
        CHECK(be::readFile(sandbox / "settings.txt", 32) == "0000509");
        t.key(SDLK_M);
        CHECK(t.state().muted);
        frame(t, "silent");
        t.key(SDLK_M);
        CHECK(!t.state().muted);
        click(t, 803, 256);
        CHECK(t.state().english);
        click(t, 670, 530);
        frame(t, "rules");
        t.key(SDLK_ESCAPE);
        t.key(SDLK_ESCAPE);
        frame(t, "english");
        CHECK(t.page() == Page::Board);
        inspect(t, 5);
        CHECK(t.page() == Page::Info);
        t.key(SDLK_ESCAPE);
        click(t, 981, 597);
        CHECK(t.page() == Page::Stocks);
        click(t, 300, 314);
        click(t, 979, 497);
        click(t, 866, 733);
        CHECK(t.state().players[0].shares[2] == 10);
        frame(t, "market-en");
        click(t, 1041, 728);
        CHECK(t.state().players[0].cash == 15000);
        t.key(SDLK_ESCAPE);
        t.key(SDLK_G);
        click(t, 1286, 604);
        CHECK(t.page() == Page::Lotto);
        click(t, 376, 371);
        click(t, 520, 371);
        click(t, 1025, 371);
        click(t, 745, 469);
        CHECK(t.state().players[0].tickets.size() == 1);
        click(t, 462, 459);
        frame(t, "lottery");
        click(t, 1062, 108);
        CHECK(t.page() == Page::Board);
        click(t, 721, 730);
        CHECK(t.state().phase == Phase::Rolling);
        auto restored = Game::load(be::readFile(save, 256 * 1024));
        CHECK(restored && t.state().save() == restored->save() && !t.failed());
        t.key(SDLK_ESCAPE);
        t.tick(2);
        CHECK(t.state().phase == Phase::Rolling);
        t.key(SDLK_ESCAPE);
        for (int i = 0; i < 150 && (t.state().phase != Phase::Ready || t.state().turn); ++i) {
            t.tick(.55f);
            if (t.state().turn) continue;
            if (t.state().phase == Phase::Offer) t.key(SDLK_SPACE);
            if (t.state().phase == Phase::Card) t.key(SDLK_RETURN);
            if (t.state().phase == Phase::Lottery) t.key(SDLK_ESCAPE);
        }
        CHECK(t.page() == Page::Board && !t.state().turn && t.state().day == 2);
        t.key(SDLK_H);
        frame(t, "history");
        t.key(SDLK_ESCAPE);
        const auto state = Game::load(be::readFile(save, 512 * 1024));
        CHECK(state);
        Table replay(renderer, *state, save);
        replay.openMenu(true);
        replay.key(SDLK_V);
        CHECK(replay.inReplay() && replay.state().day == 1);
        replay.scrub({1362, 776});
        CHECK(replay.state().save(true) == state->save(true));
        replay.key(SDLK_ESCAPE);
        CHECK(replay.page() == Page::Menu && replay.state().save() == state->save());
        t.key(SDLK_R);
        click(t, 798, 533);
        CHECK(t.state().day == 1 && t.state().players[0].tickets.empty());
        CHECK(!t.failed());
        Table resumed(renderer, Game(19), save, &audio);
        resumed.openMenu(true);
        CHECK(audio.score() == Score::Marina);
        resumed.key(SDLK_M);
        CHECK(be::readFile(sandbox / "settings.txt", 32) == "0100509");
        be::writeFileReplacing(sandbox / "settings.txt", "112");
        Table legacy(renderer, Game(19), save, &audio);
        legacy.openMenu(true);
        CHECK(legacy.state().muted && legacy.state().english && legacy.state().pace == Pace::Fast);
        fs::remove(save);
        fs::remove(sandbox / "settings.txt");
        fs::remove(sandbox / "game.replay");
        fs::remove(sandbox);
    }

    void decisions() {
        Game g(8);
        g.players[0].space = 11;
        g.players[1].space = 26;
        g.phase = Phase::Offer;
        g.deeds[18] = {1, 2, false};
        g.deeds[25] = {1, 1, true};
        g.deeds[6] = {0, 0, false};
        g.players[0].keys = 1;
        Table t(renderer, g);
        frame(t, "offer");
        click(t, 738, 730);
        CHECK(t.state().deeds[11].owner == 0 && t.state().current().cash == 13400);
        g = t.state();
        g.phase = Phase::Ready;
        for (int i : {1, 3, 5, 8, 9, 12, 15}) g.deeds[i] = {0, 1, false};
        for (int n = 0; n < 4; ++n) {
            g.phase = Phase::Ending;
            g.advance();
            g.advance();
            while (g.automatic()) g.advance();
            if (g.phase == Phase::Over) throw std::runtime_error("early bankruptcy in fixture");
        }
        Table portfolio(renderer, g);
        frame(portfolio, "midgame");
        Game same = portfolio.state();
        same.players[1].space = same.players[0].space;
        Table sharing(renderer, same);
        frame(sharing, "sharing");
        portfolio.key(SDLK_S);
        frame(portfolio, "market");
        portfolio.key(SDLK_ESCAPE);
        portfolio.key(SDLK_A);
        frame(portfolio, "assets");
        click(portfolio, 750, 348);
        CHECK(portfolio.state().deeds[1].mortgaged);
        click(portfolio, 760, 355);
        CHECK(!portfolio.state().deeds[1].mortgaged);
        click(portfolio, 1097, 357);
        CHECK(portfolio.state().deeds[1].owner == -1);
        click(portfolio, 813, 748);
        frame(portfolio, "page-2");
        portfolio.key(SDLK_ESCAPE);
        inspect(portfolio, 6);
        frame(portfolio, "tile");
    }

    void roomPair() {
        Table owner(renderer, Game(88), {}, nullptr, 0);
        owner.key(SDLK_N);
        click(owner, 577, 264);
        click(owner, 906, 558);
        CHECK(owner.connected() && owner.roomPort() != 0);
        Table guest(renderer, Game(99), {}, nullptr, owner.roomPort());
        guest.key(SDLK_N);
        for (char c : std::string("127.0.0.1")) guest.key(SDL_Keycode(c));
        click(guest, 937, 706);
        for (int i = 0; i < 24; ++i) {
            owner.tick(.01f);
            guest.tick(.01f);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        CHECK(owner.connected() && guest.connected());
        frame(owner, "lobby");
        click(owner, 926, 740);
        auto step = [&]() {
            owner.tick(.09f);
            guest.tick(.09f);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        };
        for (int i = 0; i < 20 && guest.page() != Page::Board; ++i) step();
        CHECK(owner.state().map == 1 && guest.state().map == 1 && !guest.state().players[1].bot);
        guest.key(SDLK_SPACE);
        step();
        CHECK(owner.state().phase == Phase::Ready);
        for (int i = 0; i < 650 && guest.state().day == 1; ++i) {
            auto& next = owner.state().turn ? guest : owner;
            if (next.page() == Page::Lotto)
                next.key(SDLK_ESCAPE);
            else if (!next.state().automatic())
                next.key(SDLK_SPACE);
            step();
        }
        CHECK(owner.state().day == 2 && guest.state().day == 2);
        CHECK(owner.state().save(true) == guest.state().save(true));
        guest.key(SDLK_N);
        click(guest, 496, 735);
        for (int i = 0; i < 20 && !owner.state().players[1].bot; ++i) step();
        CHECK(!guest.connected() && guest.state().map == 0 && owner.state().players[1].bot);
        owner.key(SDLK_N);
        click(owner, 483, 732);
        CHECK(!owner.connected() && owner.state().map == 0);
        guest.openMenu(true);
        const auto progress = guest.state().save();
        frame(guest, "lan-replay-menu");
        guest.key(SDLK_J);
        CHECK(guest.inReplay() && guest.state().map == 1);
        guest.scrub({1362, 770});
        CHECK(guest.state().day == 2);
        guest.key(SDLK_ESCAPE);
        CHECK(!guest.inReplay() && guest.page() == Page::Menu && guest.state().save() == progress);
    }

    void routes() {
        Table table(renderer, Game(31));
        click(table, 555, 61);
        CHECK(table.page() == Page::Room);
        click(table, 589, 269);
        for (int i = 0; i < 6; ++i) click(table, 586, 459);
        click(table, 806, 452);
        CHECK(table.page() == Page::GoalSelect);
        click(table, 690, 700);
        frame(table, "room");
        click(table, 430, 557);
        CHECK(table.page() == Page::Reset);
        click(table, 836, 533);
        CHECK(table.state().count() == 8 && table.state().size() == 40 && table.state().race);
        table.tick(.88f);
        frame(table, "tour");
        click(table, 1287, 224);
        CHECK(table.page() == Page::Ranking);
        frame(table, "ranking");
        table.key(SDLK_TAB);
        CHECK(table.page() == Page::Board);
        table.key(SDLK_SPACE);
        table.tick(.25f);
        frame(table, "tumble");
        table.tick(1.35f);
        frame(table, "roll-result");
        table.tick(1.88f);
        table.tick(.15f);
        frame(table, "hop");
        Game coast(17, 2, 6, 1);
        for (int i = 0; i < 6; ++i) {
            coast.players[i].space = i * 6;
            coast.deeds[std::array{1, 3, 5, 8, 10, 13}[i]] = {i, i, false};
        }
        Table beach(renderer, coast);
        beach.tick(.5f);
        frame(beach, "islands");
        inspect(beach, 13);
        CHECK(beach.page() == Page::Info);
        frame(beach, "tower");
        beach.key(SDLK_ESCAPE);
        beach.key(SDLK_N);
        CHECK(beach.page() == Page::Room);
        beach.key(SDLK_1);
        beach.key(SDLK_RETURN);
        CHECK(!beach.connected());
        beach.key(SDLK_ESCAPE);
        CHECK(beach.state().count() == 6);
    }

    void events() {
        Game weekly(11);
        CHECK(weekly.buyTicket({1, 2, 3}));
        weekly.untilDraw = 1;
        weekly.phase = Phase::Ending;
        Table receipt(renderer, weekly);
        receipt.tick(2.7f);
        CHECK(receipt.page() == Page::Result && receipt.state().untilDraw == 7);
        const auto after = receipt.state().save();
        receipt.tick(3);
        CHECK(receipt.state().save() == after);
        frame(receipt, "result");
        receipt.key(SDLK_SPACE);
        CHECK(receipt.page() == Page::Board);

        Game g(83);
        g.card = 4;
        g.target = 18;
        g.players[0].space = 17;
        g.phase = Phase::Card;
        Table t(renderer, g);
        t.key(SDLK_SPACE);
        CHECK(t.page() == Page::Card);
        t.tick(.6f);
        frame(t, "card");
        click(t, 740, 650);
        CHECK(t.state().phase == Phase::Offer && t.state().position() == 18);
        Game debt(9);
        debt.players[0].cash = -250;
        debt.players[0].shares[1] = 10;
        debt.phase = Phase::Debt;
        Table crisis(renderer, debt);
        frame(crisis, "debt");
        click(crisis, 888, 578);
        click(crisis, 1054, 673);
        click(crisis, 1118, 723);
        CHECK(crisis.page() == Page::Board && crisis.state().phase == Phase::Ending);
        CHECK(crisis.state().players[0].cash == 100);
        Table loss(renderer, debt);
        click(loss, 684, 667);
        CHECK(loss.page() == Page::Forfeit);
        click(loss, 833, 538);
        CHECK(loss.page() == Page::Winner);
        frame(loss, "winner");
        click(loss, 770, 665);
        CHECK(loss.state().phase == Phase::Ready);
    }
};
} // namespace

int main(int argc, char** argv) try {
    Harness test(argc > 2 && std::string_view(argv[2]) == "--small");
    if (argc == 2 &&
        (std::string_view(argv[1]) == "--benchmark-city" || std::string_view(argv[1]) == "--benchmark-hq")) {
        test.cityBenchmark(std::string_view(argv[1]) == "--benchmark-hq");
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--campaign") {
        test.campaign();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--city-art") {
        test.gallery();
        test.cityPlay();
        return 0;
    }
    if (argc > 1) {
        test.shots = be::fromUtf8(argv[1]);
        fs::create_directories(test.shots);
    }
    if (argc > 2 && std::string_view(argv[2]) == "--reel") {
        test.reel();
        return 0;
    }
    if (argc > 2 && std::string_view(argv[2]) == "--market-reel") {
        test.marketReel();
        return 0;
    }
    if (argc > 2 && std::string_view(argv[2]) == "--city-reel") {
        test.marketReel(true);
        return 0;
    }
    if (!test.shots.empty()) {
        test.gallery();
        test.cityPlay();
    }
    if (argc > 2 && std::string_view(argv[2]) == "--street") return 0;
    test.expansion();
    test.title();
    test.pacing();
    test.flow();
    test.decisions();
    test.events();
    test.routes();
    test.roomPair();
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
