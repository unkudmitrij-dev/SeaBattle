#include "BoardView.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
struct Appearance {
    const char* name;
    float originY;
    float curve[5]; // c0..c4: граница воды в координатах SE-изображения
    bool tintWater;
};

// Порядок соответствует ShipVisualType. Исходные PNG не изменяются.
const Appearance appearances[] = {
    {"patrol_1", 0.60f, {0.354931f, 0.272416f, 2.395760f, -3.033237f, 0.772128f}, true},
    {"destroyer_2", 0.62f, {0.278802f, 0.632917f, 0.920485f, -0.805587f, -0.104639f}, true},
    {"cruiser_3", 0.64f, {0.246068f, 1.207315f, -1.323616f, 2.268058f, -1.495189f}, true},
    {"submarine_3", 0.50f, {0.f, 0.f, 0.f, 0.f, 0.f}, false},
    {"battleship_4", 0.62f, {0.157602f, 1.460657f, -1.546440f, 1.885152f, -0.993258f}, true}
};
const sf::Color waterColor(85, 150, 180);

bool sameCell(Coordinate a, Coordinate b) {
    return a.row == b.row && a.col == b.col;
}
}

BoardView::BoardView(const std::filesystem::path& assetsDirectory) {
    for (int type = 0; type < TypeCount; ++type) {
        for (int orientation = 0; orientation < 2; ++orientation) {
            const char* suffix = orientation == 0 ? "_SE.png" : "_SW.png";
            const auto path = assetsDirectory / "ships" /
                (std::string(appearances[type].name) + suffix);
            if (!textures_[type][orientation].loadFromFile(path)) {
                throw std::runtime_error("Cannot load image: " + path.string());
            }
            textures_[type][orientation].setSmooth(true);
            // Для сильного уменьшения картинки используем mipmap.
            if (!textures_[type][orientation].generateMipmap()) {
                std::cerr << "Mipmap unavailable: " << path << '\n';
            }
        }
    }
    const auto shaderPath = assetsDirectory / "shaders" / "ship_water.frag";
    if (sf::Shader::isAvailable()) {
        if (!waterShader_.loadFromFile(shaderPath, sf::Shader::Type::Fragment)) {
            throw std::runtime_error("Cannot load shader: " + shaderPath.string());
        }
        waterAvailable_ = true;
        waterShader_.setUniform("texture", sf::Shader::CurrentTexture);
        waterShader_.setUniform("waterColor", sf::Glsl::Vec3(
            waterColor.r / 255.f, waterColor.g / 255.f, waterColor.b / 255.f));
    } else {
        std::cerr << "Shaders unavailable; showing the original ship images.\n";
    }
    cell_.setPoint(0, {cellSize_.x / 2.f, 0.f});
    cell_.setPoint(1, {cellSize_.x, cellSize_.y / 2.f});
    cell_.setPoint(2, {cellSize_.x / 2.f, cellSize_.y});
    cell_.setPoint(3, {0.f, cellSize_.y / 2.f});
    cell_.setOrigin({cellSize_.x / 2.f, 0.f});
    cell_.setOutlineColor(sf::Color(180, 220, 235));
    cell_.setOutlineThickness(1.f);
}

sf::Vector2f BoardView::cellTop(Coordinate cell) const {
    return {origin_.x + (cell.col - cell.row) * cellSize_.x / 2.f,
            origin_.y + (cell.col + cell.row) * cellSize_.y / 2.f};
}

sf::Vector2f BoardView::cellCenter(float row, float col) const {
    return {origin_.x + (col - row) * cellSize_.x / 2.f,
            origin_.y + (col + row + 1.f) * cellSize_.y / 2.f};
}

Coordinate BoardView::cellAtPosition(sf::Vector2f position) const {
    const float dx = (position.x - origin_.x) / cellSize_.x;
    const float dy = (position.y - origin_.y) / cellSize_.y;
    return {static_cast<int>(std::floor(dy - dx)),
            static_cast<int>(std::floor(dy + dx))};
}

void BoardView::draw(sf::RenderTarget& target, const Board& board,
                     Coordinate hovered, Coordinate selected) {
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            const Coordinate cell{row, col};
            cell_.setPosition(cellTop(cell));
            if (sameCell(cell, selected)) cell_.setFillColor(sf::Color(210, 180, 100));
            else if (sameCell(cell, hovered)) cell_.setFillColor(sf::Color(135, 195, 210));
            else cell_.setFillColor(waterColor);
            target.draw(cell_);
        }
    }
    for (const ShipVisual& ship : makeFleetVisuals(board)) drawShip(target, ship);
}

void BoardView::drawShip(sf::RenderTarget& target, const ShipVisual& ship) {
    const int type = static_cast<int>(ship.type);
    const bool horizontal = ship.direction == Direction::Horizontal;
    const sf::Texture& texture = textures_[type][horizontal ? 0 : 1];
    const Appearance& appearance = appearances[type];
    const auto size = texture.getSize();
    // Спрайт временный; текстуры принадлежат BoardView и живут дольше спрайта.
    sf::Sprite sprite(texture);
    sprite.setOrigin({size.x / 2.f, size.y * appearance.originY});
    const float scale = (ship.length * cellSize_.x / 2.f) / size.x;
    sprite.setScale({scale, scale});
    const float halfSpan = (ship.length - 1) / 2.f;
    const float row = ship.start.row + (horizontal ? 0.f : halfSpan);
    const float col = ship.start.col + (horizontal ? halfSpan : 0.f);
    sprite.setPosition(cellCenter(row, col));
    if (waterAvailable_ && appearance.tintWater) {
        const float* c = appearance.curve;
        waterShader_.setUniform("curve", sf::Glsl::Vec4(c[0], c[1], c[2], c[3]));
        waterShader_.setUniform("curve4", c[4]);
        waterShader_.setUniform("mirrored", !horizontal);
        target.draw(sprite, &waterShader_);
    } else {
        // У подлодки подводный оттенок уже есть в исходнике.
        target.draw(sprite);
    }
}
