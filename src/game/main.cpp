#include "game/Game.h"
#include <iostream>

int main() {
    Game game;

    if (!game.init(800, 600, "Side Scroller - Minigame Adventure")) {
        std::cerr << "Failed to initialize game!" << std::endl;
        return -1;
    }

    game.run();
    game.cleanup();

    return 0;
}
