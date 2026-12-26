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
    void coin(be::Renderer2D&, be::Point2D center, float size, float angle = 0);

  private:
    std::array<be::Mesh, 6> houses;
    be::Mesh die;
    std::array<be::Mesh, 2> cards;
    Dice shown{};
    bool rolling{};
    float yaw = -10;
    int lastLevel = -1;
};
} // namespace rich
