#include "Table.hpp"
#include <algorithm>
#include <cmath>

namespace rich {
void Table::backdrop() {
    constexpr unsigned skies[]{0x78cdfb, 0xffc18a, 0x72dfe9};
    constexpr unsigned sea[]{0x39bcd8, 0x86aecf, 0x28c6c8};
    constexpr unsigned horizon[]{0xe8fbff, 0xffeed7, 0xe5fff2};
    r.gradient({0, 0, 1400, 522}, rgb(skies[g.map]), rgb(horizon[g.map]));
    r.gradient({0, 522, 1400, 378}, rgb(sea[g.map]), rgb(0x9de9dc));
    for (int i = 0; i < 5; ++i) {
        const float x = std::fmod(time * 7 + 407 * i, 1750.f) - 290;
        r.image("cloud", {x, 60.f + i * 51, 374, 204}, rgb(0xffffff, 145));
    }
    // Shallow, overlapping wave bands leave a calm background behind the score sheet.
    for (int layer = 0; layer < 3; ++layer) {
        const auto height = [&](float x) {
            return 530 + layer * 155 + 18 * std::sin(.005f * x + time * .4f + layer * 3.1f) +
                   9 * std::cos(.011f * x - time * .23f);
        };
        const Color light = layer == 0 ? rgb(horizon[g.map]) : layer == 1 ? rgb(0x52cfe0) : rgb(0x85e2dc);
        const Color dark = layer == 0 ? rgb(sea[g.map]) : layer == 1 ? rgb(0x40bdd2) : rgb(0x63d9d3);
        for (int i = 0; i < 70; ++i) {
            const float x = 20.f * i, a = height(x), b = height(x + 20);
            const auto strip = [&](float delta, Color color) {
                r.triangle({x, delta + a}, {x + 20, delta + b}, {x, 900}, color);
                r.triangle({x + 20, delta + b}, {x + 20, 900}, {x, 900}, color);
            };
            strip(-4, light);
            strip(0, dark);
        }
    }
}
void Table::scenery(float edge) {
    const float w = 900 - 2 * edge;
    if (g.map == 2) {
        r.gradient({edge, edge, w, 222}, rgb(0x2188ff), rgb(0xb6faff));
        r.gradient({edge, edge + 221, w, w - 221}, rgb(0x45dfd5), rgb(0x008cca));
        icon(Dot, 523, 243, 106, 0, rgb(0xffed9f));
        for (int j = 0; j < 4; ++j) {
            const float x = edge + 70 + std::fmod(time * 5 + 167 * j, w - 140);
            const float y = 214.f + (j * 43 % 74);
            r.image("cloud", {x - 61, y - 48, 122, 100}, rgb(0xffffff, 221));
        }
        for (int i = 0; i < 100; ++i) {
            const float x = edge + 19 + std::fmod(i * 91.f + time * 16, w - 74);
            const float y = edge + 245 + std::fmod(i * 53.f, w - 269);
            box({x, y, 26 + 14 * std::sin(i + time * 2), 3}, 1, rgb(0xeafffb, 95));
        }
        for (int i = 0; i < 3; ++i) {
            const float wave = std::sin(time * 1.5f + i) * 8;
            r.image("pieces", {148 - wave, 355.f - i * 4, 306 + 2 * wave, 46.f}, rgb(0x237e92, 66), 0, false,
                    Rect{200, 0, 200, 200});
        }
        r.image("islet", {142, 153, 328, 328});
        r.image("islet", {574, 263, 166, 166}, white, 0, true);
        const float x = 443 + std::sin(time * .34f) * 65;
        box({x + 25, 410, 72, 5}, 2, rgb(0xf7ffff, 176));
        r.image("boat", {x, 314 + 3 * std::sin(time * 2), 122, 122}, white, std::sin(time * 2) * 5);
    } else {
        r.image("city", {edge, edge, w, w});
        if (g.map == 1) {
            r.gradient({edge, edge, w, w}, rgb(0xff9e5c, 89), rgb(0x4a2276, 123));
            for (int i = 0; i < 7; ++i) {
                const float x = edge + i * w / 7;
                r.fill({x + 34, 420, 19, 42}, rgb(0x385578));
                r.fill({x + 34, 420, 5, 42}, rgb(0xabc3d7));
                box({x + 16, 458, 55, 5}, 2, rgb(0xefffff, 166));
            }
            r.fill({edge, 407, w, 16}, navy);
            r.fill({edge, 410, w, 7}, rgb(0xc2dbe9));
            const float t = std::fmod(time * .089f + .29f, 2.f);
            const float x = edge + (w - 188) * (1 - std::cos(t * 3.141593f)) / 2;
            r.image("train", {x, 313, 188, 141}, white, 0, t > 1);
        }
    }
}

void Table::standings() {
    frame({907, 201, 465, 322}, 20, paper);
    const int rows = (g.count() + 1) / 2;
    const float pitch = std::min(94.f, 268.f / rows);
    const float gap = (268 - pitch * rows) / 2;
    text(tr("在局玩家  ", "Playing  ") + number(g.active()) + " / " + number(g.count()), 930, 225, 18, ink, 0);
    text(tr("资产排行  >", "Standings  >"), 1346, 225, 17, grey, 1);
    for (int i = 0; i < g.count(); ++i) {
        const auto& p = g.players[i];
        const bool active = i == g.turn && !p.out;
        const float x = 919.f + 222 * (i % 2), y = 248 + gap + pitch * (i / 2), cy = y + (pitch - 6) / 2;
        box({x, y, 219, pitch - 6}, 13, active ? gold : p.out ? rgb(0xe4ded3) : rgb(0xe3edf5));
        const float bob = active ? 3 * std::sin(time * 4) : 0;
        face(i, x + 29, cy + bob, 58);
        text(name(i), x + 61, cy - 13, 16, team[i], 0, 79);
        const auto label = p.out       ? tr("出局", "Out")
                           : p.prison  ? tr("监狱", "Jail")
                           : p.rest    ? tr("停车", "Rest")
                           : p.shields ? tr("免租", "Shield")
                                       : tileName(p.space);
        text(label, x + 206, cy - 12, 14, grey, 1, 69);
        const bool balance = flash > 0 && amount[i] != 0;
        const Money cashValue = balance ? amount[i] : p.cash;
        text(p.out ? "—" : (balance && cashValue > 0 ? "+" : "") + cash(cashValue), x + 61, cy + 11, 19,
             cashValue < 0 ? red
             : balance     ? green
                           : ink,
             0, 109);
        icon(House, x + 180, cy + 11, 18);
        text(number(g.propertyCount(i)), x + 207, cy + 11, 14, ink, 1);
    }
}

void Table::particles(Point center, float t, int count, bool shower) {
    if (t < 0 || t >= 1) return;
    constexpr Color tones[]{gold, white, rgb(0x68fff3), rgb(0xff7071), rgb(0xe3a7ff)};
    for (int i = 0; i < count; ++i) {
        const float u = (t - .035f * (i % 5)) * 1.16f;
        if (u < 0 || u >= 1) continue;
        const float a = i * 2.39996f;
        const float radius = (shower ? 270 : 85) * (.49f + .066f * (i % 9));
        const float x = center.x + radius * std::cos(a) * u;
        const float y = center.y + radius * (.8f * std::sin(a) - .75f) * u + radius * 1.13f * u * u;
        const float size = (shower ? 29.f : 16.f) * std::sin(u * 3.14159f);
        if (shower && i % 4 == 0)
            icon(Coin, x, y, size, u * 580);
        else
            icon(Spark, x, y, size, 220 * u, tones[i % 5]);
    }
}

void Table::effects() {
    if (g.phase == Phase::Rolling) {
        const float t = elapsed / duration();
        for (float beat : {.61f, .87f}) {
            const float u = (t - beat) * 6;
            if (u <= 0 || u >= 1) continue;
            for (int sign : {-1, 1}) particles({450.f + sign * 86, 559}, u, 9);
        }
    }
    if (landTime > 0 && g.phase != Phase::Walking) {
        const Rect b = square(g.position());
        particles({b.x + b.w / 2, b.y + b.h / 2}, 1 - landTime / .42f, 10);
    }
    if (burst > 0 && burstTile >= 0) {
        const auto b = square(burstTile);
        const float t = 1 - burst;
        const auto& d = g.deeds[burstTile];
        const Point target{b.x + b.w / 2, b.y + 9};
        const float u = std::min(1.f, t * 1.5f);
        const float ease = 1 - std::pow(1 - u, 3.f);
        const float x = std::lerp(260.f, target.x, ease),
                    y = std::lerp(499.f, target.y, ease) - 106 * u * (1 - u);
        if (u < 1) models.building(r, d.level, {x, y}, 115 - 72 * ease, 0, d.use);
        particles(target, (t - .36f) * 1.63f, 26);
    }
    if (flash > 0 && page() == Page::Board) {
        int from = -1, to = -1;
        for (int i = 0; i < g.count(); ++i) {
            if (amount[i] < 0 && (from < 0 || amount[i] < amount[from])) from = i;
            if (amount[i] > 0 && (to < 0 || amount[i] > amount[to])) to = i;
        }
        if (from >= 0 && to >= 0 && amount[from] == -amount[to]) {
            const auto centerOf = [&](int seat) {
                if (g.count() == 2) return Point{1058, 269.f + 172 * seat};
                const int rows = (g.count() + 1) / 2;
                const float pitch = std::min(94.f, 268.f / rows);
                return Point{950.f + 222 * (seat % 2), 245 + (268 - pitch * rows) / 2 + pitch * (seat / 2 + .5f)};
            };
            const auto a = centerOf(from), b = centerOf(to);
            for (int i = 0; i < 7; ++i) {
                const float u = (1.2f - flash - i * .058f) * 1.55f;
                if (u <= 0 || u >= 1) continue;
                const float arc = 4 * u * (1 - u);
                models.coin(
                    r, {std::lerp(a.x, b.x, u) - (a.x == b.x ? 43 * arc : 0), std::lerp(a.y, b.y, u) - 44 * arc},
                    24 + 10 * arc, 540 * u);
            }
        }
    }
    if (g.phase == Phase::Ending && g.log.back().type == Event::BidWon) {
        const float t = std::clamp(elapsed / duration(), 0.f, 1.f);
        const float lift = animation.value(3, 1);
        if (lift > .01f) icon(Crown, 450, 365 - 14 * lift, 82 * lift, -12 + 9 * lift);
        particles({355, 480}, (t - .05f) * 1.68f, 26);
        particles({545, 480}, (t - .13f) * 1.68f, 26);
    }
    if (turnTime < .52f) {
        const float t = turnTime / .52f;
        const auto b = square(g.position());
        icon(Spark, b.x + b.w / 2, b.y + 10 - 14 * t, 43 * std::sin(t * 3.14159f), 160 * t, gold);
    }
}
} // namespace rich
