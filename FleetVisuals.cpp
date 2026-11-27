#include "FleetVisuals.h"
#include <stdexcept>

Coordinate ShipVisual::lastCell() const {
    Coordinate last = start;
    if (direction == Direction::Horizontal) {
        last.col += length - 1;
    } else {
        last.row += length - 1;
    }
    return last;
}

// static у свободной функции: она используется только в этом .cpp.
static ShipVisualType chooseAppearance(int length, bool& submarineAssigned) {
    switch (length) {
        case 1:
            return ShipVisualType::Patrol;
        case 2:
            return ShipVisualType::Destroyer;
        case 3:
            if (!submarineAssigned) {
                submarineAssigned = true;
                return ShipVisualType::Submarine;
            }
            return ShipVisualType::Cruiser;
        case 4:
            return ShipVisualType::Battleship;
        default:
            throw std::logic_error("Unsupported ship length");
    }
}

// Нужно ли рисовать first перед second?
// Сначала проверяем, пересекаются ли их проекции по горизонтали экрана.
static bool isBehind(const ShipVisual& first, const ShipVisual& second) {
    Coordinate firstEnd = first.lastCell();
    Coordinate secondEnd = second.lastCell();

    int firstLeft = first.start.col - firstEnd.row - 1;
    int firstRight = firstEnd.col + 1 - first.start.row;
    int secondLeft = second.start.col - secondEnd.row - 1;
    int secondRight = secondEnd.col + 1 - second.start.row;

    if (firstRight <= secondLeft || secondRight <= firstLeft) {
        return false;
    }

    bool firstAbove = firstEnd.row < second.start.row;
    bool firstToLeft = firstEnd.col < second.start.col;
    return firstAbove || firstToLeft;
}

// Меньшая сумма координат означает, что центр ближе к верху экрана.
static int depth(const ShipVisual& ship) {
    Coordinate end = ship.lastCell();
    return ship.start.row + ship.start.col + end.row + end.col;
}

static std::vector<ShipVisual> arrangeDrawingOrder(const std::vector<ShipVisual>& ships) {
    int count = static_cast<int>(ships.size());
    std::vector<int> shipsBefore(count, 0);
    std::vector<bool> alreadyAdded(count, false);

    // Для каждого корабля считаем, сколько кораблей надо нарисовать раньше.
    for (int first = 0; first < count; ++first) {
        for (int second = 0; second < count; ++second) {
            if (first != second && isBehind(ships[first], ships[second])) {
                ++shipsBefore[second];
            }
        }
    }

    std::vector<ShipVisual> orderedShips;
    for (int step = 0; step < count; ++step) {
        int nextShip = -1;
        for (int index = 0; index < count; ++index) {
            if (alreadyAdded[index] || shipsBefore[index] != 0) {
                continue;
            }
            if (nextShip == -1 || depth(ships[index]) < depth(ships[nextShip])) {
                nextShip = index;
            }
        }

        // Если требования к порядку противоречат друг другу,
        // выбираем самый дальний из оставшихся: ни один корабль не пропадёт.
        if (nextShip == -1) {
            for (int index = 0; index < count; ++index) {
                if (alreadyAdded[index]) {
                    continue;
                }
                if (nextShip == -1 || depth(ships[index]) < depth(ships[nextShip])) {
                    nextShip = index;
                }
            }
        }

        orderedShips.push_back(ships[nextShip]);
        alreadyAdded[nextShip] = true;

        for (int index = 0; index < count; ++index) {
            if (!alreadyAdded[index] && isBehind(ships[nextShip], ships[index])) {
                --shipsBefore[index];
            }
        }
    }
    return orderedShips;
}

std::vector<ShipVisual> makeFleetVisuals(const Board& board) {
    std::vector<ShipVisual> visuals;
    bool submarineAssigned = false;

    // Для каждого игрового корабля создаём описание его изображения.
    for (const Ship& ship : board.ships()) {
        const std::vector<Coordinate>& cells = ship.cells();
        if (cells.empty()) {
            continue;
        }

        ShipVisual visual;
        visual.start = cells.front();
        visual.length = ship.length();
        visual.type = chooseAppearance(ship.length(), submarineAssigned);

        // У однопалубного корабля начало и конец совпадают: используем SE.
        if (cells.front().row == cells.back().row) {
            visual.direction = Direction::Horizontal;
        } else {
            visual.direction = Direction::Vertical;
        }
        visuals.push_back(visual);
    }

    // Назначаем подлодку до сортировки, чтобы её тип не менялся от порядка рисования.
    return arrangeDrawingOrder(visuals);
}
