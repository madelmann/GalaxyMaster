#pragma once

// library includes
#include <compare>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

// project includes
#include "core/Diplomacy.hpp"
#include "core/WorldState.hpp"

// The messages at the edge of the screen. Their geometry is part of BottomPanel.
namespace gm
{

    // In the order in which they are shown.
    enum class NoticeType
    {
        FirstContact, // Asks for an attitude.
        PeaceOffer,   // Asks for an answer.
        Urgent,       // Stays until it is clicked.
        Alert,        // A warning, mostly about fighting; disappears by itself.
        Important,    // Stays until it is clicked or no longer true.
        Info,         // Disappears by itself.
    };

    enum class NoticeTopic
    {
        Diplomacy,
        Purchase,
        IndustrySale,
        ResearchSale,
        View,
        Warships, // Enemy ones that one of the faction's planets sees.
        BuildingAttack,
        BuildingLoss,
        Saving,
        Loading,
    };

    // What a message is about. A newer one about the same replaces it.
    struct NoticeSubject
    {
        NoticeTopic   mTopic{ NoticeTopic::Diplomacy };
        std::uint32_t mFactionId{ 0 }; // The other faction; 0 if it is about none in particular.
        std::uint32_t mPlanetId{ 0 };  // The selling planet of a purchase, 0 for research; or the one in danger.

        auto operator<=>( const NoticeSubject& ) const = default;
    };

    struct Notice
    {
        NoticeType          mType{ NoticeType::Info };
        NoticeSubject       mSubject;
        std::string         mText;
        std::uint32_t       mId{ 0 };            // To dismiss it; 0 for those that wait for a decision.
        double              mSecondsLeft{ 0.0 }; // Only for Alert and Info.
        std::optional<Vec2> mPosition{};         // Of a building.
    };

    // Turns changes in the relations, the trade and the view of one faction, and enemy ships
    // near its planets, into messages.
    class NoticeLog
    {
     public:
        // Takes the present state as known, without messages about it.
        void catchUp( const WorldState& world, std::uint32_t factionId );
        // Asks for a second order to load, because the running match gets lost.
        void askToLoad( const std::string& key );
        void dismiss( std::uint32_t noticeId );
        // Whether that question is still shown.
        bool                       isAskingToLoad() const;
        const std::vector<Notice>& notices() const
        {
            return mNotices;
        }
        // Reports whether loading the quicksave has worked; the error is empty if so.
        void reportLoading( const std::string& error );
        // Reports the buildings among these that the faction has lost.
        void reportLosses( const std::vector<Destruction>& destructions, std::uint32_t factionId );
        // Reports whether the player's order to save has worked; the error is empty if so.
        void reportSaving( const std::string& error );
        void update( const WorldState& world, std::uint32_t factionId, double deltaSeconds );

     private:
        // Something about the trade or enemy ships that has been reported and is not reported again
        // before it has been over for a while.
        struct Condition
        {
            double mPrice{ 0.0 };
            double mSecondsLeft{ 0.0 }; // Until it is forgotten, once it is over.
            bool   mHolds{ true };
        };

        void add( NoticeType type, const NoticeSubject& subject, const std::string& text,
                  const std::optional<Vec2>& position = std::nullopt );
        // Drops the conditions that have been over long enough, and the messages about them.
        void forgetConditions( double deltaSeconds );
        // Reports a condition that holds now if it is new or its price has changed.
        void report( NoticeType type, const NoticeSubject& subject, const std::string& text, double memorySeconds, double price = 0.0,
                     const std::optional<Vec2>& position = std::nullopt );
        void updateBuildings( const WorldState& world, std::uint32_t factionId );
        void updateDiplomacy( const WorldState& world, std::uint32_t factionId );
        void updateShips( const WorldState& world, std::uint32_t factionId );
        void updateTrade( const WorldState& world, std::uint32_t factionId );
        void updateView( const WorldState& world, std::uint32_t factionId );

        std::map<NoticeSubject, Condition>           mConditions;
        std::map<std::uint32_t, double>              mDamages;                // Of each building of the faction, as of the last update.
        int                                          mFarthestZoomLevel{ 2 }; // As of the last update.
        std::map<std::uint32_t, int>                 mLosses;                 // Buildings in the current message about each planet.
        std::uint32_t                                mNextId{ 1 };
        std::vector<Notice>                          mNotices;
        std::map<std::uint32_t, std::uint32_t>       mRefusals;  // Of peace by each faction, as of the last update.
        std::map<std::uint32_t, diplomacy::Standing> mStandings; // As of the last update.
    };

    // Whether a click on a message about this leads to the trade window.
    bool isAboutTrade( NoticeTopic topic );
    // Where a message about fighting leads: to the building, or to the enemy ship closest to
    // the planet, or the planet itself if the ships are gone. Nothing for other messages.
    std::optional<Vec2> noticePosition( const WorldState& world, std::uint32_t factionId, const Notice& notice );
    // First contacts and peace offers that wait for an answer. They come from the state
    // of the match, so they cannot get lost.
    std::vector<Notice> openDecisions( const WorldState& world, std::uint32_t factionId );
    // Whether one of the faction's planets sees warships of an enemy.
    bool seesEnemyWarships( const WorldState& world, std::uint32_t factionId );

} // namespace gm
