#pragma once
#include "Game.hpp"
#include "Renderer/Layer3D.hpp"
#include "Renderer/Renderer2D.hpp"

namespace rich {
class Models {
  public:
    void load(be::Renderer2D&);
    void card(be::Renderer2D&, bool fate, float t, float offset);
    void roll(be::Renderer2D&, Dice face, float phase, float time);
    void building(be::Renderer2D&, int level, be::Point2D center, float size, float turn = 0);
    void token(be::Renderer2D&, int id, be::Point2D center, float size, float angle = 0);
    std::array<be::Point2D, 40> city(be::Renderer2D&, const Game&, be::Rect2D, float yawAngle, float zoom,
                                     float clock, bool dusk);
    void coin(be::Renderer2D&, be::Point2D center, float size, float angle = 0);

  private:
    std::array<be::Mesh, 6> houses, litHouses;
    std::array<be::Mesh, maxPlayers> figures;
    be::Mesh islandBase, lot, marker, train, boat, motor, lamp, canopy, tower, facade, chimney, beacon;
    bool cityGpu{};
    float cityClock = -1, cityAngle{}, cityScale{};
    bool night{};
    uint64_t lastSerial{};
    be::Mesh die;
    std::array<be::Mesh, 2> cards;
    Dice shown{};
    bool rolling{};
    float yaw = -10;
    int lastLevel = -1;
};
} // namespace rich
