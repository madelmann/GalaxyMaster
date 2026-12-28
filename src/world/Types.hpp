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

struct PlanetProduction {
    int industry{0};
    int energy{0};
    int research{0};
};

struct ResourceStock {
    int credits{0};

    bool canAfford(const ResourceStock& cost) const {
        return credits >= cost.credits;
    }

    void add(const ResourceStock& amount) {
        credits += amount.credits;
    }

    bool subtract(const ResourceStock& cost) {
        if (!canAfford(cost)) return false;
        credits -= cost.credits;
        return true;
    }
};

struct BuildingProduction {
    PlanetProduction planet;
    ResourceStock factionPerSecond;
};

struct BuildingCost {
    ResourceStock resources;
};

struct Planet {
    std::uint32_t id{0};
    Vec2 position{};
    PlanetType type{PlanetType::Thea};
    double radius{20.0};
    PlanetProduction production{}; // Full output, before any energy shortage.
    PlanetProduction baseProduction{};
    int energyDemand{0}; // Used by completed buildings.
    bool isHomeworld{false};
    std::uint32_t ownerFactionId{0};

    // Share of industry and research that runs with the available energy.
    double efficiency() const {
        if (energyDemand <= production.energy) return 1.0;
        return production.energy > 0
                   ? static_cast<double>(production.energy) / energyDemand
                   : 0.0;
    }
    double effectiveIndustry() const { return production.industry * efficiency(); }
    double effectiveResearch() const { return production.research * efficiency(); }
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
    float visualPivotOffsetXTiles{0.0F};
    float visualPivotOffsetYTiles{0.0F};
    std::vector<TileOffset> footprint{{-1, -1}, {0, -1}, {1, -1},
                                      {-1, 0},  {0, 0},  {1, 0},
                                      {-1, 1},  {0, 1},  {1, 1}};
};

enum class BuildingType : std::uint8_t {
    CommandCenter,
    DrillingTower,
    IronMine,
    Barracks,
    Repair,
    Starport,
    Windtrap,
};

struct BuildingInstance : SurfaceBuilding {
    std::uint32_t id{0};
    std::uint32_t factionId{0};
    BuildingType type{BuildingType::CommandCenter};
};

struct BuildingDefinition {
    BuildingType type{BuildingType::CommandCenter};
    std::string name;
    ResourceStock cost;
    int industryRequired{0};
    int energyDemand{0}; // Used continuously once completed.
    BuildingProduction production;
    SurfaceBuilding surface;
};

struct ConstructionOrder {
    std::uint32_t id{0};
    std::uint32_t planetId{0};
    std::uint32_t factionId{0};
    BuildingType buildingType{BuildingType::CommandCenter};
    BuildingInstance building;
    int requiredIndustry{0};
    double accumulatedIndustry{0.0};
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
    ResourceStock resources;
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
