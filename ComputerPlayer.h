#pragma once
#include "Player.h"

#include <array>
#include <vector>

class ComputerPlayer : public Player {
public:
    explicit ComputerPlayer(const Board& board);

    Coordinate chooseShot() override;
    void reset(const Board& board) override;
    void onShotResult(Coordinate target, const ShotResult& result) override;

private:
    using ShotScores = std::array<std::array<int, BOARD_SIZE>, BOARD_SIZE>;

    bool forbidden_[BOARD_SIZE][BOARD_SIZE]{};
    std::array<int, 5> remainingShips_{};
    std::vector<Coordinate> hits_;

    bool isAvailable(Coordinate cell) const;
    bool canFitShip(Coordinate start, int length, Coordinate step) const;
    std::vector<Coordinate> finishingTargets() const;
    ShotScores calculateShotScores() const;
    std::vector<Coordinate> searchTargets() const;
    void resetKnowledge();
};
