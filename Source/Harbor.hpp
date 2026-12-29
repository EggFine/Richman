#pragma once
#include "City.hpp"
#include "Renderer/Renderer2D.hpp"
#include "Assets/ModelCache.hpp"
#include <memory>
#include <unordered_map>
namespace rich {
// The immutable mesh library is shared between every occurrence of a component.
struct Harbor {
    std::shared_ptr<const be::ModelParts> parts;
    be::ModelParts nightParts;
    std::unordered_map<const be::Mesh*, const be::Mesh*> distant;
    void prepare();
    const be::Mesh* part(std::string_view name) const;
    void driver(be::scene::Stage&, int id, glm::vec3 position, float angle, float scale, float travel,
                float clock, float turn, float look, bool braking, bool moving) const;
    void lot(be::scene::Stage&, glm::mat4 pose, Use use, int level, float construction, float night,
             glm::vec3 tint = glm::vec3(1), bool upgrade = false) const;
    void waterfront(be::scene::Stage&, float clock, float night, int route, bool close) const;
    void paint(be::Renderer2D&, const std::string&, Use, int, float, int) const;
};
} // namespace rich
