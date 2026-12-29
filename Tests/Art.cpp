#include "Harbor.hpp"
#include "Core/File.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace rich;
#define CHECK(x)                                                                                                 \
    do {                                                                                                         \
        if (!(x)) throw std::runtime_error(std::to_string(__LINE__) + " " + #x);                                 \
    } while (false)
int main(int argc, char** argv) try {
    CHECK(argc == 2);
    Harbor harbor;
    harbor.parts =
        std::make_shared<be::ModelParts>(be::decodeModelParts(be::readFile(be::fromUtf8(argv[1]), 32u << 20)));
    harbor.prepare();
    size_t detail = 0, distant = 0;
    for (const auto& [name, model] : *harbor.parts) {
        CHECK(!model.indices.empty() && model.indices.size() % 3 == 0);
        CHECK(std::ranges::all_of(model.vertices, [](const be::Vertex& v) {
            return std::isfinite(glm::length(v.position)) && std::abs(glm::length(v.normal) - 1) < .001f &&
                   v.uv1.x >= 0 && v.uv1.x <= 1 && v.uv1.y >= 0 && v.uv1.y <= 1;
        }));
        if (name.starts_with("distant_")) {
            distant += model.indices.size();
            continue;
        }
        CHECK(harbor.distant.contains(&model));
        detail += model.indices.size();
    }
    CHECK(distant > 0 && distant < detail);
    be::scene::Stage stage;
    for (int i = 0; i < maxPlayers; ++i) {
        stage.clear();
        harbor.driver(stage, i, {}, 0, 1, 1, 2, .6f, .1f, true, true);
        const auto parts = stage.models();
        CHECK(std::ranges::count(parts, harbor.part("wheel"), &be::Model3D::mesh) == 4);
        CHECK(parts.front().mesh == harbor.part("kart" + std::to_string(i)));
        CHECK(std::ranges::any_of(parts, [](const auto& m) { return m.surface.emission > 1; }));
    }
    for (int k = 0; k < int(developments.size()); ++k)
        for (int level = 0; level <= maxLevel; ++level) {
            stage.clear();
            harbor.lot(stage, glm::mat4(1), Use(k), level, 1, 0);
            const auto count = stage.models().size();
            CHECK(count == size_t(3 + level));
            if (!level) continue;
            const auto lower = stage.models()[1].transform;
            stage.clear();
            harbor.lot(stage, glm::mat4(1), Use(k), level, 0, 1, glm::vec3(1), true);
            CHECK(stage.models().size() + 2 == count && stage.models()[1].transform == lower);
        }
    std::cout << "Library triangles: " << detail / 3 << " detailed, " << distant / 3 << " distant\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
