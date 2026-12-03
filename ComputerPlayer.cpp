#include "ComputerPlayer.h"
#include "FleetPlacement.h"

#include <algorithm>
#include <cstdlib>
#include <stdexcept>

namespace {
Coordinate deckAt(Coordinate start, Coordinate step, int offset = 1) {
    return {start.row + offset * step.row, start.col + offset * step.col};
}
}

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

    constexpr Coordinate steps[] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    const bool multipleHits = hits_.size() > 1;
    const bool sameRow = first.row == last.row;
    const bool sameColumn = first.col == last.col;
    std::vector<Coordinate> targets;
    for (const Coordinate step : steps) {
        const bool leavesHitRow = sameRow && step.row != 0;
        const bool leavesHitColumn = sameColumn && step.col != 0;
        if (multipleHits && (leavesHitRow || leavesHitColumn)) {
            continue;
        }

        const bool towardFirstHit = step.row < 0 || step.col < 0;
        const Coordinate end = towardFirstHit ? first : last;
        const Coordinate target = deckAt(end, step);
        if (isAvailable(target)) {
            targets.push_back(target);
        }
    }
    return targets;
}

ComputerPlayer::ShotScores ComputerPlayer::calculateShotScores() const {
    ShotScores scores{};
    constexpr Coordinate steps[] = {{0, 1}, {1, 0}};
    for (int length = 1; length < static_cast<int>(remainingShips_.size()); ++length) {
        const int count = remainingShips_[length];
        if (count == 0) {
            continue;
        }
        for (const Coordinate step : steps) {
            for (int row = 0; row < BOARD_SIZE; ++row) {
                for (int col = 0; col < BOARD_SIZE; ++col) {
                    if (!canFitShip({row, col}, length, step)) {
                        continue;
                    }
                    for (int deck = 0; deck < length; ++deck) {
                        const Coordinate cell = deckAt({row, col}, step, deck);
                        scores[cell.row][cell.col] += count;
                    }
                }
            }
            if (length == 1) {
                break;
            }
        }
    }
    return scores;
}

std::vector<Coordinate> ComputerPlayer::searchTargets() const {
    const auto scores = calculateShotScores();
    const bool useCheckerboard = std::any_of(remainingShips_.begin() + 2, remainingShips_.end(),
        [](int count) { return count > 0; });
    std::vector<Coordinate> targets;
    // Если клетки шахматной сетки исчерпаны, проверяем оставшуюся половину поля.
    for (const bool checkerboard : {useCheckerboard, false}) {
        int best = -1;
        for (int row = 0; row < BOARD_SIZE; ++row) {
            for (int col = 0; col < BOARD_SIZE; ++col) {
                const int score = scores[row][col];
                if (!isAvailable({row, col}) || (checkerboard && (row + col) % 2 != 0) ||
                    score < best) {
                    continue;
                }
                if (score > best) {
                    best = score;
                    targets.clear();
                }
                targets.push_back({row, col});
            }
        }
        if (!targets.empty()) {
            break;
        }
    }
    return targets;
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
    for (auto& row : forbidden_) {
        for (bool& cell : row) {
            cell = false;
        }
    }
    remainingShips_.fill(0);
    for (const int length : FleetPlacement::standardLengths) {
        ++remainingShips_[length];
    }
    hits_.clear();
}

bool ComputerPlayer::isAvailable(Coordinate cell) const {
    return cell.IsInside() && !forbidden_[cell.row][cell.col];
}

bool ComputerPlayer::canFitShip(Coordinate start, int length, Coordinate step) const {
    for (int deck = 0; deck < length; ++deck) {
        if (!isAvailable(deckAt(start, step, deck))) {
            return false;
        }
    }
    return true;
}
