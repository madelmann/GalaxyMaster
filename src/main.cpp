#include "core/Game.hpp"

int main() {
    gm::Game game;
    if (!game.initialize()) {
        game.shutdown();
        return 1;
    }
    const int result = game.run();
    game.shutdown();
    return result;
}
