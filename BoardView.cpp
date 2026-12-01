#include "BoardView.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

// Высота точки привязки в долях изображения; порядок соответствует ShipVisualType.
static constexpr float shipOriginY[] = {0.60f, 0.62f, 0.64f, 0.50f, 0.62f};
static constexpr sf::Color waterColor(85, 150, 180);
static constexpr sf::Color gridColor(180, 220, 235);
static constexpr sf::Color hoverColor(135, 195, 210);
static constexpr sf::Color selectionColor(65, 225, 255);
static constexpr sf::Color missColor(205, 205, 205, 51);
static constexpr sf::Color hitColor(255, 47, 0);
static constexpr float hitThickness = 3.f;
static constexpr sf::Color sunkShipColor(112, 160, 190, 145);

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
    cell_.setOutlineColor(gridColor);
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

void BoardView::updateFleet(const Board& board) {
    ships_ = makeFleetVisuals(board);
}

void BoardView::draw(sf::RenderTarget& target, const Board& board,
                     Coordinate hovered, Coordinate selected, bool showAllShips) {
    drawCells(target, board, hovered);
    drawHitMarks(target, board);

    // Board помечает все палубы потопленного корабля, включая начальную.
    for (const ShipVisual& ship : ships_) {
        const bool sunk = board.cellAt(ship.start) == CellState::Sunk;
        if (showAllShips || sunk) {
            drawShip(target, ship, sunk);
        }
    }

    if (selected.IsInside()) {
        drawSelection(target, selected);
    }
}

void BoardView::drawPlacementPreview(sf::RenderTarget& target,
                                     const ShipPlacement& placement, bool allowed) const {
    sf::ConvexShape highlight = cell_;
    highlight.setFillColor(allowed ? sf::Color(45, 205, 95, 155)
                                   : sf::Color(230, 60, 60, 170));
    highlight.setOutlineColor(allowed ? sf::Color(120, 255, 155)
                                      : sf::Color(255, 130, 120));

    Coordinate deck = placement.start;
    for (int i = 0; i < placement.length && deck.IsInside(); ++i) {
        highlight.setPosition(cellTop(deck));
        target.draw(highlight);
        if (placement.direction == Direction::Horizontal) {
            ++deck.col;
        } else {
            ++deck.row;
        }
    }
}

void BoardView::drawCells(sf::RenderTarget& target, const Board& board, Coordinate hovered) {
    sf::ConvexShape miss = cell_;
    miss.setFillColor(missColor);
    miss.setOutlineThickness(0.f);

    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            const Coordinate cell{row, col};
            const sf::Vector2f top = cellTop(cell);
            const CellState state = board.cellAt(cell);
            const bool hoveredWater = sameCell(cell, hovered) &&
                (state == CellState::Empty || state == CellState::Ship);
            cell_.setPosition(top);
            cell_.setFillColor(hoveredWater ? hoverColor : waterColor);
            target.draw(cell_);

            if (state == CellState::Miss) {
                miss.setPosition(top);
                target.draw(miss);
            }
        }
    }
}

void BoardView::drawSelection(sf::RenderTarget& target, Coordinate selected) const {
    sf::ConvexShape outline = cell_;
    outline.setPosition(cellTop(selected));
    outline.setFillColor(sf::Color::Transparent);
    outline.setOutlineColor(selectionColor);
    outline.setOutlineThickness(-3.0f);
    target.draw(outline);
}

void BoardView::drawShip(sf::RenderTarget& target, const ShipVisual& ship, bool sunk) {
    const int type = static_cast<int>(ship.type);
    const sf::Texture& texture = resources_.texture(ship.type, ship.direction);
    const sf::Vector2u size = texture.getSize();
    // Спрайт временный; текстуры принадлежат ShipResources и живут дольше спрайта.
    sf::Sprite sprite(texture);
    if (sunk) {
        sprite.setColor(sunkShipColor);
    }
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


void BoardView::drawHitMarks(sf::RenderTarget& target, const Board& board) {
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            const Coordinate cell{row, col};
            if (board.cellAt(cell) == CellState::Hit) {
                drawHitCross(target, cell, hitThickness);
            }
        }
    }
}

void BoardView::drawHitCross(sf::RenderTarget& target, Coordinate cell, float thickness) const {
    const sf::Vector2f left = cell_.getPoint(3);
    const sf::Vector2f right = cell_.getPoint(1);
    const sf::Vector2f center = cellTop(cell) - cell_.getOrigin() + (left + right) / 2.f;
    const sf::Vector2f horizontal = (right - left) / 2.f;
    const sf::Vector2f vertical = (cell_.getPoint(2) - cell_.getPoint(0)) / 2.f;

    const auto drawStrip = [&](sf::Vector2f axis, sf::Vector2f across) {
        // Плечи полосы лежат на сторонах ромба, а концы сходятся к вершинам.
        const float fraction = std::min(thickness / (2.f * across.length()), 1.f);
        const sf::Vector2f offset = across * fraction;
        const sf::Vector2f shoulder = axis * (1.f - fraction);
        const sf::Vertex strip[] = {
            {center, hitColor},
            {center - axis, hitColor},
            {center - shoulder - offset, hitColor},
            {center + shoulder - offset, hitColor},
            {center + axis, hitColor},
            {center + shoulder + offset, hitColor},
            {center - shoulder + offset, hitColor},
            {center - axis, hitColor}
        };
        target.draw(strip, 8, sf::PrimitiveType::TriangleFan);
    };
    drawStrip(horizontal, vertical);
    drawStrip(vertical, horizontal);
}
