#pragma once
#include "Player.h"

class HumanPlayer : public Player {
public:
    explicit HumanPlayer(const Board& board);
    Coordinate chooseShot() override;
};