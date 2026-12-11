#include "FleetVisuals.h"
#include <stdexcept>

Coordinate ShipVisual::lastCell() const {
    return placement.deckAt(placement.length - 1);
}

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

    const Coordinate firstStart = first.placement.start;
    const Coordinate secondStart = second.placement.start;
    int firstLeft = firstStart.col - firstEnd.row - 1;
    int firstRight = firstEnd.col + 1 - firstStart.row;
    int secondLeft = secondStart.col - secondEnd.row - 1;
    int secondRight = secondEnd.col + 1 - secondStart.row;

    if (firstRight <= secondLeft || secondRight <= firstLeft) {
        return false;
    }

    bool firstAbove = firstEnd.row < secondStart.row;
    bool firstToLeft = firstEnd.col < secondStart.col;
    return firstAbove || firstToLeft;
}

// Меньшая сумма координат означает, что центр ближе к верху экрана.
static int depth(const ShipVisual& ship) {
    Coordinate end = ship.lastCell();
    return ship.placement.start.row + ship.placement.start.col + end.row + end.col;
}

static std::vector<ShipVisual> arrangeDrawingOrder(const std::vector<ShipVisual>& ships) {
    // Для десяти кораблей можно на каждом шаге заново проверить перекрытия.
    auto remaining = ships;
    std::vector<ShipVisual> orderedShips;
    while (!remaining.empty()) {
        int next = 0;
        bool bestBlocked = true;
        for (int i = 0; i < static_cast<int>(remaining.size()); ++i) {
            bool blocked = false;
            for (const auto& other : remaining) {
                if (isBehind(other, remaining[i])) {
                    blocked = true;
                    break;
                }
            }
            // Сначала берём свободный корабль, при равенстве — дальний.
            if ((!blocked && bestBlocked) ||
                (blocked == bestBlocked && depth(remaining[i]) < depth(remaining[next]))) {
                next = i;
                bestBlocked = blocked;
            }
        }
        orderedShips.push_back(remaining[next]);
        remaining.erase(remaining.begin() + next);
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

        // У однопалубного корабля начало и конец совпадают: используем SE.
        const Direction direction = cells.front().row == cells.back().row
            ? Direction::Horizontal : Direction::Vertical;
        const ShipPlacement placement{cells.front(), ship.length(), direction};
        visuals.push_back({placement, chooseAppearance(placement.length, submarineAssigned)});
    }

    // Назначаем подлодку до сортировки, чтобы её тип не менялся от порядка рисования.
    return arrangeDrawingOrder(visuals);
}
