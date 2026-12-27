#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

namespace gm {

inline constexpr int kPlanetMapSize = 48;
inline constexpr int kPlanetTilePixels = 64;

struct PlanetMapTile {
    std::int32_t empire{0};
    std::uint16_t baseImage{0};
    std::uint16_t extendedImage{0};
    bool passable{true};
    std::int32_t shipIndex{-1};
    std::int32_t tag{-1};
};

struct PlanetMap {
    std::array<PlanetMapTile, kPlanetMapSize * kPlanetMapSize> tiles{};

    const PlanetMapTile& at(int x, int y) const { return tiles[static_cast<std::size_t>(y * kPlanetMapSize + x)]; }
};

bool loadPlanetMap(const std::filesystem::path& path, PlanetMap& map, std::string& error);

} // namespace gm
