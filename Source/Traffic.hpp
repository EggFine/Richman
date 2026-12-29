#pragma once
#include "Catalog.hpp"
#include "Navigation/Graph.hpp"
#include <array>
#include <memory>
#include <vector>
#include <string>

namespace rich {
inline constexpr int bayMap = 3;
inline constexpr int maxSpaces = 64;
enum class Hub { None, Metro, Airport, Port, Depot, Exchange };
enum class Ride { Road, Branch, Metro, Boat, Flight, Express };
enum class Bulletin { Clear, Line, Holiday, Storm, Works, Expo, Fuel };
inline constexpr Label facilities[]{{"道路", "Street"}, {"地铁站", "Metro"}, {"机场", "Airport"},
                                    {"港口", "Port"},   {"仓库", "Depot"},   {"商圈", "Arcade"}};
inline constexpr Label services[]{{"主路", "Road"},  {"支路", "Branch"}, {"地铁", "Metro"},
                                  {"渡轮", "Ferry"}, {"航班", "Flight"}, {"加班车", "Extra metro"}};
inline constexpr Label districts[]{{"南湾港区", "South Bay"},
                                   {"西岸工场", "West Works"},
                                   {"北城商都", "North City"},
                                   {"东海度假区", "East Beach"}};
inline constexpr Label trafficNews[]{{"全线通行", "All lines open"}, {"地铁增开", "Metro express"},
                                     {"旅游旺季", "Travel week"},    {"台风预警", "Storm warning"},
                                     {"支路施工", "Roadworks"},      {"城市展会", "Trade fair"},
                                     {"油价上涨", "Fuel surge"}};
struct ProductOrder {
    Label name;
    int bond, reward, turns;
};
inline constexpr ProductOrder freight[]{{{"生鲜水果", "Fresh fruit"}, 200, 800, 2},
                                        {{"电子产品", "Electronics"}, 500, 1800, 3},
                                        {{"工业设备", "Machinery"}, 1000, 3200, 4},
                                        {{"珠宝", "Jewellery"}, 2000, 5000, 3}};
struct Shipment {
    int type = -1, goal = -1, remaining{};
    bool fresh{};
};
struct Lease {
    int owner = -1, until{};
    Money paid{};
};
// Exits are offsets from the start of each district. Nodes and addresses stay stable in saves.
struct RoutePlan {
    std::array<int, 4> exits{};
    std::array<int, 4> bends{};
    std::array<int, maxSpaces> hubFrom = [] {
        std::array<int, maxSpaces> ids{};
        for (int j = 0; j < maxSpaces; ++j) ids[j] = j;
        return ids;
    }();
    int startCash = 15000, payday = 2000;
    bool reverse{};
    bool operator==(const RoutePlan&) const = default;
    static RoutePlan standard(int count);
    bool valid(int count) const;
};
struct TransportMap {
    be::nav::Graph roads;
    std::vector<Hub> hubs;
    std::vector<int> airports, platforms, docks, depots;
    RoutePlan plan;
    explicit TransportMap(int count, const RoutePlan&);
    int road(int from) const;
    int branch(int from) const;
    int region(int from) const { return from / (roads.size() / 4); }
    int link(int from, Ride) const;
    int goal(int dock, int type) const;
};
std::string encodePlan(int route, std::span<const int> layout, const RoutePlan&);
bool decodePlan(std::string_view code, int route, std::vector<int>& layout, RoutePlan&);
struct Option {
    Ride ride = Ride::Road;
    int next = -1;
    int cost{};
    int landing = -1;
    Money known{};
    std::vector<int> path;
};
struct Journey {
    std::shared_ptr<const TransportMap> map;
    bool used{}, offered{}, tendered{};
    Ride ride = Ride::Road;
    int next = -1, tender = -1;
    std::array<int, 4> volume{};
    std::array<Lease, maxSpaces> leases{};
};
} // namespace rich
