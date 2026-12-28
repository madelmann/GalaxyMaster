#pragma once

// library includes
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

// project includes
#include "world/Types.hpp"

namespace gm
{

    inline constexpr int kMaxPlanetMapSize      = 32;
    inline constexpr int kPlanetTileGraphicSize = 64;

    struct PlanetMapTile
    {
        std::int32_t  empire{ 0 };
        std::uint16_t surfaceTileIndex{ 0 };
        bool          passable{ true };
        std::int32_t  shipIndex{ -1 };
        std::int32_t  tag{ -1 };
    };

    struct PlanetMap
    {
        int                                                              size{ kMaxPlanetMapSize };
        std::array<PlanetMapTile, kMaxPlanetMapSize * kMaxPlanetMapSize> tiles{};

        PlanetMapTile& at( int x, int y )
        {
            return tiles[ static_cast<std::size_t>( y * kMaxPlanetMapSize + x ) ];
        }
        const PlanetMapTile& at( int x, int y ) const
        {
            return tiles[ static_cast<std::size_t>( y * kMaxPlanetMapSize + x ) ];
        }
    };

    bool loadPlanetMap( const std::filesystem::path& path, PlanetMap& map, std::string& error );
    bool generatePlanetMap( PlanetMap& map, PlanetType type, std::uint32_t seed, int size = kMaxPlanetMapSize );
    bool planetMapTileIsWithinPlanet( const Planet& planet, const PlanetMap& map, int tileX, int tileY );
    bool planetMapCoordinatesAtWorldPosition( const Planet& planet, const PlanetMap& map, const Vec2& position, int& tileX, int& tileY );
    bool planetMapTileAtWorldPosition( const Planet& planet, const PlanetMap& map, const Vec2& position, int& tileX, int& tileY );
    Vec2 planetMapTileCenter( const Planet& planet, const PlanetMap& map, int tileX, int tileY );
    int  planetMapSizeForRadius( double radius );
    bool canPlaceSurfaceBuilding( const Planet& planet, const PlanetMap& map, const SurfaceBuilding& building,
                                  const std::vector<BuildingInstance>& existingBuildings );
    bool findSurfaceBuildingPlacement( const Planet& planet, const PlanetMap& map, SurfaceBuilding& building,
                                       const std::vector<BuildingInstance>& existingBuildings );

} // namespace gm
