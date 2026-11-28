#pragma once
#include "Player.h"

class ComputerPlayer : public Player {
public:
    explicit ComputerPlayer(const Board& board);

    Coordinate chooseShot() override;
    void reset(const Board& board) override;
    void onShotResult(Coordinate target,
                      const ShotResult& result) override;

private:
    //память о клетках поля соперника
    bool forbidden_[BOARD_SIZE][BOARD_SIZE]{};
};