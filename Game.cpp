#include "Game.h"

#include <iostream>
#include <stdexcept>

Game::Game(Player& first, Player& second)
    : first_(first), second_(second) {}

ShotResult Game::shoot(Player& attacker, Coordinate target) {
    if (winner_ != nullptr) {
        throw std::invalid_argument("Партия завершена. Начните новую игру.");
    }
    if (&attacker != &currentPlayer()) {
        throw std::invalid_argument("Сейчас ход другого игрока.");
    }

    Player& defender = firstTurn_ ? second_ : first_;
    // Board отклоняет неверную или повторную цель до изменения состояния.
    ShotResult result = defender.board().receiveShot(target);
    attacker.onShotResult(target, result);

    if (defender.board().allShipsSunk()) {
        winner_ = &attacker;
    } else if (result.outcome == ShotOutcome::Miss) {
        firstTurn_ = !firstTurn_;
    }
    return result;
}

void Game::reset(const Board& firstBoard, const Board& secondBoard) {
    first_.reset(firstBoard);
    second_.reset(secondBoard);
    firstTurn_ = true;
    winner_ = nullptr;
}

void Game::start() {
    while (winner_ == nullptr) {
        Player& attacker = firstTurn_ ? first_ : second_;
        const int playerNumber = firstTurn_ ? 1 : 2;
        std::cout << "Ход игрока " << playerNumber << '\n';

        Coordinate target{};
        ShotResult result;
        try {
            target = attacker.chooseShot();
            result = shoot(attacker, target);
        } catch (const std::invalid_argument& error) {
            std::cout << error.what() << '\n';
            continue;
        } catch (const std::out_of_range& error) {
            std::cout << error.what() << '\n';
            continue;
        }

        const char letter = static_cast<char>('A' + target.col);
        std::cout << "Выстрел: " << letter << target.row + 1 << '\n';
        if (result.outcome == ShotOutcome::Miss) {
            std::cout << "Промах. Ход переходит сопернику.\n";
        } else if (result.outcome == ShotOutcome::Hit) {
            std::cout << "Ранен. Стреляй ещё раз.\n";
        } else {
            std::cout << "Потоплен.\n";
            if (winner_) std::cout << "Победил игрок " << playerNumber << "!\n";
            else std::cout << "Стреляй ещё раз.\n";
        }
    }
}
