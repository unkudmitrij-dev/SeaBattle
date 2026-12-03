#include "FleetPlacement.h"
#include <algorithm>
#include <vector>
#include <cstdlib>
#include <fstream>
#include <sstream>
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

Board FleetPlacement::loadFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file) {
        throw std::runtime_error("Не удалось открыть " + filename);
    }

    std::vector<ShipPlacement> fleet;
    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line)) {
        ++lineNumber;
        std::istringstream record(line);
        std::string cell, direction, extra;
        int length;
        if (!(record >> cell >> direction >> length) || (record >> extra)) {
            throw std::invalid_argument("Строка " + std::to_string(lineNumber)
                + " должна быть в формате A1 H 4.");
        }
        if (direction != "H" && direction != "V") {
            throw std::invalid_argument("Строка " + std::to_string(lineNumber)
                + " должна содержать направление H или V.");
        }
        fleet.push_back({parseCoordinate(cell), length,
            direction == "H" ? Direction::Horizontal : Direction::Vertical});
    }
    if (file.bad() || !file.eof()) {
        throw std::runtime_error("Не удалось прочитать " + filename);
    }

    // Backspace и ручная расстановка используют порядок от длинных к коротким.
    std::stable_sort(fleet.begin(), fleet.end(),
        [](const ShipPlacement& first, const ShipPlacement& second) {
            return first.length > second.length;
        });

    Board board;
    for (const ShipPlacement& ship : fleet) {
        if (!board.placeShip(ship.start, ship.length, ship.direction)) {
            throw std::invalid_argument("Проверьте длину, границы, пересечения и касания кораблей.");
        }
    }
    if (!hasStandartComposition(fleet)) {
        throw std::invalid_argument("Нужен флот из 1 × 4, 2 × 3, 3 × 2 и 4 × 1 палуб.");
    }
    return board;
}
