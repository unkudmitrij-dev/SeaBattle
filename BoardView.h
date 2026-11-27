#pragma once

#include "FleetVisuals.h"
#include <SFML/Graphics.hpp>
#include <filesystem>

// Отвечает за изображения и перевод координат поля в координаты экрана.
// Не принимает решения о выстрелах и не меняет игровое поле.
class BoardView {
public:
    explicit BoardView(const std::filesystem::path& assetsDirectory,
                       sf::Vector2f origin = {500.f, 120.f},
                       sf::Vector2f cellSize = {80.f, 46.f});

    sf::Vector2f cellTop(Coordinate cell) const;
    sf::Vector2f cellCenter(float row, float col) const;
    Coordinate cellAtPosition(sf::Vector2f position) const;

    void draw(sf::RenderTarget& target, const Board& board,
              Coordinate hovered, Coordinate selected, bool showAllShips = true);

private:
    // 5 видов кораблей, для каждого 2 картинки: SE и SW.
    static constexpr int TypeCount = 5;
    sf::Texture textures_[TypeCount][2];

    sf::Shader waterShader_;
    bool waterAvailable_ = false;
    sf::ConvexShape cell_{4}; // Ромб с четырьмя вершинами.

    const sf::Vector2f origin_; // Верхняя вершина поля.
    const sf::Vector2f cellSize_; // Ширина и высота ромба.

    void loadTextures(const std::filesystem::path& assetsDirectory);
    void loadWaterShader(const std::filesystem::path& assetsDirectory);
    void prepareCellShape();
    void drawCells(sf::RenderTarget& target, Coordinate hovered, Coordinate selected);
    void drawShotMarks(sf::RenderTarget& target, const Board& board);
    void drawShip(sf::RenderTarget& target, const ShipVisual& ship);
};
