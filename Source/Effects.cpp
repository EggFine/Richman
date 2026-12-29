#include "Table.hpp"
#include <algorithm>
#include <cmath>

namespace rich {
void Table::backdrop() {
    constexpr unsigned skies[]{0x78cdfb, 0xffc18a, 0x72dfe9, 0x79dbe2};
    constexpr unsigned sea[]{0x39bcd8, 0x86aecf, 0x28c6c8, 0x1798b5};
    constexpr unsigned horizon[]{0xe8fbff, 0xffeed7, 0xe5fff2, 0xc9f4f8};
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

} // namespace rich
