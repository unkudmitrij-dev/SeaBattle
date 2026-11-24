#include "HumanPlayer.h"
#include <iostream>
#include <string>
#include <stdexcept>

HumanPlayer::HumanPlayer(const Board &board) : Player(board) {};
Coordinate HumanPlayer::chooseShot() {
    while (true) {
        std::cout << "Клетка для выстрела: ";
        std::string text;

        if (!std::getline(std::cin, text)) {
            throw std::runtime_error("Ввод завершён.");
        }

        try {
            return parseCoordinate(text);
        } catch (const std::invalid_argument& error) {
            std::cout << error.what() << '\n';
        }
    }
}
