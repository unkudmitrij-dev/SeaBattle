#include "Board.h"
#include <stdexcept>

bool Board::fitsOnBoard(Coordinate start, int length, Direction direction) const {
    if (!start.IsInside() || length < 1 || length > 4) {
        return false;
    }
    return ShipPlacement{start, length, direction}.deckAt(length - 1).IsInside();
}

CellState Board::cellAt(Coordinate cell) const {
    if (!cell.IsInside()) {
        throw std::out_of_range("Клетка находится за пределами поля.");
    }
    return grid_[cell.row][cell.col];
}

bool Board::canPlaceShip(Coordinate start, int length, Direction direction) const {
    if (!fitsOnBoard(start, length, direction) || shotsStarted_) {
        return false;
    }
    const ShipPlacement ship{start, length, direction};
    for (int i = 0; i < length; ++i) {
        const Coordinate deck = ship.deckAt(i);
        // Проверяем саму палубу и восемь соседей, включая диагонали.
        for (int row = deck.row - 1; row <= deck.row + 1; ++row) {
            for (int col = deck.col - 1; col <= deck.col + 1; ++col) {
                Coordinate cell{row, col};
                if (cell.IsInside() && cellAt(cell) == CellState::Ship) return false;
            }
        }
    }
    return true;
}

bool Board::placeShip(Coordinate start, int length, Direction direction) {
    if (!canPlaceShip(start, length, direction)) {
        return false;
    }
    std::vector<Coordinate> cells;
    const ShipPlacement ship{start, length, direction};
    for (int i = 0; i < length; ++i) {
        cells.push_back(ship.deckAt(i));
    }
    ships_.emplace_back(cells);
    for (const Coordinate cell : cells) {
        grid_[cell.row][cell.col] = CellState::Ship;
    }
    return true;
}

bool Board::removeLastShip() {
    if (ships_.empty() || shotsStarted_) {
        return false;
    }
    for (const Coordinate cell : ships_.back().cells()) {
        grid_[cell.row][cell.col] = CellState::Empty;
    }
    ships_.pop_back();
    return true;
}

ShotResult Board::receiveShot(Coordinate target) {
    const CellState state = cellAt(target);
    if (wasShot(state)) {
        throw std::invalid_argument("В эту клетку уже стреляли.");
    }
    shotsStarted_ = true;
    if (state == CellState::Empty) {
        grid_[target.row][target.col] = CellState::Miss;
        return {ShotOutcome::Miss, {}};
    }
    for (Ship& ship : ships_) {
        if (!ship.hit(target)) {
            continue;
        }
        if (!ship.isSunk()) {
            grid_[target.row][target.col] = CellState::Hit;
            return {ShotOutcome::Hit, {}};
        }
        const auto& decks = ship.cells();
        for (const Coordinate cell : decks) {
            grid_[cell.row][cell.col] = CellState::Sunk;
        }
        return {ShotOutcome::Sunk, decks};
    }
    throw std::logic_error("В клетке отмечена палуба, но корабль не найден.");
}

bool Board::allShipsSunk() const {
    if (ships_.empty()) {
        return false;
    }
    for (const Ship& ship : ships_) {
        if (!ship.isSunk()) {
            return false;
        }
    }
    return true;
}
