#include "GameWindow.h"

#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <stdexcept>

int main() {
    try {
        // Инициализация генератора — один раз, до создания полей.
        std::srand(std::time(nullptr));

        if (!std::filesystem::is_regular_file("assets/ships/battleship_4_SE.png")) {
            throw std::runtime_error("Cannot find ship image in assets/ships");
        }
        GameWindow game("assets");
        game.run();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "SeaBattleVisual: " << error.what() << '\n';
        return 1;
    }
}
