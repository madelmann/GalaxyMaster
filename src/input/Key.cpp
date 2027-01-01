// library includes
#include <algorithm>
#include <array>

// project includes
#include "input/Key.hpp"

namespace gm
{
    namespace
    {

        constexpr std::array<std::string_view, kNeutralKeyCount> kNames{
            "",      "Escape", "0",     "1",         "2",     "3",      "4",     "5",   "6",       "7",         "8",      "9",
            "A",     "B",      "C",     "D",         "E",     "F",      "G",     "H",   "I",       "J",         "K",      "L",
            "M",     "N",      "O",     "P",         "Q",     "R",      "S",     "T",   "U",       "V",         "W",      "X",
            "Y",     "Z",      "F1",    "F2",        "F3",    "F4",     "F5",    "F6",  "F7",      "F8",        "F9",     "F10",
            "F11",   "F12",    "Left",  "Right",     "Up",    "Down",   "Home",  "End", "Page up", "Page down", "Insert", "Delete",
            "Space", "Tab",    "Enter", "Backspace", "Comma", "Period", "Minus",
        };

    } // namespace

    NeutralKey keyFromName( std::string_view name )
    {
        const auto it = std::find( kNames.begin(), kNames.end(), name );
        return it == kNames.end() ? NeutralKey::None : static_cast<NeutralKey>( it - kNames.begin() );
    }

    std::string_view keyName( NeutralKey key )
    {
        return kNames[ static_cast<std::size_t>( key ) ];
    }

} // namespace gm
