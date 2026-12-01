#include "FleetPlacement.h"
#include <vector>
#include <cstdlib>
#include <stdexcept>

bool FleetPlacement::hasStandartComposition(const std::vector<ShipPlacement>& fleet) {
    int oneDeckCount = 0;
    int twoDeckCount = 0;
    int threeDeckCount = 0;
    int fourDeckCount = 0;

    for (const ShipPlacement& placement : fleet) {
        switch (placement.length) {
            case 1:
                ++oneDeckCount;
                break;
            case 2:
                ++twoDeckCount;
                break;
            case 3:
                ++threeDeckCount;
                break;
            case 4:
                ++fourDeckCount;
                break;
            default:
                return false;
        }
    }
    return oneDeckCount == 4
        && twoDeckCount == 3
        && threeDeckCount == 2
        && fourDeckCount == 1;
}

Board FleetPlacement::generateRandomBoard() {
    for (int restart = 0; restart < 20; ++restart) {
        Board board;
        std::size_t shipIndex = 0;

        for (int attempt = 0;
             attempt < 1000 && shipIndex < standardLengths.size();
             ++attempt) {

            const Coordinate start{
                std::rand() % BOARD_SIZE,
                std::rand() % BOARD_SIZE
            };

            Direction direction = Direction::Horizontal;

            if (std::rand() % 2 == 1) {
                direction = Direction::Vertical;
            }

            if (board.placeShip(start, standardLengths[shipIndex], direction)) {
                ++shipIndex;
            }
             }

        if (shipIndex == standardLengths.size()) {
            return board;
        }
    }

    throw std::runtime_error("Не удалось расставить флот.");
}
