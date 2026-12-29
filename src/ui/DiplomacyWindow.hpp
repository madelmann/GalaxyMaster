#pragma once

// library includes
#include <cstdint>
#include <map>
#include <string>
#include <vector>

// project includes
#include "core/Diplomacy.hpp"
#include "core/WorldState.hpp"

// What the diplomacy window and the messages at the edge of the screen show. Their
// geometry is part of BottomPanel, like that of the other windows.
namespace gm
{

    enum class NoticeType
    {
        FirstContact, // Asks for an attitude.
        PeaceOffer,   // Asks for an answer.
        Urgent,       // Stays until it is clicked.
        Info,         // Disappears by itself.
    };

    struct Notice
    {
        NoticeType    mType{ NoticeType::Info };
        std::uint32_t mFactionId{ 0 };
        std::string   mText;
        std::uint32_t mId{ 0 };            // To dismiss it; 0 for those that wait for a decision.
        double        mSecondsLeft{ 0.0 }; // Only for Info.
    };

    // One row of the window: a faction that the player has met.
    struct DiplomacyRow
    {
        std::uint32_t       mFactionId{ 0 };
        diplomacy::Standing mStanding{ diplomacy::Standing::NoContact };
        bool                mOffersPeace{ false }; // It waits for the player's answer.
    };

    // Turns changes in the relations of one faction into messages.
    class NoticeLog
    {
     public:
        // Takes the present relations as known, without messages about them.
        void                       catchUp( const WorldState& world, std::uint32_t factionId );
        void                       dismiss( std::uint32_t noticeId );
        const std::vector<Notice>& notices() const
        {
            return mNotices;
        }
        void update( const WorldState& world, std::uint32_t factionId, double deltaSeconds );

     private:
        void add( NoticeType type, std::uint32_t factionId, const std::string& text );

        std::uint32_t                                mNextId{ 1 };
        std::vector<Notice>                          mNotices;
        std::map<std::uint32_t, diplomacy::Standing> mStandings; // As of the last update.
    };

    // The factions that the player has met, by ID.
    std::vector<DiplomacyRow> diplomacyRows( const WorldState& world, std::uint32_t factionId );
    // The name; neutral factions of the same biome share theirs, so it includes the planet.
    std::string factionLabel( const Faction& faction );
    // First contacts and peace offers that wait for an answer. They come from the state
    // of the match, so they cannot get lost.
    std::vector<Notice> openDecisions( const WorldState& world, std::uint32_t factionId );
    // The credits of a peace offer after a step: positive for a gift, negative for a demand.
    double steppedPeaceCredits( double credits, int direction );

} // namespace gm
