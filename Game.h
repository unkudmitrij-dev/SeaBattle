#pragma once
#include "Player.h"

class Game {
public:
    Game(Player& first, Player& second);
    void start();

    // Один шаг партии: одинаковые правила для окна и консоли.
    ShotResult shoot(Player& attacker, Coordinate target);
    const Player& currentPlayer() const { return firstTurn_ ? first_ : second_; }
    const Player* winner() const { return winner_; }
    void reset(const Board& firstBoard, const Board& secondBoard);

private:
    // Игроки принадлежат вызывающему коду и должны жить дольше Game.
    Player& first_;
    Player& second_;
    bool firstTurn_ = true;
    const Player* winner_ = nullptr;
};
