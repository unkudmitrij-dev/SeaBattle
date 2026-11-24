#include "Game.h"

#include <iostream>
#include <stdexcept>

Game::Game(Player& first, Player& second)
    : first_(first), second_(second) {}

void Game::start() {
    bool firstTurn = true;

    while (true) {
        Player& attacker = firstTurn ? first_ : second_;
        Player& defender = firstTurn ? second_ : first_;
        const int playerNumber = firstTurn ? 1 : 2;
        std::cout << "Ход игрока " << playerNumber << '\n';

        Coordinate target{};
        ShotResult result;
        try {
            target = attacker.chooseShot();
            result = defender.board().recieveShot(target);
        } catch (const std::invalid_argument& error) {
            std::cout << error.what() << '\n';
            continue;
        } catch (const std::out_of_range& error) {
            std::cout << error.what() << '\n';
            continue;
        }

        attacker.onShotResult(target, result);
        const char letter = static_cast<char>('A' + target.col);
        std::cout << "Выстрел: " << letter << target.row + 1 << '\n';

        switch (result.outcome) {
            case ShotOutcome::Miss:
                std::cout << "Промах. Ход переходит сопернику.\n";
                firstTurn = !firstTurn;
                break;
            case ShotOutcome::Hit:
                std::cout << "Ранен. Стреляй ещё раз.\n";
                break;
            case ShotOutcome::Sunk:
                std::cout << "Потоплен.\n";
                if (defender.board().allShipsSunk()) {
                    std::cout << "Победил игрок " << playerNumber << "!\n";
                    return;
                }
                std::cout << "Стреляй ещё раз.\n";
                break;
        }
    }
}
