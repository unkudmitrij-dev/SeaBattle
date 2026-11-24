#pragma once
#include "Board.h"

class Player {
public:
    explicit Player(const Board& board);
    virtual ~Player() = default;
    virtual Coordinate chooseShot() = 0;
    virtual void onShotResult(Coordinate, const ShotResult&) {}
    Board& board();
    const Board& board() const;
private:
    Board board_;
};