#include "ComputerPlayer.h"

#include <cstdlib>
#include <stdexcept>
#include <vector>

ComputerPlayer::ComputerPlayer(const Board& board)
    : Player(board) {}

Coordinate ComputerPlayer::chooseShot() {
    //список координат, куда разрешено стрелять
    std::vector<Coordinate> available;

    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            if (!forbidden_[row][col]) {
                available.push_back({row, col});
            }
        }
    }

    if (available.empty()) {
        throw std::runtime_error(
            "У компьютера закончились доступные клетки."
        );
    }

    const int index =
        std::rand() % static_cast<int>(available.size());

    const Coordinate target = available[index];

    forbidden_[target.row][target.col] = true;
    return target;
}
//исключает окружение потопленного корабля
void ComputerPlayer::onShotResult(
    Coordinate target,
    const ShotResult& result
) {
    forbidden_[target.row][target.col] = true;

    if (result.outcome != ShotOutcome::Sunk) {
        return;
    }

    for (const Coordinate deck : result.sunkCells) {
        for (int dr = -1; dr <= 1; ++dr) {
            for (int dc = -1; dc <= 1; ++dc) {
                const Coordinate neighbor{
                    deck.row + dr,
                    deck.col + dc
                };

                if (neighbor.IsInside()) {
                    forbidden_[neighbor.row][neighbor.col] = true;
                }
            }
        }
    }
}

void ComputerPlayer::reset(const Board& board) {
    Player::reset(board);
    // Новый флот соперника не связан со знаниями из предыдущей партии.
    for (auto& row : forbidden_) {
        for (bool& cell : row) {
            cell = false;
        }
    }
}
