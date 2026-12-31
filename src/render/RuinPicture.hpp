#pragma once

// library includes
#include <cstddef>
#include <cstdint>
#include <span>

namespace gm
{

    // Turns the picture of a building into that of its burnt-out ruin. The pixels are
    // red, green, blue and opacity in one byte each, row by row. The first rows hold the
    // picture in this size, those below smaller copies, each half as large as the one before.
    void ruinPicture( std::span<std::uint8_t> pixels, std::size_t pitch, int width, int height, int levels );

} // namespace gm
