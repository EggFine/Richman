#pragma once
#include "Game.hpp"
#include "Harbor.hpp"
#include "Renderer/Layer3D.hpp"
#include "Renderer/Renderer2D.hpp"
#include <memory>
#include <unordered_map>

namespace rich {
class Models {
  public:
    void load(be::Renderer2D&);
    void card(be::Renderer2D&, bool fate, float t, float offset);
    void roll(be::Renderer2D&, Dice face, float phase, float time);
    void building(be::Renderer2D&, int level, be::Point2D center, float size, float turn = 0,
                  Use use = Use::Home);
    void token(be::Renderer2D&, int id, be::Point2D center, float size, float angle = 0);
    void city(be::Renderer2D&, const Game&, const CityFrame&);
    void exhibit(be::Renderer2D&, be::Rect2D bounds, int id, bool architecture, int level, float angle,
                 float clock, bool night, bool high);
    void coin(be::Renderer2D&, be::Point2D center, float size, float angle = 0);

  private:
    be::Mesh islandBase, lot, marker, train, boat, reflection, motor, flag, roadBlock, spark, foam, shadow, pier;
    std::array<be::Mesh, 3> landmarks;
    std::shared_ptr<const be::Mesh> aircraft;
    be::scene::Stage stage;
    struct Bounds {
        glm::vec3 center, half;
    };
    std::unordered_map<const be::Mesh*, Bounds> bounds;
    std::vector<be::Model3D> visible;
    void gather(const be::scene::View&, glm::vec3 sun, bool high);
    Harbor harbor;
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
    Use lastUse = Use::Home;
    std::array<bool, 36> thumbnails{};
};
} // namespace rich
