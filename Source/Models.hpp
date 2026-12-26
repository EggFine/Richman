#pragma once
#include "Game.hpp"
#include "City.hpp"
#include "Assets/ModelCache.hpp"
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
    void city(be::Renderer2D&, const Game&, const CityFrame&);
    void coin(be::Renderer2D&, be::Point2D center, float size, float angle = 0);

  private:
    std::array<be::Mesh, 6> houses, litHouses;
    std::array<be::Mesh, maxPlayers> figures;
    be::Mesh islandBase, lot, marker, train, boat, motor, lamp, canopy, tower, facade, chimney, beacon;
    be::Mesh pedestrian, flag, plank, wheel, roadBlock, spark, foam, shadow, parkTree, pier, worker;
    std::array<be::Mesh, maxPlayers> rides;
    std::array<be::Mesh, 3> landmarks;
    be::Mesh palm;
    be::ModelCache cache;
    const be::Mesh* aircraft{};
    be::scene::Stage stage;
    bool cityGpu{};
    glm::mat4 lastView{1};
    float cityClock = -1;
    Phase cityPhase = Phase::Over;
    int citySpace = -1, cityMap = -1;
    uint64_t lastSerial{};
    be::Mesh die, tray;
    std::array<be::Mesh, 2> cards;
    Dice shown{};
    bool rolling{};
    float yaw = -10;
    int lastLevel = -1;
};
} // namespace rich
