#pragma once
#include "GameTypes.h"
#include "Board.h"
#include <array>
#include <vector>

class FleetPlacement {
public:
    static constexpr std::array standardLengths{4, 3, 3, 2, 2, 2, 1, 1, 1, 1};
    static bool hasStandardComposition(const std::vector<ShipPlacement>& fleet);
    static Board generateRandomBoard();
    static Board generateWithLimits(int maxBoards, int attemptsPerBoard);
    static Board loadFromFile(const std::string& filename);
};
