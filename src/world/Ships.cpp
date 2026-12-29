// library includes
#include <array>

// project includes
#include "world/Ships.hpp"

namespace gm
{
    namespace
    {

        const std::array<ShipDefinition, 6>& shipDefinitions()
        {
            // Type, name, industry to build, price in credits, upkeep in credits per
            // second, speed and sensor range in world units, radius, size of the picture,
            // technology needed, hit points. Armed ships also have a weapon range, damage per shot and seconds
            // between shots. Then the building that builds it, a Starport if left out, the
            // ship it is strong against, and the factor for its damage to buildings.
            static const std::array<ShipDefinition, 6> definitions{ {
            { ShipType::Scout, "Scout", 400, 100.0, 0.2, 25.0, 67.0, 1.3, 1.0, Technology::Spaceflight, 40.0 },
            { ShipType::ColonyShip, "Colony Ship", 800, 300.0, 0.2, 12.0, 60.0, 1.6, 1.0, Technology::Spaceflight, 80.0 },
            { ShipType::Fighter, "Fighter", 1000, 400.0, 1.0, 20.0, 60.0, 1.5, 1.0, Technology::Warships, 120.0, 8.0, 10.0, 1.0,
              BuildingType::Starport, ShipType::Bomber },
            { ShipType::Bomber, "Bomber", 1600, 700.0, 2.0, 14.0, 60.0, 1.7, 1.0, Technology::HeavyWeapons, 180.0, 8.0, 45.0, 3.0,
              BuildingType::LargeStarport, ShipType::Battleship, 2.0 },
            { ShipType::Destroyer, "Destroyer", 1800, 800.0, 2.0, 15.0, 60.0, 2.0, 1.0, Technology::HeavyWeapons, 280.0, 8.5, 15.0, 1.0,
              BuildingType::LargeStarport, ShipType::Fighter, 0.5 },
            { ShipType::Battleship, "Battleship", 3000, 1500.0, 3.0, 9.0, 60.0, 2.5, 1.0, Technology::HeavyWeapons, 600.0, 9.0, 40.0, 2.0,
              BuildingType::LargeStarport, ShipType::Destroyer },
            } };
            return definitions;
        }

    } // namespace

    bool buildsShips( BuildingType type )
    {
        return !shipsBuiltAt( type ).empty();
    }

    const ShipDefinition* shipDefinition( ShipType type )
    {
        for( const ShipDefinition& definition : shipDefinitions() )
        {
            if( definition.mType == type )
                return &definition;
        }
        return nullptr;
    }

    std::vector<ShipType> shipsBuiltAt( BuildingType type )
    {
        std::vector<ShipType> types;
        for( const ShipDefinition& definition : shipDefinitions() )
        {
            if( definition.mBuiltAt == type )
                types.push_back( definition.mType );
        }
        return types;
    }

    double shotDamage( const ShipDefinition& shooter, ShipType target )
    {
        return shooter.mShotDamage * ( shooter.mStrongAgainst == target ? kCounterFactor : 1.0 );
    }

} // namespace gm
