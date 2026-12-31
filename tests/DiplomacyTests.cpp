// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "ai/NeutralAI.hpp"
#include "core/Diplomacy.hpp"
#include "ui/DiplomacyWindow.hpp"
#include "ui/NoticeLog.hpp"

namespace gm::test
{
    namespace
    {

        using diplomacy::Standing;

        // Two factions that have met but not chosen an attitude yet.
        struct Meeting
        {
            TestMatch mMatch;

            Meeting()
            {
                mMatch.mWorld.mRelations = { Relation{ .mFactionIds = { kPlayer, kOpponent } } };
            }

            bool answer( std::uint32_t factionId, bool accepts )
            {
                return mMatch.mRules.execute( mMatch.mWorld, AnswerPeace{ factionId, other( factionId ), accepts } );
            }
            bool choose( std::uint32_t factionId, Attitude attitude )
            {
                return mMatch.mRules.execute( mMatch.mWorld, SetAttitude{ factionId, other( factionId ), attitude } );
            }
            bool offer( std::uint32_t factionId, double credits )
            {
                return mMatch.mRules.execute( mMatch.mWorld, OfferPeace{ factionId, other( factionId ), credits } );
            }
            static std::uint32_t other( std::uint32_t factionId )
            {
                return factionId == kPlayer ? kOpponent : kPlayer;
            }
            Standing standing() const
            {
                return diplomacy::standing( mMatch.mWorld, kPlayer, kOpponent );
            }
            // What the AI of the opponent does now.
            void think( double aggression )
            {
                NeutralAI ai;
                ai.configure( kOpponent, mMatch.faction( kOpponent ).mHomeworldId, AIProfile::Defender, aggression );
                for( const GameCommand& command : ai.update( mMatch.mWorld, mMatch.mRules, 2.0 ) )
                    mMatch.mRules.execute( mMatch.mWorld, command );
            }
        };

        void testAttitudes( TestRunner& runner )
        {
            Meeting meeting;
            runner.check( meeting.standing() == Standing::Unsettled, "relations are unsettled after the contact" );
            runner.check( diplomacy::canAttack( meeting.mMatch.mWorld, kPlayer, kOpponent ), "then an attack is allowed" );
            runner.check( meeting.choose( kPlayer, Attitude::Friendly ), "an attitude can be chosen" );
            runner.check( meeting.standing() == Standing::Unsettled, "one side alone settles nothing" );
            meeting.choose( kOpponent, Attitude::Neutral );
            runner.check( meeting.standing() == Standing::Neutral, "the worse attitude counts" );
            meeting.choose( kOpponent, Attitude::Friendly );
            runner.check( meeting.standing() == Standing::Friendly, "both are friendly" );
            runner.check( !diplomacy::canAttack( meeting.mMatch.mWorld, kPlayer, kOpponent ), "friends cannot attack" );

            Meeting hostile;
            hostile.choose( kOpponent, Attitude::Hostile );
            runner.check( hostile.standing() == Standing::War, "hostile at first contact means war at once" );
            runner.check( !hostile.choose( kPlayer, Attitude::Friendly ), "a war does not end by a change of attitude" );
        }

        void testContact( TestRunner& runner )
        {
            TestMatch match;
            match.mWorld.mRelations.clear();
            match.advance( 5.0 );
            runner.check( match.mWorld.mRelations.empty(), "far apart there is no contact" );
            runner.check( !match.mRules.execute( match.mWorld, SetAttitude{ kPlayer, kOpponent, Attitude::Friendly } ),
                          "and no attitude to choose" );
            const Planet& home = *match.mWorld.mGalaxy.findPlanet( match.faction( kOpponent ).mHomeworldId );
            match.addShip( kPlayer, ShipType::Scout, home.mPosition );
            match.advance( 5.0 );
            runner.check( match.mWorld.mRelations.size() == 1, "a ship at a foreign planet makes contact, once" );
            runner.check( diplomacy::standing( match.mWorld, kOpponent, kPlayer ) == Standing::Unsettled, "for both sides" );
            match.faction( kOpponent ).mIsDefeated = true;
            match.advance( 5.0 );
            runner.check( match.mWorld.mRelations.empty(), "relations end with a faction" );
        }

        void testDeclaration( TestRunner& runner )
        {
            Meeting meeting;
            meeting.mMatch.revealGalaxy();
            meeting.choose( kPlayer, Attitude::Neutral );
            meeting.choose( kOpponent, Attitude::Neutral );
            const std::uint32_t target = meeting.mMatch.faction( kOpponent ).mHomeworldId;
            const std::uint32_t shipId = meeting.mMatch.addShip( kPlayer, ShipType::Fighter, { 0.0, 0.0 } );
            const AttackPlanet  attack{ kPlayer, { shipId }, target };
            runner.check( !meeting.mMatch.mRules.execute( meeting.mMatch.mWorld, attack ), "no attack in peace" );
            runner.check( meeting.choose( kPlayer, Attitude::Hostile ), "a war can be declared" );
            runner.check( meeting.standing() == Standing::WarDeclared, "it begins with a warning" );
            runner.check( !meeting.choose( kPlayer, Attitude::Neutral ), "it cannot be withdrawn" );
            diplomacy::update( meeting.mMatch.mWorld, diplomacy::kWarWarningSeconds - 1.0 );
            runner.check( !meeting.mMatch.mRules.execute( meeting.mMatch.mWorld, attack ), "no attack during the warning" );
            diplomacy::update( meeting.mMatch.mWorld, 2.0 );
            runner.check( meeting.standing() == Standing::War, "then the war begins" );
            runner.check( meeting.mMatch.mRules.execute( meeting.mMatch.mWorld, attack ), "and attacks are allowed" );
            meeting.offer( kPlayer, 0.0 );
            meeting.answer( kOpponent, true );
            meeting.mMatch.advance( 1.0 );
            runner.check( meeting.mMatch.mWorld.mShips.at( shipId ).mAttackedPlanetId == 0, "peace ends the attack" );
        }

        void testPeace( TestRunner& runner )
        {
            Meeting meeting;
            runner.check( !meeting.offer( kPlayer, 0.0 ), "peace needs a war" );
            meeting.choose( kPlayer, Attitude::Hostile );
            double& own   = meeting.mMatch.faction( kPlayer ).mResources.mCredits;
            double& other = meeting.mMatch.faction( kOpponent ).mResources.mCredits;
            own           = 500.0;
            other         = 200.0;
            runner.check( !meeting.offer( kPlayer, 600.0 ), "a gift must be affordable" );
            runner.check( meeting.offer( kPlayer, 200.0 ), "peace can be offered with a gift" );
            runner.check( own == 300.0 && other == 200.0, "which is set aside at once" );
            runner.check( !meeting.offer( kPlayer, 600.0 ) && own == 300.0, "an offer that cannot be paid changes nothing" );
            runner.check( meeting.offer( kPlayer, 500.0 ) && own == 0.0, "a new offer may use the credits of the one it replaces" );
            runner.check( meeting.offer( kPlayer, -100.0 ) && own == 500.0, "a demand sets nothing aside" );
            meeting.offer( kPlayer, 200.0 );
            meeting.answer( kOpponent, false );
            runner.check( own == 500.0 && other == 200.0, "a declined gift is returned" );
            meeting.offer( kPlayer, 200.0 );
            meeting.offer( kOpponent, 0.0 );
            runner.check( own == 500.0, "so is one that is answered by another offer" );
            meeting.offer( kPlayer, 200.0 );
            runner.check( !meeting.answer( kPlayer, true ), "one's own offer cannot be accepted" );
            runner.check( meeting.answer( kOpponent, true ), "the other side accepts" );
            runner.check( own == 300.0 && other == 400.0, "then the credits change hands" );
            runner.check( meeting.standing() == Standing::Neutral, "and both are neutral" );

            meeting.mMatch.setRelation( kPlayer, kOpponent, Attitude::Hostile );
            meeting.offer( kPlayer, -500.0 );
            runner.check( !meeting.answer( kOpponent, true ) && other == 400.0, "a demand beyond the credits cannot be met" );
            runner.check( meeting.answer( kOpponent, false ) && meeting.standing() == Standing::War, "declining continues the war" );
            meeting.offer( kPlayer, -300.0 );
            runner.check( meeting.answer( kOpponent, true ) && own == 600.0 && other == 100.0, "a demand is paid by the other side" );
        }

        void testPrice( TestRunner& runner )
        {
            // The price that the AI names is the lowest that it accepts.
            for( const double aggression : { 0.0, 0.2, 0.3, 0.31, 0.5, 0.77, 1.0 } )
            {
                Meeting meeting;
                meeting.choose( kPlayer, Attitude::Hostile );
                meeting.mMatch.faction( kPlayer ).mResources.mCredits   = 5000.0;
                meeting.mMatch.faction( kOpponent ).mResources.mCredits = 350.0;
                meeting.offer( kPlayer, -1000.0 );
                meeting.think( aggression );
                const std::optional<PeaceRefusal> refusal = meeting.mMatch.mWorld.mRelations[ 0 ].mPeaceRefusal;
                runner.check( refusal && refusal->mFactionId == kOpponent && refusal->mPrice, "an AI that declines names its price" );
                if( !refusal || !refusal->mPrice )
                    continue;
                const double price = *refusal->mPrice;
                runner.check( std::remainder( price, diplomacy::kPeaceCreditStep ) == 0.0 && price > -350.0,
                              "which can be offered, and which it can pay" );
                meeting.offer( kPlayer, price - diplomacy::kPeaceCreditStep );
                meeting.think( aggression );
                runner.check( meeting.standing() == Standing::War, "it declines anything below" );
                meeting.offer( kPlayer, price );
                meeting.think( aggression );
                runner.check( meeting.standing() == Standing::Neutral && !meeting.mMatch.mWorld.mRelations[ 0 ].mPeaceRefusal,
                              "and accepts exactly that" );
                runner.checkNear( meeting.mMatch.faction( kPlayer ).mResources.mCredits, 5000.0 - price, "for that price" );
            }

            Meeting beaten;
            beaten.choose( kPlayer, Attitude::Hostile );
            const double before = beaten.mMatch.faction( kPlayer ).mResources.mCredits;
            beaten.offer( kPlayer, 100.0 );
            beaten.mMatch.faction( kOpponent ).mIsDefeated = true;
            diplomacy::update( beaten.mMatch.mWorld, 0.25 );
            runner.checkNear( beaten.mMatch.faction( kPlayer ).mResources.mCredits, before, "an offer to a defeated faction is returned" );
        }

        void testRivals( TestRunner& runner )
        {
            Meeting hostile;
            hostile.think( 1.0 );
            runner.check( hostile.standing() == Standing::War, "an aggressive AI starts a war at first contact" );
            Meeting calm;
            calm.think( 0.4 );
            runner.check( diplomacy::attitude( calm.mMatch.mWorld, kOpponent, kPlayer ) == Attitude::Neutral, "a calm one stays neutral" );
            Meeting kind;
            kind.think( 0.0 );
            runner.check( diplomacy::attitude( kind.mMatch.mWorld, kOpponent, kPlayer ) == Attitude::Friendly,
                          "a peaceful one is friendly" );

            Meeting war;
            war.choose( kPlayer, Attitude::Hostile );
            war.mMatch.faction( kPlayer ).mResources.mCredits = 5000.0;
            war.offer( kPlayer, 0.0 );
            war.think( 1.0 );
            runner.check( war.standing() == Standing::War && !war.mMatch.mWorld.mRelations[ 0 ].mPeaceOffer,
                          "an aggressive AI declines peace without credits" );
            war.offer( kPlayer, 5000.0 );
            war.think( 1.0 );
            runner.check( war.standing() == Standing::Neutral, "but credits convince it" );

            Meeting tired;
            tired.choose( kPlayer, Attitude::Hostile );
            tired.think( 0.0 );
            runner.check( !tired.mMatch.mWorld.mRelations[ 0 ].mPeaceOffer, "a peaceful AI fights back for a while" );
            tired.mMatch.mWorld.mRelations[ 0 ].mSeconds = 100000.0;
            tired.think( 0.0 );
            runner.check( tired.mMatch.mWorld.mRelations[ 0 ].mPeaceOffer.has_value(), "and then offers peace" );
        }

        void testWindow( TestRunner& runner )
        {
            Meeting     meeting;
            NoticeLog   log;
            WorldState& world = meeting.mMatch.mWorld;
            runner.check( openDecisions( world, kPlayer ).size() == 1, "a first contact asks for an attitude" );
            meeting.choose( kPlayer, Attitude::Neutral );
            meeting.choose( kOpponent, Attitude::Neutral );
            log.update( world, kPlayer, 0.0 );
            runner.check( openDecisions( world, kPlayer ).empty(), "until it is chosen" );
            meeting.choose( kOpponent, Attitude::Hostile );
            log.update( world, kPlayer, 0.0 );
            runner.check( log.notices().size() == 1 && log.notices()[ 0 ].mType == NoticeType::Urgent, "a declaration of war is urgent" );
            const std::uint32_t noticeId = log.notices().empty() ? 0 : log.notices()[ 0 ].mId;
            log.update( world, kPlayer, 1000.0 );
            runner.check( log.notices().size() == 1, "and stays" );
            log.dismiss( noticeId );
            runner.check( log.notices().empty(), "until it is clicked" );
            meeting.mMatch.setRelation( kPlayer, kOpponent, Attitude::Hostile );
            log.update( world, kPlayer, 1000.0 );
            meeting.offer( kPlayer, 0.0 );
            meeting.mMatch.mRules.execute( world, AnswerPeace{ kOpponent, kPlayer, false, 800.0 } );
            log.update( world, kPlayer, 0.0 );
            runner.check( log.notices().size() == 1 && log.notices()[ 0 ].mType == NoticeType::Important
                          && log.notices()[ 0 ].mText.find( peacePriceText( 800.0 ) ) != std::string::npos,
                          "a declined offer is reported with the price" );
            log.dismiss( log.notices().empty() ? 0 : log.notices()[ 0 ].mId );
            log.update( world, kPlayer, 0.0 );
            runner.check( log.notices().empty(), "once" );
            meeting.offer( kPlayer, 0.0 );
            meeting.answer( kOpponent, false );
            log.update( world, kPlayer, 0.0 );
            runner.check( log.notices().size() == 1, "and again after the next offer" );
            meeting.offer( kOpponent, 0.0 );
            const std::vector<Notice> offers = openDecisions( world, kPlayer );
            runner.check( offers.size() == 1 && offers[ 0 ].mType == NoticeType::PeaceOffer, "a peace offer asks for an answer" );
            meeting.answer( kPlayer, true );
            log.update( world, kPlayer, 0.0 );
            runner.check( log.notices().size() == 1 && log.notices()[ 0 ].mType == NoticeType::Info, "peace is reported" );
            log.update( world, kPlayer, 1000.0 );
            log.update( world, kPlayer, 0.0 );
            runner.check( log.notices().empty(), "for a while" );
        }

    } // namespace

    void testDiplomacy( TestRunner& runner )
    {
        testAttitudes( runner );
        testContact( runner );
        testDeclaration( runner );
        testPeace( runner );
        testPrice( runner );
        testRivals( runner );
        testWindow( runner );
    }

} // namespace gm::test
