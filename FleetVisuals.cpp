#include "FleetVisuals.h"
#include <stdexcept>
#include <utility>

Coordinate ShipVisual::lastCell() const {
    Coordinate last = placement.start;
    if (placement.direction == Direction::Horizontal) {
        last.col += placement.length - 1;
    } else {
        last.row += placement.length - 1;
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
        std::pair<bool, int> bestRank{};
        for (int index = 0; index < count; ++index) {
            if (alreadyAdded[index]) {
                continue;
            }
            const bool hasPredecessors = shipsBefore[index] != 0;
            // Сравниваем сначала наличие предшественников (false раньше true), затем глубину.
            const auto rank = std::pair{hasPredecessors, depth(ships[index])};
            // При равном ранге сохраняем первый корабль в исходном порядке.
            if (nextShip == -1 || rank < bestRank) {
                nextShip = index;
                bestRank = rank;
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

        // У однопалубного корабля начало и конец совпадают: используем SE.
        const Direction direction = cells.front().row == cells.back().row
            ? Direction::Horizontal : Direction::Vertical;
        const ShipPlacement placement{cells.front(), ship.length(), direction};
        visuals.push_back({placement, chooseAppearance(placement.length, submarineAssigned)});
    }

    // Назначаем подлодку до сортировки, чтобы её тип не менялся от порядка рисования.
    return arrangeDrawingOrder(visuals);
}
