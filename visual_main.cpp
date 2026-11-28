#include "GameWindow.h"

#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <stdexcept>

// Сначала ищем картинки рядом с программой.
// Если их нет, используем путь, который CMake записал при сборке.
static std::filesystem::path findAssets() {
    std::filesystem::path assetsDirectory = "assets";

    if (!std::filesystem::is_regular_file(
            assetsDirectory / "ships" / "battleship_4_SE.png")) {
        throw std::runtime_error("Cannot find ship image in assets/ships");
            }

    return assetsDirectory;
}

int main() {
    try {
        // Инициализация генератора — один раз, до создания полей.
        std::srand(static_cast<unsigned int>(std::time(nullptr)));

        std::filesystem::path assets = findAssets();
        GameWindow game(assets);
        game.run();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "SeaBattleVisual: " << error.what() << '\n';
        return 1;
    }
}
