#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace gm {

struct Vec2 {
    double x{0.0};
    double y{0.0};

    Vec2 operator+(const Vec2& rhs) const { return {x + rhs.x, y + rhs.y}; }
    Vec2 operator-(const Vec2& rhs) const { return {x - rhs.x, y - rhs.y}; }
    Vec2 operator*(double scalar) const { return {x * scalar, y * scalar}; }
    Vec2& operator+=(const Vec2& rhs) { x += rhs.x; y += rhs.y; return *this; }
};

enum class PlanetType : std::uint8_t {
    Thea,
    Desert,
    Vulcanic,
    Ice
};

struct ResourceProfile {
    int minerals{0};
    int energy{0};
    int rareMaterials{0};
};

struct Planet {
    std::uint32_t id{0};
    Vec2 position{};
    PlanetType type{PlanetType::Thea};
    double radius{20.0};
    ResourceProfile resources{};
    bool isHomeworld{false};
    std::uint32_t ownerFactionId{0};
};

struct TileOffset {
    int x{0};
    int y{0};
};

struct SurfaceBuilding {
    int tileX{0}; // Sprite pivot tile; footprint offsets are relative to it.
    int tileY{0};
    float visualWidthTiles{3.0F};
    float visualHeightTiles{3.0F};
    std::vector<TileOffset> footprint{{-1, -1}, {0, -1}, {1, -1},
                                      {-1, 0},  {0, 0},  {1, 0},
                                      {-1, 1},  {0, 1},  {1, 1}};
};

enum class BuildingType : std::uint8_t {
    CommandCenter,
};

struct BuildingInstance : SurfaceBuilding {
    std::uint32_t id{0};
    std::uint32_t factionId{0};
    BuildingType type{BuildingType::CommandCenter};
};

struct Species {
    std::string name;
    PlanetType homeworldType{PlanetType::Thea};
};

struct Ship {
    std::uint32_t id{0};
    std::uint32_t factionId{0};
    std::string name;
    Vec2 position{};
    Vec2 destination{};
    double speed{85.0};
    double sensorRange{260.0};
    double radius{8.0};
    bool hasDestination{false};
};

struct Faction {
    std::uint32_t id{0};
    std::string name;
    Species species;
    std::uint32_t homeworldId{0};
    std::vector<std::uint32_t> discoveredPlanetIds;
};

inline const char* planetTypeName(PlanetType type) {
    switch (type) {
        case PlanetType::Thea: return "Thea";
        case PlanetType::Desert: return "Desert";
        case PlanetType::Vulcanic: return "Vulcanic";
        case PlanetType::Ice: return "Ice";
    }
    return "Unknown";
}

} // namespace gm
