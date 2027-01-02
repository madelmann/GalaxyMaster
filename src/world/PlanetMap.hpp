#pragma once

// library includes
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

// project includes
#include "world/Types.hpp"

namespace gm
{

    inline constexpr int kMaxPlanetMapSize      = 32;
    inline constexpr int kPlanetTileGraphicSize = 64;

    struct PlanetMapTile
    {
        std::int32_t  mEmpire{ 0 };
        std::uint16_t mSurfaceTileIndex{ 0 };
        bool          mPassable{ true };
        std::int32_t  mShipIndex{ -1 };
        std::int32_t  mTag{ -1 };
    };

    struct PlanetMap
    {
        int                                                              mSize{ kMaxPlanetMapSize };
        std::array<PlanetMapTile, kMaxPlanetMapSize * kMaxPlanetMapSize> mTiles{};
        std::vector<SpecialSite>                                         mSites;

        PlanetMapTile& at( int x, int y )
        {
            return mTiles[ static_cast<std::size_t>( y * kMaxPlanetMapSize + x ) ];
        }
        const PlanetMapTile& at( int x, int y ) const
        {
            return mTiles[ static_cast<std::size_t>( y * kMaxPlanetMapSize + x ) ];
        }
    };

    // The surface of a planet is a disc seen at an angle: turned by 45 degrees and half as
    // high. This converts an offset from the planet's centre from the square tile grid to
    // the galaxy, and back.
    Vec2 gridToGalaxy( const Vec2& offset );
    Vec2 galaxyToGrid( const Vec2& offset );
    // How far apart two positions are along the surface. Buildings measure their ranges like
    // this, and so do ships that fire at them; on the screen such a range is an ellipse.
    double surfaceDistance( const Vec2& a, const Vec2& b );
    // Whether both cover a common tile.
    bool footprintsOverlap( const SurfaceBuilding& a, const SurfaceBuilding& b );
    bool loadPlanetMap( const std::filesystem::path& path, PlanetMap& map, std::string& error );
    bool planetMapTileIsWithinPlanet( const Planet& planet, const PlanetMap& map, int tileX, int tileY );
    bool planetMapCoordinatesAtWorldPosition( const Planet& planet, const PlanetMap& map, const Vec2& position, int& tileX, int& tileY );
    bool planetMapTileAtWorldPosition( const Planet& planet, const PlanetMap& map, const Vec2& position, int& tileX, int& tileY );
    Vec2 planetMapTileCenter( const Planet& planet, const PlanetMap& map, int tileX, int tileY );
    int  planetMapSizeForRadius( double radius );
    bool canPlaceSurfaceBuilding( const Planet& planet, const PlanetMap& map, const SurfaceBuilding& building,
                                  const std::vector<BuildingInstance>& existingBuildings );
    // Moves the building to the free site nearest to where it is.
    bool findSurfaceBuildingPlacement( const Planet& planet, const PlanetMap& map, SurfaceBuilding& building,
                                       const std::vector<BuildingInstance>& existingBuildings );

} // namespace gm
