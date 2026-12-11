#include "Ship.h"
#include <algorithm>

Ship::Ship(const std::vector<Coordinate> &cells) : cells_(cells), hits_(cells.size(), false) {}

bool Ship::contains(Coordinate cell) const {
    return std::find(cells_.begin(), cells_.end(), cell) != cells_.end();
}

bool Ship::hit(Coordinate cell) {
    for (int i = 0; i < length(); ++i) {
        if (cells_[i] == cell) {
            if (hits_[i]) {
                return false;
            }
            hits_[i] = true;
            return true;
        }
    }
    return false;
}

bool Ship::isSunk() const {
    return !cells_.empty() && std::find(hits_.begin(), hits_.end(), false) == hits_.end();
}
