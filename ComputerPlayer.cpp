#include "ComputerPlayer.h"
#include "FleetPlacement.h"

#include <algorithm>
#include <cstdlib>
#include <stdexcept>

ComputerPlayer::ComputerPlayer(const Board& board)
    : Player(board) {
    resetKnowledge();
}

Coordinate ComputerPlayer::chooseShot() {
    auto targets = finishingTargets();
    if (targets.empty()) {
        targets = searchTargets();
    }
    if (targets.empty()) {
        throw std::runtime_error("У компьютера закончились доступные клетки.");
    }

    const Coordinate target = targets[std::rand() % targets.size()];
    forbidden_[target.row][target.col] = true;
    return target;
}

std::vector<Coordinate> ComputerPlayer::finishingTargets() const {
    if (hits_.empty()) {
        return {};
    }

    Coordinate first = hits_.front();
    Coordinate last = first;
    for (const Coordinate hit : hits_) {
        first = {std::min(first.row, hit.row), std::min(first.col, hit.col)};
        last = {std::max(last.row, hit.row), std::max(last.col, hit.col)};
    }

    // После первого попадания проверяем все стороны, затем только концы линии.
    std::vector<Coordinate> targets;
    if (hits_.size() == 1 || first.row != last.row) {
        targets.push_back({first.row - 1, first.col});
        targets.push_back({last.row + 1, last.col});
    }
    if (hits_.size() == 1 || first.col != last.col) {
        targets.push_back({first.row, first.col - 1});
        targets.push_back({last.row, last.col + 1});
    }
    std::vector<Coordinate> available;
    for (Coordinate cell : targets) {
        if (isAvailable(cell)) available.push_back(cell);
    }
    return available;
}

// Если хотя бы одна палуба занята, вся расстановка невозможна.
void ComputerPlayer::scorePlacement(ShotScores& scores, ShipPlacement ship) const {
    for (int i = 0; i < ship.length; ++i) {
        if (!isAvailable(ship.deckAt(i))) return;
    }
    for (int i = 0; i < ship.length; ++i) {
        Coordinate cell = ship.deckAt(i);
        scores[cell.row][cell.col] += remainingShips_[ship.length];
    }
}

ComputerPlayer::ShotScores ComputerPlayer::calculateShotScores() const {
    ShotScores scores{};
    for (int length = 1; length <= 4; ++length) {
        if (remainingShips_[length] == 0) continue;
        for (int row = 0; row < BOARD_SIZE; ++row) {
            for (int col = 0; col < BOARD_SIZE; ++col) {
                scorePlacement(scores, {{row, col}, length, Direction::Horizontal});
                if (length > 1) {
                    scorePlacement(scores, {{row, col}, length, Direction::Vertical});
                }
            }
        }
    }
    return scores;
}

std::vector<Coordinate> ComputerPlayer::searchTargets() const {
    const auto scores = calculateShotScores();
    bool checkerboard = remainingShips_[2] || remainingShips_[3] || remainingShips_[4];
    std::vector<Coordinate> targets;
    // Если клетки шахматной сетки закончились, повторяем поиск по всему полю.
    while (true) {
        int best = -1;
        for (int row = 0; row < BOARD_SIZE; ++row) {
            for (int col = 0; col < BOARD_SIZE; ++col) {
                if (checkerboard && (row + col) % 2 != 0) continue;
                if (forbidden_[row][col]) continue;
                const int score = scores[row][col];
                if (score > best) {
                    best = score;
                    targets.clear();
                }
                if (score == best) targets.push_back({row, col});
            }
        }
        if (!targets.empty() || !checkerboard) return targets;
        checkerboard = false;
    }
}

void ComputerPlayer::onShotResult(Coordinate target, const ShotResult& result) {
    forbidden_[target.row][target.col] = true;
    if (result.outcome == ShotOutcome::Hit) {
        hits_.push_back(target);
    }
    if (result.outcome != ShotOutcome::Sunk) {
        return;
    }

    const auto length = result.sunkCells.size();
    if (length > 0 && length < remainingShips_.size() && remainingShips_[length] > 0) {
        --remainingShips_[length];
    }
    hits_.clear();

    for (const Coordinate deck : result.sunkCells) {
        for (int dr = -1; dr <= 1; ++dr) {
            for (int dc = -1; dc <= 1; ++dc) {
                const Coordinate neighbor{deck.row + dr, deck.col + dc};
                if (neighbor.IsInside()) {
                    forbidden_[neighbor.row][neighbor.col] = true;
                }
            }
        }
    }
}

void ComputerPlayer::reset(const Board& board) {
    Player::reset(board);
    resetKnowledge();
}

void ComputerPlayer::resetKnowledge() {
    forbidden_ = {};
    remainingShips_.fill(0);
    for (const int length : FleetPlacement::standardLengths) {
        ++remainingShips_[length];
    }
    hits_.clear();
}

bool ComputerPlayer::isAvailable(Coordinate cell) const {
    return cell.IsInside() && !forbidden_[cell.row][cell.col];
}
