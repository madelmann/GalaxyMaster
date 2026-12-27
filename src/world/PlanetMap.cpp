#include "world/PlanetMap.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <type_traits>

namespace gm {
namespace {

template <typename T>
bool readLittleEndian(std::istream& input, T& value) {
    std::array<unsigned char, sizeof(T)> bytes{};
    if (!input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()))) return false;
    using U = std::make_unsigned_t<T>;
    U bits = 0;
    for (std::size_t i = 0; i < bytes.size(); ++i) bits |= static_cast<U>(bytes[i]) << (i * 8);
    value = static_cast<T>(bits);
    return true;
}

} // namespace

bool loadPlanetMap(const std::filesystem::path& path, PlanetMap& map, std::string& error) {
    constexpr int kLegacyMapSize = 48;
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        error = "Could not open planet map: " + path.string();
        return false;
    }

    std::array<PlanetMapTile, kLegacyMapSize * kLegacyMapSize> legacyTiles{};
    for (PlanetMapTile& tile : legacyTiles) {
        std::uint8_t passable = 0;
        std::array<char, 3> padding{};
        if (!readLittleEndian(input, tile.empire) ||
            !readLittleEndian(input, tile.baseImage) ||
            !readLittleEndian(input, tile.extendedImage) ||
            !readLittleEndian(input, passable) ||
            !input.read(padding.data(), static_cast<std::streamsize>(padding.size())) ||
            !readLittleEndian(input, tile.shipIndex) ||
            !readLittleEndian(input, tile.tag)) {
            error = "Planet map is truncated or has an unsupported record layout: " + path.string();
            return false;
        }
        tile.passable = passable != 0;
    }

    if (input.peek() != std::char_traits<char>::eof()) {
        error = "Planet map has unexpected trailing data: " + path.string();
        return false;
    }

    PlanetMap loaded;
    loaded.size = kMaxPlanetMapSize;
    for (int y = 0; y < loaded.size; ++y) {
        const int sourceY = ((2 * y + 1) * kLegacyMapSize) / (2 * loaded.size);
        for (int x = 0; x < loaded.size; ++x) {
            const int sourceX = ((2 * x + 1) * kLegacyMapSize) / (2 * loaded.size);
            loaded.at(x, y) = legacyTiles[static_cast<std::size_t>(sourceY * kLegacyMapSize + sourceX)];
        }
    }
    map = loaded;
    error.clear();
    return true;
}

bool planetMapTileIsWithinPlanet(const Planet& planet, const PlanetMap& map, int tileX, int tileY) {
    if (map.size < 1 || map.size > kMaxPlanetMapSize || planet.radius <= 0.0) return false;
    if (tileX < 0 || tileY < 0 || tileX >= map.size || tileY >= map.size) return false;

    const double tileWorldSize = (planet.radius * 2.0) / static_cast<double>(map.size);
    const double centerX = (static_cast<double>(tileX) + 0.5) * tileWorldSize - planet.radius;
    const double centerY = (static_cast<double>(tileY) + 0.5) * tileWorldSize - planet.radius;
    const double edgeInset = tileWorldSize * 0.70710678118;
    const double allowedCenterRadius = map.size <= 2 ? planet.radius : planet.radius - edgeInset;
    return centerX * centerX + centerY * centerY <= allowedCenterRadius * allowedCenterRadius;
}

bool planetMapCoordinatesAtWorldPosition(const Planet& planet, const PlanetMap& map,
                                         const Vec2& position, int& tileX, int& tileY) {
    if (map.size < 1 || map.size > kMaxPlanetMapSize || planet.radius <= 0.0) return false;
    const double tileWorldSize = (planet.radius * 2.0) / static_cast<double>(map.size);
    const double localX = position.x - (planet.position.x - planet.radius);
    const double localY = position.y - (planet.position.y - planet.radius);
    tileX = static_cast<int>(std::floor(localX / tileWorldSize));
    tileY = static_cast<int>(std::floor(localY / tileWorldSize));
    return tileX >= 0 && tileY >= 0 && tileX < map.size && tileY < map.size;
}

bool planetMapTileAtWorldPosition(const Planet& planet, const PlanetMap& map, const Vec2& position,
                                  int& tileX, int& tileY) {
    return planetMapCoordinatesAtWorldPosition(planet, map, position, tileX, tileY) &&
           planetMapTileIsWithinPlanet(planet, map, tileX, tileY);
}

Vec2 planetMapTileCenter(const Planet& planet, const PlanetMap& map, int tileX, int tileY) {
    if (map.size < 1 || map.size > kMaxPlanetMapSize || tileX < 0 || tileY < 0 ||
        tileX >= map.size || tileY >= map.size) return planet.position;
    const double tileWorldSize = (planet.radius * 2.0) / static_cast<double>(map.size);
    return {planet.position.x + (static_cast<double>(tileX) + 0.5) * tileWorldSize - planet.radius,
            planet.position.y + (static_cast<double>(tileY) + 0.5) * tileWorldSize - planet.radius};
}

} // namespace gm
