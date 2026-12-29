#pragma once

// project includes
#include "world/Types.hpp"

namespace gm
{

    const BuildingDefinition* buildingDefinition( BuildingType type );
    // How much larger than usual the building is drawn for this species.
    float pictureScale( const BuildingDefinition& building, PlanetType species );

} // namespace gm
