#pragma once

// library includes
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace gm
{

    struct Vec2
    {
        double x{ 0.0 };
        double y{ 0.0 };

        Vec2 operator+( const Vec2& rhs ) const
        {
            return { x + rhs.x, y + rhs.y };
        }
        Vec2 operator-( const Vec2& rhs ) const
        {
            return { x - rhs.x, y - rhs.y };
        }
        Vec2 operator*( double scalar ) const
        {
            return { x * scalar, y * scalar };
        }
        Vec2& operator+=( const Vec2& rhs )
        {
            x += rhs.x;
            y += rhs.y;
            return *this;
        }
    };

    enum class PlanetType : std::uint8_t
    {
        Thea,
        Desert,
        Vulcanic,
        Ice
    };

    struct ResourceStock
    {
        double credits{ 0.0 }; // Negative while in debt.

        bool inDebt() const
        {
            return credits < 0.0;
        }

        bool canAfford( const ResourceStock& cost ) const
        {
            return credits >= cost.credits;
        }

        void add( const ResourceStock& amount )
        {
            credits += amount.credits;
        }

        bool subtract( const ResourceStock& cost )
        {
            if( !canAfford( cost ) )
                return false;
            credits -= cost.credits;
            return true;
        }
    };

    // Every homeworld starts with the same size, energy and richness (1.0).
    inline constexpr double kHomeworldRadius     = 29.0;
    inline constexpr int    kHomeworldBaseEnergy = 15;

    struct Planet
    {
        std::uint32_t id{ 0 };
        Vec2          position{};
        PlanetType    type{ PlanetType::Thea };
        double        radius{ 20.0 };
        bool          isHomeworld{ false };
        std::uint32_t ownerFactionId{ 0 };

        // Natural richness; 1.0 is the homeworld's level.
        double industryRichness{ 1.0 };
        double researchRichness{ 1.0 };
        int    baseEnergy{ 10 };
    };

    struct TileOffset
    {
        int x{ 0 };
        int y{ 0 };
    };

    struct SurfaceBuilding
    {
        int                     tileX{ 0 }; // Sprite pivot tile; footprint offsets are relative to it.
        int                     tileY{ 0 };
        float                   visualWidthTiles{ 3.0F };
        float                   visualHeightTiles{ 3.0F };
        float                   visualPivotOffsetXTiles{ 0.0F };
        float                   visualPivotOffsetYTiles{ 0.0F };
        std::vector<TileOffset> footprint{ { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } };
    };

    enum class BuildingType : std::uint8_t
    {
        CommandCenter,
        DrillingTower,
        IronMine,
        Barracks,
        Repair,
        Starport,
        Windtrap,
        Laboratory,
        TradingPost,
    };

    enum class Technology : std::uint8_t
    {
        Mining,
        Rocketry,
        Spaceflight,
    };

    struct BuildingInstance : SurfaceBuilding
    {
        std::uint32_t id{ 0 };
        std::uint32_t factionId{ 0 };
        BuildingType  type{ BuildingType::CommandCenter };
    };

    // Output per second of one completed building.
    struct BuildingOutput
    {
        double industry{ 0.0 };
        double research{ 0.0 };
        double credits{ 0.0 };
    };

    struct BuildingDefinition
    {
        BuildingType              type{ BuildingType::CommandCenter };
        std::string               name;
        int                       industryRequired{ 0 };
        BuildingOutput            output;
        int                       energySupply{ 0 };
        int                       energyDemand{ 0 }; // Used continuously once completed.
        double                    upkeep{ 0.0 };     // Credits per second once completed.
        SurfaceBuilding           surface;
        std::optional<Technology> requiredTechnology{};
    };

    struct ConstructionOrder
    {
        std::uint32_t    id{ 0 };
        std::uint32_t    planetId{ 0 };
        std::uint32_t    factionId{ 0 };
        BuildingType     buildingType{ BuildingType::CommandCenter };
        BuildingInstance building;
        int              requiredIndustry{ 0 };
        double           accumulatedIndustry{ 0.0 };
    };

    struct Species
    {
        std::string name;
        PlanetType  homeworldType{ PlanetType::Thea };
    };

    struct Ship
    {
        std::uint32_t id{ 0 };
        std::uint32_t factionId{ 0 };
        std::string   name;
        Vec2          position{};
        Vec2          destination{};
        double        speed{ 85.0 };
        double        sensorRange{ 260.0 };
        double        radius{ 8.0 };
        bool          hasDestination{ false };
    };

    struct Faction
    {
        std::uint32_t              id{ 0 };
        std::string                name;
        Species                    species;
        std::uint32_t              homeworldId{ 0 };
        std::vector<std::uint32_t> discoveredPlanetIds;
        ResourceStock              resources;
        // Pooled from all owned planets and spent when a technology is completed.
        double                    researchPoints{ 0.0 };
        std::optional<Technology> currentResearch;
        std::vector<Technology>   technologies;
    };

    inline const char* planetTypeName( PlanetType type )
    {
        switch( type )
        {
            case PlanetType::Thea: return "Thea";
            case PlanetType::Desert: return "Desert";
            case PlanetType::Vulcanic: return "Vulcanic";
            case PlanetType::Ice: return "Ice";
        }
        return "Unknown";
    }

} // namespace gm
