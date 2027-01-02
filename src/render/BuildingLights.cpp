// library includes
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

// project includes
#include "render/BuildingLights.hpp"

namespace gm
{
    namespace
    {

        // The technical pictures have warning lamps and lit windows.
        constexpr std::array<BuildingLight, 3> kCommandCenter{ { { 0.50F, 0.06F, 0.048F, LightColor::Red, LightKind::Blink },
                                                                 { 0.10F, 0.83F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                 { 0.90F, 0.83F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 2> kDrillingTower{ { { 0.50F, 0.04F, 0.048F, LightColor::Red, LightKind::Blink },
                                                                 { 0.56F, 0.10F, 0.048F, LightColor::Amber, LightKind::Blink } } };
        constexpr std::array<BuildingLight, 2> kIronMine{ { { 0.47F, 0.05F, 0.048F, LightColor::Red, LightKind::Blink },
                                                            { 0.85F, 0.43F, 0.048F, LightColor::Red, LightKind::Blink } } };
        constexpr std::array<BuildingLight, 2> kRepair{ { { 0.22F, 0.04F, 0.048F, LightColor::Amber, LightKind::Blink },
                                                          { 0.40F, 0.04F, 0.048F, LightColor::Amber, LightKind::Blink } } };
        // The lamps of the Starport run around counterclockwise, the red ones only at work.
        constexpr std::array<BuildingLight, 7> kStarport{ { { 0.88F, 0.22F, 0.048F, LightColor::Amber, LightKind::Run },
                                                            { 0.12F, 0.22F, 0.048F, LightColor::Amber, LightKind::Run },
                                                            { 0.30F, 0.49F, 0.048F, LightColor::Amber, LightKind::Run },
                                                            { 0.72F, 0.49F, 0.048F, LightColor::Amber, LightKind::Run },
                                                            { 0.60F, 0.03F, 0.048F, LightColor::Red, LightKind::Run, true },
                                                            { 0.44F, 0.03F, 0.048F, LightColor::Red, LightKind::Run, true },
                                                            { 0.14F, 0.07F, 0.048F, LightColor::Red, LightKind::Run, true } } };
        constexpr std::array<BuildingLight, 1> kWindtrap{ { { 0.76F, 0.19F, 0.048F, LightColor::Red, LightKind::Blink } } };
        constexpr std::array<BuildingLight, 2> kLaboratory{ { { 0.57F, 0.05F, 0.048F, LightColor::Red, LightKind::Blink },
                                                              { 0.24F, 0.40F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 2> kTradingPost{ { { 0.31F, 0.09F, 0.048F, LightColor::Amber, LightKind::Blink },
                                                               { 0.12F, 0.37F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 1> kRocketTower{ { { 0.47F, 0.08F, 0.048F, LightColor::Red, LightKind::Blink } } };
        constexpr std::array<BuildingLight, 3> kRefinery{ { { 0.30F, 0.04F, 0.048F, LightColor::Red, LightKind::Blink },
                                                            { 0.36F, 0.09F, 0.048F, LightColor::Amber, LightKind::Blink },
                                                            { 0.17F, 0.66F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        // The core of the reactor and its top glow as one.
        constexpr std::array<BuildingLight, 2> kFusionReactor{ { { 0.50F, 0.44F, 0.150F, LightColor::Amber, LightKind::Beat },
                                                                 { 0.50F, 0.11F, 0.090F, LightColor::Amber, LightKind::Beat } } };
        constexpr std::array<BuildingLight, 3> kResearchCentre{ { { 0.51F, 0.02F, 0.048F, LightColor::Red, LightKind::Blink },
                                                                  { 0.37F, 0.22F, 0.048F, LightColor::Red, LightKind::Blink },
                                                                  { 0.21F, 0.62F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 2> kLargeStarport{ { { 0.28F, 0.72F, 0.150F, LightColor::Glow, LightKind::Pulse },
                                                                 { 0.62F, 0.08F, 0.048F, LightColor::Amber, LightKind::Blink } } };
        constexpr std::array<BuildingLight, 2> kCannonTower{ { { 0.81F, 0.04F, 0.048F, LightColor::Red, LightKind::Blink },
                                                               { 0.80F, 0.49F, 0.050F, LightColor::Red, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 2> kShieldGenerator{ { { 0.49F, 0.14F, 0.150F, LightColor::Glow, LightKind::Pulse },
                                                                   { 0.73F, 0.53F, 0.070F, LightColor::Amber, LightKind::Pulse } } };

        // On the alien pictures the bulbs swell and fade.
        constexpr std::array<BuildingLight, 3> kAlienCommandCenter{ { { 0.57F, 0.27F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                      { 0.35F, 0.40F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                      { 0.74F, 0.59F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 3> kAlienDrillingTower{ { { 0.52F, 0.14F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                      { 0.62F, 0.66F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                      { 0.82F, 0.61F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 3> kAlienIronMine{ { { 0.65F, 0.21F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                 { 0.29F, 0.32F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                 { 0.28F, 0.86F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 3> kAlienRepair{ { { 0.27F, 0.47F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                               { 0.73F, 0.51F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                               { 0.52F, 0.77F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 2> kAlienStarport{ { { 0.48F, 0.55F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                 { 0.49F, 0.13F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 4> kAlienWindtrap{ { { 0.50F, 0.22F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                 { 0.32F, 0.47F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                 { 0.68F, 0.47F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                 { 0.50F, 0.64F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 2> kAlienLaboratory{ { { 0.54F, 0.18F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                   { 0.27F, 0.58F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 3> kAlienTradingPost{ { { 0.68F, 0.38F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                    { 0.49F, 0.13F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                    { 0.26F, 0.17F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 3> kAlienRocketTower{ { { 0.30F, 0.55F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                    { 0.51F, 0.55F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                    { 0.23F, 0.34F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 2> kAlienRefinery{ { { 0.24F, 0.66F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                 { 0.76F, 0.66F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 3> kAlienFusionReactor{ { { 0.50F, 0.73F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                      { 0.30F, 0.76F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                      { 0.70F, 0.76F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 2> kAlienResearchCentre{ { { 0.48F, 0.16F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                       { 0.48F, 0.62F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 3> kAlienLargeStarport{ { { 0.38F, 0.22F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                      { 0.53F, 0.34F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                      { 0.78F, 0.62F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 3> kAlienCannonTower{ { { 0.35F, 0.46F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                    { 0.78F, 0.68F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                    { 0.40F, 0.72F, 0.070F, LightColor::Glow, LightKind::Pulse } } };
        constexpr std::array<BuildingLight, 3> kAlienShieldGenerator{ { { 0.50F, 0.14F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                        { 0.80F, 0.55F, 0.070F, LightColor::Glow, LightKind::Pulse },
                                                                        { 0.30F, 0.48F, 0.070F, LightColor::Glow, LightKind::Pulse } } };

        std::span<const BuildingLight> alienLights( BuildingType type );
        std::span<const BuildingLight> technicalLights( BuildingType type );

        std::span<const BuildingLight> alienLights( BuildingType type )
        {
            switch( type )
            {
                case BuildingType::CommandCenter: return kAlienCommandCenter;
                case BuildingType::DrillingTower: return kAlienDrillingTower;
                case BuildingType::IronMine: return kAlienIronMine;
                case BuildingType::Repair: return kAlienRepair;
                case BuildingType::Starport: return kAlienStarport;
                case BuildingType::Windtrap: return kAlienWindtrap;
                case BuildingType::Laboratory: return kAlienLaboratory;
                case BuildingType::TradingPost: return kAlienTradingPost;
                case BuildingType::RocketTower: return kAlienRocketTower;
                case BuildingType::Refinery: return kAlienRefinery;
                case BuildingType::FusionReactor: return kAlienFusionReactor;
                case BuildingType::ResearchCentre: return kAlienResearchCentre;
                case BuildingType::LargeStarport: return kAlienLargeStarport;
                case BuildingType::CannonTower: return kAlienCannonTower;
                case BuildingType::ShieldGenerator: return kAlienShieldGenerator;
                default: return {};
            }
        }

        std::span<const BuildingLight> technicalLights( BuildingType type )
        {
            switch( type )
            {
                case BuildingType::CommandCenter: return kCommandCenter;
                case BuildingType::DrillingTower: return kDrillingTower;
                case BuildingType::IronMine: return kIronMine;
                case BuildingType::Repair: return kRepair;
                case BuildingType::Starport: return kStarport;
                case BuildingType::Windtrap: return kWindtrap;
                case BuildingType::Laboratory: return kLaboratory;
                case BuildingType::TradingPost: return kTradingPost;
                case BuildingType::RocketTower: return kRocketTower;
                case BuildingType::Refinery: return kRefinery;
                case BuildingType::FusionReactor: return kFusionReactor;
                case BuildingType::ResearchCentre: return kResearchCentre;
                case BuildingType::LargeStarport: return kLargeStarport;
                case BuildingType::CannonTower: return kCannonTower;
                case BuildingType::ShieldGenerator: return kShieldGenerator;
                default: return {};
            }
        }

    } // namespace

    std::span<const BuildingLight> buildingLights( BuildingType type, bool isAlien )
    {
        return isAlien ? alienLights( type ) : technicalLights( type );
    }

    double lightBrightness( std::span<const BuildingLight> lights, std::size_t index, double seconds, std::uint32_t buildingId,
                            bool isBuildingShip )
    {
        constexpr double kBlinkGap       = 2.5; // Between two lamps of a building.
        constexpr double kShortestPeriod = 5.0; // Before a lamp flashes again.
        constexpr double kRunStep        = 1.5; // Until the next lamp of a running light.
        constexpr double kFlashSeconds   = 0.5;
        constexpr double kPulsePeriod    = 6.0;

        const BuildingLight& light = lights[ index ];
        if( light.mOnlyBuildingShips && !isBuildingShip )
            return 0.0;

        // The lights that take turns with this one.
        std::size_t count = 0;
        std::size_t rank  = 0;
        for( std::size_t i = 0; i < lights.size(); ++i )
        {
            if( lights[ i ].mKind != light.mKind || lights[ i ].mOnlyBuildingShips != light.mOnlyBuildingShips )
                continue;
            if( i < index )
                ++rank;
            ++count;
        }

        // Buildings of a kind do not shine together.
        const double time = seconds + std::fmod( buildingId * 0.618, 1.0 ) * 60.0;
        if( light.mKind == LightKind::Pulse || light.mKind == LightKind::Beat )
        {
            const double share = time / kPulsePeriod + ( light.mKind == LightKind::Beat ? 0.0 : static_cast<double>( rank ) / count );
            return 0.7 + 0.3 * std::sin( share * 2.0 * std::numbers::pi );
        }

        double period = std::max( kShortestPeriod, count * kBlinkGap );
        double start  = static_cast<double>( rank ) / count * period;
        if( light.mKind == LightKind::Run )
        {
            period = count * kRunStep;
            // The lamps of a ship under construction flash between the others.
            start = rank * kRunStep + ( light.mOnlyBuildingShips ? kRunStep * 0.5 : 0.0 );
        }
        const double since = std::fmod( time - start + period, period );
        return since < kFlashSeconds ? std::sin( since / kFlashSeconds * std::numbers::pi ) : 0.0;
    }

} // namespace gm
