#pragma once
#include "Player.h"

class Game {
public:
    Game(Player& first, Player& second);
    void start();
private:
    Player& first_;
    Player& second_;
};