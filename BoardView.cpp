#include "BoardView.h"
#include <cmath>
#include <stdexcept>

// Высота точки привязки в долях изображения; порядок соответствует ShipVisualType.
static constexpr float shipOriginY[] = {0.60f, 0.62f, 0.64f, 0.50f, 0.62f};
static const sf::Color waterColor(85, 150, 180);

static bool sameCell(Coordinate a, Coordinate b) {
    return a.row == b.row && a.col == b.col;
}

BoardView::BoardView(ShipResources& resources,
                     sf::Vector2f origin, sf::Vector2f cellSize)
    : resources_(resources), origin_(origin), cellSize_(cellSize) {
    if (cellSize.x <= 0.f || cellSize.y <= 0.f) {
        throw std::invalid_argument("Cell size must be positive");
    }
    prepareCellShape();
}

void BoardView::prepareCellShape() {
    // Вершины по часовой стрелке: верх, право, низ, лево.
    cell_.setPoint(0, {cellSize_.x / 2.f, 0.f});
    cell_.setPoint(1, {cellSize_.x, cellSize_.y / 2.f});
    cell_.setPoint(2, {cellSize_.x / 2.f, cellSize_.y});
    cell_.setPoint(3, {0.f, cellSize_.y / 2.f});
    cell_.setOrigin({cellSize_.x / 2.f, 0.f});
    cell_.setOutlineColor(sf::Color(180, 220, 235));
    cell_.setOutlineThickness(1.f);
}

// В изометрии столбец сдвигает вправо-вниз, строка — влево-вниз.
sf::Vector2f BoardView::cellTop(Coordinate cell) const {
    return {origin_.x + (cell.col - cell.row) * cellSize_.x / 2.f,
            origin_.y + (cell.col + cell.row) * cellSize_.y / 2.f};
}

sf::Vector2f BoardView::cellCenter(float row, float col) const {
    return {origin_.x + (col - row) * cellSize_.x / 2.f,
            origin_.y + (col + row + 1.f) * cellSize_.y / 2.f};
}

Coordinate BoardView::cellAtPosition(sf::Vector2f position) const {
    // Обратное преобразование: из положения мыши получаем строку и столбец.
    const float dx = (position.x - origin_.x) / cellSize_.x;
    const float dy = (position.y - origin_.y) / cellSize_.y;
    // floor округляет вниз; это важно и для координат за левым краем поля.
    return {static_cast<int>(std::floor(dy - dx)),
            static_cast<int>(std::floor(dy + dx))};
}

// На поле противника показываем только полностью потопленные корабли.
// При потоплении Board помечает каждую палубу, включая начальную, как Sunk.
static bool shouldShowShip(const Board& board, const ShipVisual& ship, bool showAllShips) {
    if (showAllShips) {
        return true;
    }
    return board.cellAt(ship.start) == CellState::Sunk;
}

void BoardView::updateFleet(const Board& board) {
    ships_ = makeFleetVisuals(board);
}

void BoardView::draw(sf::RenderTarget& target, const Board& board,
                     Coordinate hovered, Coordinate selected, bool showAllShips) {
    drawCells(target, hovered, selected);

    // Используем кэшированный список кораблей вместо пересоздания каждый кадр.
    // Видимость потопленных определяем по актуальному Board.
    for (const ShipVisual& ship : ships_) {
        if (shouldShowShip(board, ship, showAllShips)) {
            drawShip(target, ship);
        }
    }

    // Отметки рисуем поверх картинок: корабль не должен закрывать попадание.
    drawShotMarks(target, board);
}

void BoardView::drawCells(sf::RenderTarget& target, Coordinate hovered,
                          Coordinate selected) {
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            const Coordinate cell{row, col};
            cell_.setPosition(cellTop(cell));
            // Выбор важнее наведения. Иначе курсор скрывал бы выбранный цвет.
            if (sameCell(cell, selected)) {
                cell_.setFillColor(sf::Color(210, 180, 100));
            } else if (sameCell(cell, hovered)) {
                cell_.setFillColor(sf::Color(135, 195, 210));
            } else {
                cell_.setFillColor(waterColor);
            }
            target.draw(cell_);
        }
    }
}

void BoardView::drawShip(sf::RenderTarget& target, const ShipVisual& ship) {
    const int type = static_cast<int>(ship.type);
    const sf::Texture& texture = resources_.texture(ship.type, ship.direction);
    const sf::Vector2u size = texture.getSize();
    // Спрайт временный; текстуры принадлежат ShipResources и живут дольше спрайта.
    sf::Sprite sprite(texture);
    sprite.setOrigin({size.x / 2.f, size.y * shipOriginY[type]});
    const float scale = (ship.length * cellSize_.x / 2.f) / size.x;
    sprite.setScale({scale, scale});
    // Середина корабля через ShipVisual::lastCell().
    const Coordinate end = ship.lastCell();
    const float row = (ship.start.row + end.row) / 2.f;
    const float col = (ship.start.col + end.col) / 2.f;
    sprite.setPosition(cellCenter(row, col));
    target.draw(sprite);
}


void BoardView::drawShotMarks(sf::RenderTarget& target, const Board& board) {
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            Coordinate cell = {row, col};
            CellState state = board.cellAt(cell);
            sf::Vector2f center = cellCenter(row, col);

            if (state == CellState::Miss) {
                // Светлая точка в центре клетки — промах.
                sf::CircleShape dot(4.f);
                dot.setOrigin({4.f, 4.f});
                dot.setPosition(center);
                dot.setFillColor(sf::Color(235, 245, 250));
                dot.setOutlineColor(sf::Color(35, 75, 95));
                dot.setOutlineThickness(1.f);
                target.draw(dot);
            } else if (state == CellState::Hit || state == CellState::Sunk) {
                sf::Color markColor(255, 90, 70);

                if (state == CellState::Sunk) {
                    markColor = sf::Color(255, 185, 70);
                    // Board сам помечает ВСЕ палубы потопленного корабля как Sunk.
                    // Копируем ромб, чтобы не менять настройки обычной сетки.
                    sf::ConvexShape sunkCell = cell_;
                    sunkCell.setPosition(cellTop(cell));
                    sunkCell.setFillColor(sf::Color(255, 140, 40, 65));
                    sunkCell.setOutlineColor(markColor);
                    sunkCell.setOutlineThickness(2.f);
                    target.draw(sunkCell);
                }

                // Две повёрнутые полоски образуют крестик.
                sf::RectangleShape line({16.f, 3.f});
                line.setOrigin({8.f, 1.5f});
                line.setPosition(center);
                line.setFillColor(markColor);
                line.setRotation(sf::degrees(45.f));
                target.draw(line);
                line.setRotation(sf::degrees(-45.f));
                target.draw(line);
            }
        }
    }
}
