// library includes
#include <algorithm>
#include <cmath>
#include <cstdio>

// project includes
#include "core/WorldRules.hpp"
#include "ui/Text.hpp"
#include "world/Buildings.hpp"
#include "world/Ships.hpp"
#include "world/SpecialSites.hpp"

namespace gm
{
    namespace
    {

        // Fills each line as far as possible. A part ends with a comma, a colon or two spaces.
        std::vector<std::string> wrapAt( const std::string& text, std::size_t columns, bool onlyBetweenParts )
        {
            const auto canBreak = [ & ]( std::size_t position ) {
                if( text[ position ] != ' ' )
                    return false;
                const char previous = text[ position - 1 ];
                return !onlyBetweenParts || previous == ',' || previous == ':' || text.compare( position, 2, "  " ) == 0;
            };
            std::vector<std::string> lines;
            std::size_t              start = 0;
            while( text.size() - start > columns )
            {
                std::size_t end = start + columns;
                while( end > start && !canBreak( end ) )
                    --end;
                // Without a place to break, the line has to be too long.
                if( end == start )
                    break;
                const std::size_t last = text.find_last_not_of( ' ', end );
                lines.push_back( text.substr( start, last + 1 - start ) );
                start = std::min( text.find_first_not_of( ' ', end ), text.size() );
            }
            lines.push_back( text.substr( start ) );
            return lines;
        }

    } // namespace

    std::string decimal( double value )
    {
        const long  tenths = std::lround( std::abs( value ) * 10.0 );
        std::string text   = value < 0.0 && tenths != 0 ? "-" : "";
        text += std::to_string( tenths / 10 );
        if( tenths % 10 != 0 )
            text += "." + std::to_string( tenths % 10 );
        return text;
    }

    std::string describeBuilding( const BuildingDefinition& definition )
    {
        std::string text = definition.mName + ":";
        const auto  add  = [ & ]( const std::string& part ) { text += "  " + part; };
        if( definition.mEnergySupply > 0 )
        {
            add( "+" + std::to_string( definition.mEnergySupply ) + " energy" );
        }
        const BuildingOutput& output = definition.mOutput;
        if( output.mIndustry > 0.0 )
            add( "+" + decimal( output.mIndustry ) + " industry/s" );
        if( output.mResearch > 0.0 )
            add( "+" + decimal( output.mResearch ) + " research/s" );
        if( output.mCredits > 0.0 )
            add( "+" + decimal( output.mCredits ) + " Cr/s" );
        if( definition.mWeaponRange > 0.0 )
        {
            add( decimal( definition.mShotDamage / definition.mReloadSeconds ) + " damage/s, range " + decimal( definition.mWeaponRange ) );
        }
        if( definition.mRepairRate > 0.0 )
            add( "repairs " + decimal( definition.mRepairRate ) + " hull/s for " + decimal( WorldRules::kRepairCreditsPerHitPoint )
                 + " Cr each" );
        if( definition.mShield > 0.0 )
            add( "keeps " + percent( definition.mShield ) + " of the damage from the planet's buildings" );
        if( definition.mEnergyDemand > 0 )
        {
            add( "uses " + std::to_string( definition.mEnergyDemand ) + " energy" );
        }
        if( definition.mUpkeep > 0.0 )
        {
            char upkeep[ 32 ];
            std::snprintf( upkeep, sizeof( upkeep ), "costs %.2f Cr/s", definition.mUpkeep );
            add( upkeep );
        }
        if( definition.mSurface.mMatchingSite )
            add( "+" + percent( kSiteBonus ) + " on a special site: " + siteName( *definition.mSurface.mMatchingSite ) );
        return text;
    }

    std::string describeShip( const ShipDefinition& definition )
    {
        std::string text = definition.mName;
        std::string bonuses;
        const auto  addBonus = [ & ]( double factor, const std::string& target ) {
            bonuses += ( bonuses.empty() ? "x" : ", x" ) + decimal( factor ) + " vs " + target;
        };
        switch( definition.mType )
        {
            case ShipType::Scout: text += ": explores space"; break;
            case ShipType::ColonyShip: text += ": founds a colony"; break;
            case ShipType::Fighter:
            case ShipType::Bomber:
            case ShipType::Destroyer:
            case ShipType::Battleship:
                text += ": " + decimal( definition.mShotDamage / definition.mReloadSeconds ) + " damage/s";
                if( definition.mStrongAgainst )
                    addBonus( kCounterFactor, shipDefinition( *definition.mStrongAgainst )->mName );
                if( definition.mBuildingFactor != 1.0 )
                    addBonus( definition.mBuildingFactor, "buildings" );
                if( !bonuses.empty() )
                    text += " (" + bonuses + ")";
                text += ", range " + decimal( definition.mWeaponRange );
                break;
        }
        return text + ", hull " + hitPointText( definition.mHitPoints ) + ", sensors " + decimal( definition.mSensorRange ) + ", speed "
               + decimal( definition.mSpeed ) + ", costs " + decimal( definition.mUpkeep ) + " Cr/s";
    }

    std::string hitPointText( double hitPoints )
    {
        constexpr double kRoundingError = 1e-6;
        return std::to_string( std::max( std::lround( std::ceil( hitPoints - kRoundingError ) ), 0L ) );
    }

    std::string percent( double value )
    {
        return std::to_string( std::lround( value * 100.0 ) ) + "%";
    }

    std::vector<std::string> wrapText( const std::string& text, std::size_t columns, std::size_t maximumLines )
    {
        std::vector<std::string> lines = wrapAt( text, columns, true );
        if( lines.size() > maximumLines || lines.back().size() > columns )
            lines = wrapAt( text, columns, false );
        return lines;
    }

} // namespace gm
