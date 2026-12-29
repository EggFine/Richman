#pragma once
#include <string>
namespace rich {
class Narration {
    void* voice{};
    bool initialized{}, speaking{};

  public:
    Narration() = default;
    Narration(const Narration&) = delete;
    Narration& operator=(const Narration&) = delete;
    ~Narration();
    void update(const std::string& text);
};
} // namespace rich
