#pragma once

// library includes
#include <SDL3/SDL.h>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// project includes
#include "core/GameContext.hpp"
#include "render/Font.hpp"
#include "render/InterfaceStyle.hpp"
#include "render/LandscapeQueue.hpp"
#include "render/LiquidMotion.hpp"
#include "render/MountainSheet.hpp"
#include "render/PictureMask.hpp"
#include "ui/OptionsScreen.hpp"
#include "ui/SaveScreen.hpp"
#include "ui/StartScreen.hpp"

namespace gm
{

    class Renderer
    {
     public:
        Renderer();
        // A tile of the building or construction whose picture is the frontmost one at this
        // position, as a position in the galaxy. None if no picture is there.
        std::optional<Vec2> buildingTileAt( const WorldState& world, const Camera& camera, const Vec2& position ) const;
        void                draw( const GameContext& context );
        void drawOptionsScreen( const OptionsScreen& screen, const OptionsScreenState& state, const std::vector<OptionsRow>& rows,
                                PlanetType planetType, int screenWidth, int screenHeight );
        void drawSaveScreen( const SaveScreen& screen, const SaveScreenState& state, PlanetType planetType, int screenWidth,
                             int screenHeight );
        void drawStartScreen( const StartScreen& screen, const StartScreenState& state, int screenWidth, int screenHeight );
        bool initialize( SDL_Window* window );
        // Enlarges the whole picture by this factor from the next frame on.
        void setScale( int scale );
        void setVerticalSync( bool isOn );
        void shutdown();

     private:
        static constexpr float kSoonTagWidth = 36.0F;

        // The order of the pictures in Icons.bmp; made by tools/generate_interface_icons.py.
        enum class Icon
        {
            Credits,
            Income,
            Research,
            Diplomacy,
            Trade,
            Repair,
            Demolish,
            Industry,
            Previous,
            Next,
            Menu,
            Gameplay,
            Audio,
            Video,
            Controls,
            Multiplayer,
            Debug,
        };

        // Writes the lines of the info box from top to bottom.
        class InfoLines;

        // A planet's surface. The reduced picture is always there, the full one only for
        // planets that were on the screen lately, or while there is room.
        struct Landscape
        {
            SDL_Texture*               mFull{ nullptr };
            std::size_t                mFullBytes{ 0 };
            SDL_Texture*               mFullMountains{ nullptr };
            LiquidGrid                 mLiquids;
            SDL_Texture*               mReduced{ nullptr };
            SDL_Texture*               mReducedMountains{ nullptr };
            std::vector<MountainPiece> mMountains;
            Uint64                     mLastUse{ 0 };
            Uint64                     mReadyAt{ 0 };
            bool                       mFadesIn{ false };
            bool                       mNeedsFull{ false }; // Since the last frame.
        };

        // The pictures of a LiquidMotion.
        struct LiquidTextures
        {
            float                     mDrift{ 0.0F };
            float                     mExtent{ 0.0F };
            float                     mSeconds{ 0.0F };
            float                     mStrength{ 0.0F };
            std::vector<SDL_Texture*> mTextures;
        };

        struct InterfaceTextures
        {
            SDL_Texture* mPlanetSelection{ nullptr };
            SDL_Texture* mBuildingSelection{ nullptr };
        };

        // Pictures side by side, with smaller copies in rows below; made by
        // tools/generate_sprites.py.
        struct Sprite
        {
            SDL_Texture* mTexture{ nullptr };
            float        mWidth{ 0.0F }; // Of one picture in full size.
            float        mHeight{ 0.0F };
            PictureMask  mMask; // Only of buildings.
            int          mPictures{ 1 };
        };

        // How the buildings and ships of a species look.
        struct SpeciesSprites
        {
            PlanetType                               mSpecies{ PlanetType::Thea };
            std::unordered_map<BuildingType, Sprite> mBuildings;
            std::unordered_map<BuildingType, Sprite> mRuins;
            std::unordered_map<ShipType, Sprite>     mShips;
        };

        // --- Buildings ---
        // The part of the screen that the building's footprint covers.
        static SDL_FRect buildingArea( const Planet& planet, const PlanetMap& planetMap, const SurfaceBuilding& building,
                                       const Camera& camera );
        // Marks the buildings that the selected ships were sent to destroy.
        void drawAttackTargets( const GameContext& context );
        // Buildings stand on the lower edge of their area and may be taller. Returns the
        // upper edge of the picture on the screen.
        float drawBuilding( const SpeciesSprites& sprites, BuildingType type, const SDL_FRect& area, float tileScreenSize, float opacity,
                            std::optional<std::array<float, 3>> colorMod );
        // The lamps and glowing parts of a building that is at work.
        void drawBuildingLights( const SpeciesSprites& sprites, const BuildingInstance& building, const SDL_FRect& picture, double seconds,
                                 bool isBuildingShip, float opacity );
        void drawBuildings( const GameContext& context );
        void drawConstructionProgress( const Planet& planet, const PlanetMap& planetMap, double progress, const SurfaceBuilding& building,
                                       const Camera& camera, float tileScreenSize, float opacity );
        // Construction sites of others are only marked on the ground.
        void drawForeignConstructions( const GameContext& context, const Planet& planet, const PlanetMap& planetMap );
        void drawPlacementRange( const GameContext& context );
        // Shows which tiles the building would cover.
        void drawPlacementTiles( const GameContext& context );
        void drawRuins( const GameContext& context, const Planet& planet, const PlanetMap& planetMap, float opacity );
        // Rises from ruins and from badly damaged buildings of the planet.
        void drawSmoke( const GameContext& context, const Planet& planet, const PlanetMap& planetMap, float opacity );
        // Where a defence hits, whether it is selected or being placed.
        void drawWeaponRange( const GameContext& context, const Planet& planet, const SurfaceBuilding& building, BuildingType type );
        // The part of the screen that the building's picture covers, given its footprint's.
        static SDL_FRect pictureArea( const SpeciesSprites& sprites, BuildingType type, const SDL_FRect& area, float tileScreenSize );

        // --- Ships ---
        void drawEngineTrail( const Ship& ship, const SDL_FPoint& centre, float size, double seconds );

        // --- Explosions ---
        void drawExplosions( const GameContext& context );
        // A disc that fades out towards its rim.
        void drawGlow( const SDL_FPoint& centre, float radius, const SDL_FColor& color, SDL_BlendMode blendMode );

        // --- Galaxy and planets ---
        void drawFog( const GameContext& context );
        void drawGalaxyAndPlanets( const GameContext& context );
        // Moving light on the liquids of a surface whose picture covers this part of the screen.
        void drawLiquids( const Landscape& landscape, PlanetType type, const SDL_FRect& area, float opacity );
        // Draws the mountains again that stand in front of this building and reach into this part
        // of the screen.
        void drawMountainsBefore( const Planet& planet, const PlanetMap& map, const SurfaceBuilding& building, const Camera& camera,
                                  const SDL_FRect& area, float opacity );
        void drawOnGround( const Planet& planet, const PlanetMap& map, const Camera& camera, const SpecialSite& site, const Sprite& sprite );
        void drawPlanetSurface( const Planet& planet, const PlanetMap& map, const Camera& camera, float opacity );
        void drawTile( const Planet& planet, const PlanetMap& map, const Camera& camera, int tileX, int tileY, const SDL_Color& color );
        void drawBuildingShadow( const SpeciesSprites& sprites, BuildingType type, const SDL_FRect& area, float tileScreenSize,
                                 float opacity );
        void dropLandscapes( const std::unordered_set<std::uint64_t>& kept );
        // 0 until the surface is computed, then it grows to 1.
        float landscapeOpacity( const Planet& planet, const PlanetMap& map ) const;
        void  limitLandscapes();
        // Has the surfaces of all planets of the match computed in the background.
        void prepareLandscapes( const GameContext& context );
        // Whether the full picture is drawn at this size.
        bool         usesFullPicture( const Landscape& landscape, float fullScale ) const;
        SDL_Texture* mountainTexture( const LandscapePicture& picture );
        void         storeLandscape( const LandscapeQueue::Result& result, bool isInView, bool fadesIn );
        SDL_Texture* pictureTexture( const LandscapePicture& picture );
        void         drawStars( const Camera& camera );
        // The line of one route, moved sideways by some pixels so that two routes between the
        // same planets can both be seen. The ship on it is only a picture, not a unit.
        void drawTradeRoute( const GameContext& context, const Planet& seller, const Planet& receiver, bool isRunning, SDL_FColor color,
                             double offset );
        // Lines between the partners of the player's trade routes, and between the homeworlds
        // for research.
        void drawTradeRoutes( const GameContext& context );
        bool loadLiquids();
        bool loadPlanetImages();
        // Copies what the player has explored into the fog texture.
        void updateFog( const ExploredMap& explored );

        // --- Interface: construction ---
        void drawActionHint( const GameContext& context );
        void drawBuildMenu( const GameContext& context );
        void drawDetails( const GameContext& context, const std::string& text );

        // --- Interface: diplomacy ---
        void drawDiplomacyButtons( const GameContext& context );
        // One button of the window or of a message.
        void drawDiplomacyChoice( const GameContext& context, const InterfaceButton& button );
        void drawDiplomacyWindow( const GameContext& context );
        // First contacts, peace offers and news at the left edge.
        void drawNotices( const GameContext& context );
        // How everything of another faction is marked on the map.
        static SDL_Color standingColor( const WorldState& world, std::uint32_t factionId );

        // --- Interface: frame ---
        void drawInterface( const GameContext& context );
        void drawMinimap( const GameContext& context );
        void drawTopBar( const GameContext& context );
        bool loadInterface();
        void unloadInterface();

        // --- Interface: info box ---
        void drawBuildingInfo( const GameContext& context, const Planet& planet, const BuildingInstance& building,
                               const ConstructionOrder* order );
        // Writes the first two names beside their cancel buttons.
        void drawBuildQueue( const GameContext& context, const std::vector<std::string>& names );
        void drawInfoBox( const GameContext& context );
        void drawPlanetInfo( const GameContext& context, const Planet& planet );
        void drawShipInfo( const GameContext& context, const Ship& ship );
        void drawShipsInfo( const GameContext& context );

        // --- Interface: map overlays ---
        void drawBuildingSelection( const GameContext& context );
        void drawPlanetOverviews( const GameContext& context );
        void drawPlanetSelection( const GameContext& context );

        // --- Interface: research ---
        void drawResearchButton( const GameContext& context );
        void drawResearchWindow( const GameContext& context );

        // --- Interface: windows ---
        void drawResultWindow( const GameContext& context );
        void drawWindowFrame( const UiRect& window );

        // --- Interface: shapes ---
        // A box with two cut corners.
        void drawButtonShape( const SDL_FRect& area, SDL_Color fill, SDL_Color line );
        void drawFilledRect( const SDL_FRect& area, SDL_Color color );
        void drawIcon( Icon icon, float x, float y, float size, SDL_Color color );

        // --- Interface: text ---
        void drawOutlinedText( float x, float y, const std::string& text, SDL_Color color );
        // From the upper left corner of the line; see textHeight.
        void drawText( float x, float y, const std::string& text, SDL_Color color, TextSize size = TextSize::Normal );
        // An emphasized button asks for the player's attention.
        void  drawTextButton( const InterfaceButton& button, const std::string& text, bool hovered, SDL_Color color,
                              std::optional<Icon> icon = std::nullopt, bool isEmphasized = false );
        float textWidth( const std::string& text, TextSize size = TextSize::Normal ) const;

        // --- Interface: trade ---
        void drawTradeButtons( const GameContext& context );
        // The texts of a row on the page for selling, and on the page for buying.
        void drawTradeOffer( const GameContext& context, const TradeRow& row, float y );
        void drawTradePurchase( const GameContext& context, const TradeRow& row, float y );
        // The tabs and the number of the page.
        void drawTradePages( const GameContext& context );
        void drawTradeWindow( const GameContext& context );

        // --- Shapes ---
        void drawCircle( float x, float y, float radius );
        void drawLine( const Vec2& a, const Vec2& b );
        // A tinted circle that stays visible on every ground.
        void drawRange( const Vec2& centre, double radius, const SDL_Color& color );

        // --- Options screen ---
        void drawOptionsRow( const OptionsScreenState& state, const OptionsRow& row, const OptionsRowPlace& place );
        // Marks what the game does not have yet.
        void drawSoonTag( float x, float centerY );

        // --- Ships ---
        void drawHitPoints( double hitPoints, double maximum, float x, float y, float width, float opacity, bool isRepaired = false );
        void drawSelectionBox( const GameContext& context );
        void drawShips( const GameContext& context );
        void drawShots( const GameContext& context );

        // --- Sprites ---
        // The special sites of all planets, with a frame around those that match the building
        // about to be placed.
        void drawSpecialSites( const GameContext& context );
        void drawSprite( const Sprite& sprite, int picture, const SDL_FRect& target, double turnDegrees = 0.0 );
        // Draws the picture as large as possible in the middle of a button.
        void drawSpriteIcon( const Sprite& sprite, int picture, const SDL_FRect& button, float brightness );
        bool createSprite( SDL_Surface* surface, int pictures, Sprite& sprite );
        bool loadShipSprite( const std::string& path, Sprite& sprite );
        bool loadSprite( const std::string& path, int pictures, Sprite& sprite );
        // A building and its ruin, which is made from the same picture.
        bool loadBuildingSprite( const std::string& path, Sprite& building, Sprite& ruin );
        bool loadSprites();
        // Lava needs a power source of another colour.
        const Sprite& siteSprite( SiteKind kind, PlanetType type ) const;
        // The look of the faction's species, or of the planet's buildings. Abandoned ones
        // belong to no faction and keep the look of the last owner.
        const SpeciesSprites& spritesOf( const WorldState& world, const Planet& planet ) const;
        const SpeciesSprites& spritesOf( const WorldState& world, std::uint32_t factionId ) const;

        // --- Start screen ---
        void drawCenteredText( float centerX, float y, const std::string& text, SDL_Color color, TextSize size = TextSize::Normal );
        void drawMenuButton( const UiRect& rect, const std::string& text, TextSize size, bool hovered, SDL_Color color );
        void drawMenuTitle( const UiRect& window );
        // The stars, a planet of this type and the empty window.
        void drawMenuWindow( const UiRect& window, PlanetType planetType, int screenWidth, int screenHeight );

        SDL_Texture*                                 mFog{ nullptr }; // One pixel per explored cell.
        Font                                         mFont;
        Sprite                                       mIcons;
        InterfaceTextures                            mInterface;
        std::array<float, 4>                         mPlanetImageAspect{};
        std::array<SDL_Texture*, 4>                  mPlanetImages{};
        std::unordered_map<std::uint64_t, Landscape> mLandscapes; // By the key of the surface.
        LandscapeQueue                               mLandscapeQueue;
        std::array<LiquidTextures, 4>                mLiquidTextures{}; // By PlanetType.
        std::unordered_set<std::uint64_t>            mSurfaceKeys;      // Of the current match.
        Sprite                                       mLavaPowerSource;
        std::array<Sprite, 3>                        mSiteSprites{}; // By SiteKind.
        SDL_Renderer*                                mRenderer{ nullptr };
        float                                        mScale{ 1.0F };
        std::array<SpeciesSprites, 4>                mSpeciesSprites; // By home biome.
    };

} // namespace gm
