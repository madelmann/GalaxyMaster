#pragma once

// project includes
#include "world/Types.hpp"

namespace gm
{

    const BuildingDefinition* buildingDefinition( BuildingType type );
    // Whether the newer building is a stronger variant of the older one and can be built
    // in its place.
    bool canReplace( BuildingType newer, BuildingType older );
    // How much larger than usual the building is drawn for this species.
    float pictureScale( const BuildingDefinition& building, PlanetType species );

} // namespace gm
