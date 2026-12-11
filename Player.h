#pragma once
#include "Board.h"

class Player {
public:
    explicit Player(const Board& board);
    virtual ~Player() = default;
    virtual Coordinate chooseShot() = 0;
    virtual void onShotResult(Coordinate, const ShotResult&) {}
    virtual void reset(const Board& board);
    Board& board() { return board_; }
    const Board& board() const { return board_; }
private:
    Board board_;
};
