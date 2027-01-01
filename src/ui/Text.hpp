#pragma once

// library includes
#include <cstddef>
#include <string>
#include <vector>

// project includes
#include "world/Types.hpp"

namespace gm
{

    // How many lines fit into BottomPanel::detailsRect.
    inline constexpr std::size_t kDetailLines = 2;
    // How wide a character of a description is there on average, at most. The font itself
    // belongs to the renderer.
    inline constexpr float kDetailColumnWidth = 7.0F;

    // At most one decimal, and none for whole numbers.
    std::string decimal( double value );
    std::string describeBuilding( const BuildingDefinition& definition );
    std::string describeShip( const ShipDefinition& definition );
    // A whole number, and never 0 while anything is left.
    std::string hitPointText( double hitPoints );
    std::string percent( double value );
    // Splits a text into lines of at most this many characters. Breaks between its parts,
    // or between any words if that would take more than the maximum number of lines.
    std::vector<std::string> wrapText( const std::string& text, std::size_t columns, std::size_t maximumLines );

} // namespace gm
