#pragma once

// library includes
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace gm
{

    // Credits for one point of industry or research, until the seller sets another price.
    inline constexpr double kDefaultTradePrice = 1.0;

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
        double mCredits{ 0.0 }; // Never negative; there is no debt.

        // Without credits nothing new can be ordered.
        bool isExhausted() const
        {
            return mCredits <= 0.0;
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
        std::uint32_t mLastOwnerFactionId{ 0 }; // Set when the owner loses the planet.

        // Natural richness; 1.0 is the homeworld's level.
        double mIndustryRichness{ 1.0 };
        double mResearchRichness{ 1.0 };
        int    mBaseEnergy{ 10 };

        double mIndustryOffer{ 0.0 };                // Industry per second that the owner would sell.
        double mIndustryPrice{ kDefaultTradePrice }; // Credits that it asks per point.
    };

    // What makes a place special, see world/SpecialSites.hpp.
    enum class SiteKind : std::uint8_t
    {
        OreVein,      // In mountains, for industry.
        PowerSource,  // In liquid, for energy.
        CrystalField, // On open land, for research.
    };

    // Covers three by three tiles.
    struct SpecialSite
    {
        SiteKind mKind{ SiteKind::OreVein };
        int      mTileX{ 0 }; // The one in the middle.
        int      mTileY{ 0 };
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
        std::optional<SiteKind> mMatchingSite{}; // Where it can stand even on blocked ground. Only set in definitions.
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
        RocketTower,
        Refinery,
        FusionReactor,
        ResearchCentre,
        LargeStarport,
        CannonTower,
        ShieldGenerator,
    };

    enum class Technology : std::uint8_t
    {
        Mining,
        Rocketry,
        Spaceflight,
        AdvancedScience,
        Warships,
        HeavyIndustry,
        HeavyWeapons,
        DeepSpaceReconnaissance,
        EnhancedRadar,
    };

    struct BuildingInstance : SurfaceBuilding
    {
        std::uint32_t mId{ 0 };
        std::uint32_t mFactionId{ 0 };
        BuildingType  mType{ BuildingType::CommandCenter };
        double        mDamage{ 0.0 };
        double        mReloadSeconds{ 0.0 }; // Time until the next shot.
        Vec2          mShotPosition{};       // Where the last shot hit.
        bool          mIsRepaired{ false };  // On its owner's order, until it is intact.
    };

    // Output per second of one completed building.
    struct BuildingOutput
    {
        double mIndustry{ 0.0 };
        double mResearch{ 0.0 };
        double mCredits{ 0.0 };
    };

    // Resizes the picture of a building, which otherwise fills the width of its footprint.
    // The two styles have pictures of different shapes, so each needs its own factor.
    struct PictureScale
    {
        float mTechnical{ 1.0F }; // Thea and Vulcanic.
        float mAlien{ 1.0F };     // Desert and Ice.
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
        PictureScale              mPictureScale; // Has no effect on the rules.
        std::optional<Technology> mRequiredTechnology{};
        double                    mHitPoints{ 0.0 };   // Cannot be attacked if 0.
        double                    mWeaponRange{ 0.0 }; // Unarmed if 0.
        double                    mShotDamage{ 0.0 };
        double                    mReloadSeconds{ 0.0 };
        double                    mRepairRate{ 0.0 };     // Hit points per second, shared by all it repairs.
        double                    mPrice{ 0.0 };          // Credits, paid with the order.
        double                    mShield{ 0.0 };         // Share of the damage it keeps from its planet's buildings.
        double                    mShipRepairRate{ 0.0 }; // Hit points per second for ships only, whatever the planet's output.
    };

    enum class ShipType : std::uint8_t
    {
        Scout,
        ColonyShip, // Founds a colony and is used up.
        Fighter,
        Battleship,
        Bomber,
        Destroyer,
    };

    struct ShipDefinition
    {
        ShipType                  mType{ ShipType::Scout };
        std::string               mName;
        int                       mIndustryRequired{ 0 };
        double                    mPrice{ 0.0 };  // Credits, paid with the order.
        double                    mUpkeep{ 0.0 }; // Credits per second once completed.
        double                    mSpeed{ 0.0 };  // World units per second.
        double                    mSensorRange{ 0.0 };
        double                    mRadius{ 0.0 };
        double                    mPictureScale{ 1.0 }; // Resizes the picture and the area to click, not the space it needs.
        std::optional<Technology> mRequiredTechnology{};
        double                    mHitPoints{ 1.0 };
        double                    mWeaponRange{ 0.0 }; // Unarmed if 0.
        double                    mShotDamage{ 0.0 };
        double                    mReloadSeconds{ 0.0 };
        BuildingType              mBuiltAt{ BuildingType::Starport };
        std::optional<ShipType>   mStrongAgainst{};       // Hits these ships kCounterFactor times as hard.
        double                    mBuildingFactor{ 1.0 }; // Of its damage, against buildings.

        bool isArmed() const
        {
            return mWeaponRange > 0.0;
        }
    };

    // What is left of a building that was destroyed in combat. It has no effect and
    // disappears when something new is placed on it.
    struct Ruin : SurfaceBuilding
    {
        BuildingType mType{ BuildingType::CommandCenter };
        PlanetType   mSpecies{ PlanetType::Thea }; // Home biome of the last owner's species, for its look.
    };

    // A ship or building that has just been destroyed in combat.
    struct Destruction
    {
        Vec2          mPosition{};
        double        mRadius{ 0.0 };  // In world units.
        std::uint32_t mFactionId{ 0 }; // Who lost it.
        // Only for buildings.
        std::uint32_t               mPlanetId{ 0 };
        std::optional<BuildingType> mBuildingType{};
    };

    // A shot of a ship or a building that has just been fired. All shots hit.
    struct Shot
    {
        Vec2                        mPosition{};
        Vec2                        mTargetPosition{};
        std::uint32_t               mFactionId{ 0 };
        std::uint32_t               mTargetFactionId{ 0 };
        bool                        mHitsBuilding{ false };
        ShipType                    mShipType{ ShipType::Fighter }; // Of the shooter, unless it is a building.
        std::optional<BuildingType> mBuildingType{};                // Of the shooter; none if it is a ship.
    };

    // What happened in one step of the combat.
    struct CombatEvents
    {
        std::vector<Shot>        mShots;
        std::vector<Destruction> mDestructions;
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
        double           mPaidCredits{ 0.0 }; // Refunded when the order is cancelled.
    };

    // An order in the queue of one Starport.
    struct ShipOrder
    {
        std::uint32_t mId{ 0 };
        std::uint32_t mPlanetId{ 0 };
        std::uint32_t mFactionId{ 0 };
        ShipType      mType{ ShipType::Scout };
        int           mRequiredIndustry{ 0 };
        double        mAccumulatedIndustry{ 0.0 };
        double        mPaidCredits{ 0.0 }; // Refunded when the order is cancelled.
    };

    enum class Attitude : std::uint8_t
    {
        Hostile,
        Neutral,
        Friendly,
    };

    struct PeaceOffer
    {
        std::uint32_t mFactionId{ 0 }; // Who offers it.
        double        mCredits{ 0.0 }; // A gift to the other side, already paid, or, if negative, a demand.
    };

    // The last peace offer that was declined.
    struct PeaceRefusal
    {
        std::uint32_t         mFactionId{ 0 }; // Who declined it.
        std::optional<double> mPrice{};        // What it wants instead or, if negative, would pay; none if not told.
        std::uint32_t         mCount{ 0 };     // Of all refusals so far, so that each one is noticed.
    };

    // How two factions that have met stand to each other; see core/Diplomacy.hpp.
    struct Relation
    {
        std::array<std::uint32_t, 2>           mFactionIds{};
        std::array<std::optional<Attitude>, 2> mAttitudes{};           // None until that side has chosen.
        double                                 mWarningSeconds{ 0.0 }; // Until a declared war begins.
        double                                 mSeconds{ 0.0 };        // Since the last change or declined offer.
        std::optional<PeaceOffer>              mPeaceOffer{};
        std::optional<PeaceRefusal>            mPeaceRefusal{};
    };

    // One faction buys industry for one of its planets from a planet of another one.
    struct TradeRoute
    {
        std::uint32_t mBuyerFactionId{ 0 };
        std::uint32_t mSellerFactionId{ 0 };
        std::uint32_t mSellerPlanetId{ 0 };
        std::uint32_t mReceiverPlanetId{ 0 };
        double        mAmount{ 0.0 };                       // Industry per second that the buyer wants.
        double        mAcceptedPrice{ kDefaultTradePrice }; // The most that it pays per point.
    };

    // One faction buys research from another one. Research belongs to the whole empire, so
    // no planets are involved.
    struct ResearchRoute
    {
        std::uint32_t mBuyerFactionId{ 0 };
        std::uint32_t mSellerFactionId{ 0 };
        double        mAmount{ 0.0 };                       // Research per second that the buyer wants.
        double        mAcceptedPrice{ kDefaultTradePrice }; // The most that it pays per point.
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
        double        mSpeed{ 0.0 };
        double        mSensorRange{ 0.0 };
        double        mRadius{ 8.0 };
        bool          mHasDestination{ false };
        std::uint32_t mTargetPlanetId{ 0 };  // Planet to colonize on arrival; 0 for none.
        Vec2          mHeading{ 0.0, -1.0 }; // Unit vector; ships start facing up.
        ShipType      mType{ ShipType::Scout };
        double        mHitPoints{ 1.0 };
        std::uint32_t mTargetShipId{ 0 };     // Ship to pursue and attack; 0 for none.
        std::uint32_t mAttackedPlanetId{ 0 }; // Planet to attack; 0 for none.
        std::uint32_t mTargetBuildingId{ 0 }; // The only target there; 0 for its defences and command centre.
        double        mReloadSeconds{ 0.0 };  // Time until the next shot.
        Vec2          mShotPosition{};        // Where the last shot hit.
        double        mDetourSide{ 0.0 };     // Side on which it passes an obstacle; 0 for none.
        double        mDetourStart{ 0.0 };    // Distance left when that began.
        double        mDetourSeconds{ 0.0 };  // Time spent on it.
    };

    // The part of the galaxy a faction has seen, as a grid of square cells.
    struct ExploredMap
    {
        Vec2                      mOrigin{}; // Upper left corner in world units.
        double                    mCellSize{ 10.0 };
        int                       mWidth{ 0 };
        int                       mHeight{ 0 };
        std::vector<std::uint8_t> mCells; // 1 once explored.
    };

    // What debug mode makes easier for testing, each on its own; to be removed later. They
    // come from data/config.ini and are not part of a saved game.
    struct DebugShortcuts
    {
        bool mInstantBuildings{ false };
        bool mInstantShips{ false };
        bool mInstantResearch{ false };
        bool mFreeOrders{ false }; // Buildings and ships cost no credits; their upkeep stays.

        bool operator==( const DebugShortcuts& ) const = default;
    };

    struct Faction
    {
        std::uint32_t              mId{ 0 };
        std::string                mName;
        Species                    mSpecies;
        std::uint32_t              mHomeworldId{ 0 };
        std::vector<std::uint32_t> mDiscoveredPlanetIds;
        ExploredMap                mExplored;
        ResourceStock              mResources;
        double                     mResearchOffer{ 0.0 };                // Research per second that it would sell.
        double                     mResearchPrice{ kDefaultTradePrice }; // Credits that it asks per point.
        // Progress on the current research, pooled from all owned planets.
        double                    mResearchPoints{ 0.0 };
        std::optional<Technology> mCurrentResearch;
        std::vector<Technology>   mTechnologies;
        bool                      mIsDefeated{ false };
        bool                      mIsNeutral{ false }; // Takes no part in the contest for victory.
        DebugShortcuts            mShortcuts;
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
