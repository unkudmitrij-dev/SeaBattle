#include "FleetPlacement.h"
#include <algorithm>
#include <vector>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>

bool FleetPlacement::hasStandardComposition(const std::vector<ShipPlacement>& fleet) {
    if (fleet.size() != standardLengths.size()) return false;

    // Порядок кораблей не важен. Для каждой длины сверяем количество.
    int counts[5]{};
    for (const auto& ship : fleet) {
        if (ship.length < 1 || ship.length > 4) return false;
        ++counts[ship.length];
    }
    for (int length : standardLengths) {
        --counts[length];
        if (counts[length] < 0) return false;
    }
    return true;
}

Board FleetPlacement::generateRandomBoard() {
    return generateWithLimits(20, 1000);
}

Board FleetPlacement::generateWithLimits(int maxBoards, int attemptsPerBoard) {
    // Если очередной корабль уже не помещается, начинаем с пустого поля.
    for (int restart = 0; restart < maxBoards; ++restart) {
        Board board;
        std::size_t next = 0;
        for (int attempt = 0; attempt < attemptsPerBoard; ++attempt) {
            Coordinate start{std::rand() % BOARD_SIZE, std::rand() % BOARD_SIZE};
            Direction direction = std::rand() % 2 == 1
                ? Direction::Vertical : Direction::Horizontal;
            if (board.placeShip(start, standardLengths[next], direction)) {
                ++next;
                if (next == standardLengths.size()) return board;
            }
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
    if (!hasStandardComposition(fleet)) {
        throw std::invalid_argument("Нужен флот из 1 × 4, 2 × 3, 3 × 2 и 4 × 1 палуб.");
    }
    return board;
}
