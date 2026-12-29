#include <cstdio>
#include <exception>

#include "core/Game.h"

int main() {
    try {
        Game game;
        game.run();
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Error: %s\n", error.what());
        return 1;
    }
}
