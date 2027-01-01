#pragma once

// library includes
#include <SDL3/SDL.h>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace gm
{

    // Draws text with a TrueType font. Every size gets a texture with its glyphs when it is
    // first used, so that text stays sharp at every scale of the picture.
    class Font
    {
     public:
        // Height of the capital letters.
        float capHeight( float size ) const;
        // The text starts at x and stands on the baseline. The text is UTF-8; characters beyond
        // Latin-1 appear as question marks. Scale is the render scale that is set.
        void  draw( SDL_Renderer* renderer, float x, float baseline, std::string_view text, float size, float scale, SDL_Color color );
        bool  load( const std::string& path );
        void  unload();
        float width( std::string_view text, float size ) const;

     private:
        struct Glyph
        {
            SDL_FRect mSource{}; // In the texture, from 0 to 1.
            SDL_FRect mTarget{}; // In pixels, relative to the position on the baseline.
        };

        struct Atlas
        {
            std::vector<Glyph> mGlyphs;
            SDL_Texture*       mTexture{ nullptr };
        };

        // Null if it could not be created.
        const Atlas* atlas( SDL_Renderer* renderer, int pixelSize );

        std::vector<float>         mAdvances; // For a size of 1.
        std::map<int, Atlas>       mAtlases;  // By size in pixels.
        float                      mCapHeight{ 0.0F };
        std::vector<unsigned char> mFile;
    };

} // namespace gm
