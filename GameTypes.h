#pragma once
#include <string>
#include <vector>

constexpr int BOARD_SIZE = 10;

struct Coordinate {
    int row;
    int col;
    bool operator==(const Coordinate&) const = default;
    bool IsInside() const {
        return row >= 0 && row < BOARD_SIZE
            && col >= 0 && col < BOARD_SIZE;
    }
};

enum class Direction { Horizontal, Vertical };
enum class CellState { Empty, Ship, Miss, Hit, Sunk };
enum class ShotOutcome { Miss, Hit, Sunk };

inline bool wasShot(CellState state) {
    return state == CellState::Miss || state == CellState::Hit || state == CellState::Sunk;
}

struct ShotResult {
    ShotOutcome outcome;
    std::vector<Coordinate> sunkCells;
};

struct ShipPlacement {
    Coordinate start;
    int length;
    Direction direction;

    // Номер палубы отсчитывается от нуля.
    Coordinate deckAt(int index) const {
        if (direction == Direction::Horizontal) return {start.row, start.col + index};
        return {start.row + index, start.col};
    }
};

Coordinate parseCoordinate(const std::string& text);
