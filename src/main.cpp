#include "core/Game.hpp"

#include <fstream>
#include <string>
#include <string_view>

namespace {

std::string_view trim(std::string_view value) {
    constexpr std::string_view whitespace = " \t\r\n";
    const std::size_t first = value.find_first_not_of(whitespace);
    if (first == std::string_view::npos) return {};
    const std::size_t last = value.find_last_not_of(whitespace);
    return value.substr(first, last - first + 1);
}

gm::ZoomMode loadZoomMode() {
    std::ifstream config("data/config.ini");
    std::string line;
    while (std::getline(config, line)) {
        const std::string_view view(line);
        const std::size_t separator = view.find('=');
        if (separator == std::string_view::npos) continue;
        if (trim(view.substr(0, separator)) != "zoom_mode") continue;
        return trim(view.substr(separator + 1)) == "stepped"
                   ? gm::ZoomMode::Stepped
                   : gm::ZoomMode::Continuous;
    }
    return gm::ZoomMode::Continuous;
}

} // namespace

int main() {
    gm::Game game;
    if (!game.initialize(loadZoomMode())) {
        game.shutdown();
        return 1;
    }
    const int result = game.run();
    game.shutdown();
    return result;
}
