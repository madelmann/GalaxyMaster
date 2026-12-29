#pragma once

// library includes
#include <compare>
#include <cstdint>
#include <map>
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
    };

    // What a message is about. A newer one about the same replaces it.
    struct NoticeSubject
    {
        NoticeTopic   mTopic{ NoticeTopic::Diplomacy };
        std::uint32_t mFactionId{ 0 }; // The other faction; 0 if it is about none in particular.
        std::uint32_t mPlanetId{ 0 };  // The selling planet of a purchase; 0 for research.

        auto operator<=>( const NoticeSubject& ) const = default;
    };

    struct Notice
    {
        NoticeType    mType{ NoticeType::Info };
        NoticeSubject mSubject;
        std::string   mText;
        std::uint32_t mId{ 0 };            // To dismiss it; 0 for those that wait for a decision.
        double        mSecondsLeft{ 0.0 }; // Only for Info.
    };

    // Turns changes in the relations, the trade and the view of one faction into messages.
    class NoticeLog
    {
     public:
        // Takes the present state as known, without messages about it.
        void                       catchUp( const WorldState& world, std::uint32_t factionId );
        void                       dismiss( std::uint32_t noticeId );
        const std::vector<Notice>& notices() const
        {
            return mNotices;
        }
        void update( const WorldState& world, std::uint32_t factionId, double deltaSeconds );

     private:
        // Something about the trade that has been reported and is not reported again
        // before it has been over for a while.
        struct Condition
        {
            double mPrice{ 0.0 };
            double mSecondsLeft{ 0.0 }; // Until it is forgotten, once it is over.
            bool   mHolds{ true };
        };

        void add( NoticeType type, const NoticeSubject& subject, const std::string& text );
        // Reports a condition that holds now if it is new or its price has changed.
        void report( NoticeType type, const NoticeSubject& subject, const std::string& text, double memorySeconds, double price = 0.0 );
        void updateDiplomacy( const WorldState& world, std::uint32_t factionId );
        void updateTrade( const WorldState& world, std::uint32_t factionId, double deltaSeconds );
        void updateView( const WorldState& world, std::uint32_t factionId );

        std::map<NoticeSubject, Condition>           mConditions;
        int                                          mFarthestZoomLevel{ 2 }; // As of the last update.
        std::uint32_t                                mNextId{ 1 };
        std::vector<Notice>                          mNotices;
        std::map<std::uint32_t, std::uint32_t>       mRefusals;  // Of peace by each faction, as of the last update.
        std::map<std::uint32_t, diplomacy::Standing> mStandings; // As of the last update.
    };

    // First contacts and peace offers that wait for an answer. They come from the state
    // of the match, so they cannot get lost.
    std::vector<Notice> openDecisions( const WorldState& world, std::uint32_t factionId );

} // namespace gm
