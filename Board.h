#pragma once
#include "Ship.h"
#include "GameTypes.h"

#include <vector>

class Board {
public:
    bool fitsOnBoard(Coordinate start, int length, Direction direction) const;
    CellState cellAt(Coordinate cell) const;
    bool canPlaceShip(Coordinate start, int length, Direction direction) const;
    bool placeShip(Coordinate start, int length, Direction direction);
    bool removeLastShip();
    ShotResult receiveShot(Coordinate target);
    bool allShipsSunk() const;
    // Представление читает флот, но не меняет его в обход Board.
    const std::vector<Ship>& ships() const;
private:
    CellState grid_[BOARD_SIZE][BOARD_SIZE]{};
    std::vector<Ship> ships_;
    bool hasShots() const;
    static Coordinate deckAt(Coordinate start, int offset, Direction direction);
};
