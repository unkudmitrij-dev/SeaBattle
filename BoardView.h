#pragma once

#include "FleetVisuals.h"
#include "ShipResources.h"
#include <SFML/Graphics.hpp>

// Отвечает за изображения и перевод координат поля в координаты экрана.
// Не принимает решения о выстрелах и не меняет игровое поле.
class BoardView {
public:
    explicit BoardView(ShipResources& resources,
                       sf::Vector2f origin = {500.f, 120.f},
                       sf::Vector2f cellSize = {80.f, 46.f});

    sf::Vector2f cellTop(Coordinate cell) const;
    sf::Vector2f cellCenter(float row, float col) const;
    Coordinate cellAtPosition(sf::Vector2f position) const;

    void draw(sf::RenderTarget& target, const Board& board,
              Coordinate hovered, Coordinate selected, bool showAllShips = true);
    void drawPlacementPreview(sf::RenderTarget& target, const ShipPlacement& placement,
                              bool allowed) const;

    // Пересоздаёт кэшированный список кораблей после изменения флота.
    void updateFleet(const Board& board);

private:
    std::vector<ShipVisual> ships_;
    ShipResources& resources_;
    sf::ConvexShape cell_{4}; // Ромб с четырьмя вершинами.

    const sf::Vector2f origin_; // Верхняя вершина поля.
    const sf::Vector2f cellSize_; // Ширина и высота ромба.

    void prepareCellShape();
    void drawCells(sf::RenderTarget& target, const Board& board, Coordinate hovered);
    void drawHitMarks(sf::RenderTarget& target, const Board& board);
    void drawHitCross(sf::RenderTarget& target, Coordinate cell, float thickness) const;
    void drawSelection(sf::RenderTarget& target, Coordinate selected) const;
    void drawShip(sf::RenderTarget& target, const ShipVisual& ship, bool sunk);
};
