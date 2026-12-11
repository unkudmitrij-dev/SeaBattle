#pragma once
#include "GameTypes.h"
#include <vector>

class Ship {
public:
    explicit Ship(const std::vector<Coordinate>& coordinates);
    int length() const { return static_cast<int>(cells_.size()); }
    // Принадлежит ли клетка кораблю?
    bool contains(Coordinate cell) const;
    bool hit(Coordinate cell);
    bool isSunk() const;
    const std::vector<Coordinate>& cells() const { return cells_; }
private:
    std::vector<Coordinate> cells_;
    std::vector<bool> hits_;
};
