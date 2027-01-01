#pragma once

// library includes
#include <cstdint>
#include <span>
#include <vector>

namespace gm
{

    // Which pixels of a picture can be seen, to find out what a click hits.
    class PictureMask
    {
     public:
        PictureMask() = default;
        // Of the upper left part of an RGBA picture with this many bytes per row.
        PictureMask( std::span<const std::uint8_t> pixels, std::size_t pitch, int width, int height );

        // The position is a share of the picture's width and height.
        bool isVisibleAt( double x, double y ) const;

     private:
        int               mHeight{ 0 };
        std::vector<bool> mVisible;
        int               mWidth{ 0 };
    };

} // namespace gm
