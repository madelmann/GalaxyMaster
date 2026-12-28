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
        double mX{ 0.0 };
        double mY{ 0.0 };

        Vec2 operator+( const Vec2& rhs ) const
        {
            return { mX + rhs.mX, mY + rhs.mY };
        }
        Vec2 operator-( const Vec2& rhs ) const
        {
            return { mX - rhs.mX, mY - rhs.mY };
        }
        Vec2 operator*( double scalar ) const
        {
            return { mX * scalar, mY * scalar };
        }
        Vec2& operator+=( const Vec2& rhs )
        {
            mX += rhs.mX;
            mY += rhs.mY;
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
        double mCredits{ 0.0 }; // Negative while in debt.

        bool inDebt() const
        {
            return mCredits < 0.0;
        }

        bool canAfford( const ResourceStock& cost ) const
        {
            return mCredits >= cost.mCredits;
        }

        void add( const ResourceStock& amount )
        {
            mCredits += amount.mCredits;
        }

        bool subtract( const ResourceStock& cost )
        {
            if( !canAfford( cost ) )
                return false;
            mCredits -= cost.mCredits;
            return true;
        }
    };

    // Every homeworld starts with the same size, energy and richness (1.0).
    inline constexpr double kHomeworldRadius     = 29.0;
    inline constexpr int    kHomeworldBaseEnergy = 15;

    struct Planet
    {
        std::uint32_t mId{ 0 };
        Vec2          mPosition{};
        PlanetType    mType{ PlanetType::Thea };
        double        mRadius{ 20.0 };
        bool          mIsHomeworld{ false };
        std::uint32_t mOwnerFactionId{ 0 };

        // Natural richness; 1.0 is the homeworld's level.
        double mIndustryRichness{ 1.0 };
        double mResearchRichness{ 1.0 };
        int    mBaseEnergy{ 10 };
    };

    struct TileOffset
    {
        int mX{ 0 };
        int mY{ 0 };
    };

    struct SurfaceBuilding
    {
        int   mTileX{ 0 }; // Sprite pivot tile; footprint offsets are relative to it.
        int   mTileY{ 0 };
        float mVisualWidthTiles{ 3.0F };
        float mVisualHeightTiles{ 3.0F };
        float mVisualPivotOffsetXTiles{ 0.0F };
        float mVisualPivotOffsetYTiles{ 0.0F };
        std::vector<TileOffset> mFootprint{ { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } };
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
        std::uint32_t mId{ 0 };
        std::uint32_t mFactionId{ 0 };
        BuildingType  mType{ BuildingType::CommandCenter };
    };

    // Output per second of one completed building.
    struct BuildingOutput
    {
        double mIndustry{ 0.0 };
        double mResearch{ 0.0 };
        double mCredits{ 0.0 };
    };

    struct BuildingDefinition
    {
        BuildingType              mType{ BuildingType::CommandCenter };
        std::string               mName;
        int                       mIndustryRequired{ 0 };
        BuildingOutput            mOutput;
        int                       mEnergySupply{ 0 };
        int                       mEnergyDemand{ 0 }; // Used continuously once completed.
        double                    mUpkeep{ 0.0 };     // Credits per second once completed.
        SurfaceBuilding           mSurface;
        std::optional<Technology> mRequiredTechnology{};
    };

    struct ConstructionOrder
    {
        std::uint32_t    mId{ 0 };
        std::uint32_t    mPlanetId{ 0 };
        std::uint32_t    mFactionId{ 0 };
        BuildingType     mBuildingType{ BuildingType::CommandCenter };
        BuildingInstance mBuilding;
        int              mRequiredIndustry{ 0 };
        double           mAccumulatedIndustry{ 0.0 };
    };

    struct Species
    {
        std::string mName;
        PlanetType  mHomeworldType{ PlanetType::Thea };
    };

    struct Ship
    {
        std::uint32_t mId{ 0 };
        std::uint32_t mFactionId{ 0 };
        std::string   mName;
        Vec2          mPosition{};
        Vec2          mDestination{};
        double        mSpeed{ 85.0 };
        double        mSensorRange{ 260.0 };
        double        mRadius{ 8.0 };
        bool          mHasDestination{ false };
    };

    struct Faction
    {
        std::uint32_t              mId{ 0 };
        std::string                mName;
        Species                    mSpecies;
        std::uint32_t              mHomeworldId{ 0 };
        std::vector<std::uint32_t> mDiscoveredPlanetIds;
        ResourceStock              mResources;
        // Pooled from all owned planets and spent when a technology is completed.
        double                    mResearchPoints{ 0.0 };
        std::optional<Technology> mCurrentResearch;
        std::vector<Technology>   mTechnologies;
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
