#pragma once

// library includes
#include <cstddef>
#include <cstdint>
#include <span>

// project includes
#include "world/Types.hpp"

namespace gm
{

    enum class LightColor
    {
        Red,
        Amber,
        Glow, // The colour of the windows and glowing parts of the species.
    };

    enum class LightKind
    {
        Blink, // A short flash, like a warning lamp.
        Run,   // A flash that moves on to the next lamp of its colour, in the order of the table.
        Pulse, // Swells and fades slowly.
        Beat,  // Like Pulse, but all of a building together.
    };

    // A light on a building's picture. Only a picture; the match does not know about it.
    struct BuildingLight
    {
        float      mX{ 0.0F };      // Share of the picture's width from the left.
        float      mY{ 0.0F };      // Share of the picture's height from the top.
        float      mRadius{ 0.0F }; // Share of the picture's width.
        LightColor mColor{ LightColor::Red };
        LightKind  mKind{ LightKind::Blink };
        bool       mOnlyBuildingShips{ false }; // Dark unless a ship is being built here.
    };

    // How bright this one of a building's lights is at this time, from 0 to 1. The lamps of a
    // building take turns at even intervals, so that few of them are lit at once.
    double lightBrightness( std::span<const BuildingLight> lights, std::size_t index, double seconds, std::uint32_t buildingId,
                            bool isBuildingShip );
    // Where the lights of this building are, on the technical or the alien picture.
    std::span<const BuildingLight> buildingLights( BuildingType type, bool isAlien );

} // namespace gm
