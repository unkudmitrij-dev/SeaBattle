#include "BoardView.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

// Настройки картинок используются только в этом файле.
struct Appearance {
    const char* name; // Начало имени PNG-файла.
    float originY; // На какой высоте картинки находится точка привязки.
    float curve[5]; // Коэффициенты границы воды, подобранные под исходный PNG.
    bool tintWater; // Нужно ли окрашивать подводную часть шейдером.
};

// Порядок соответствует ShipVisualType. Исходные PNG не изменяются.
static const Appearance appearances[] = {
    {"patrol_1", 0.60f, {0.354931f, 0.272416f, 2.395760f, -3.033237f, 0.772128f}, true},
    {"destroyer_2", 0.62f, {0.278802f, 0.632917f, 0.920485f, -0.805587f, -0.104639f}, true},
    {"cruiser_3", 0.64f, {0.246068f, 1.207315f, -1.323616f, 2.268058f, -1.495189f}, true},
    {"submarine_3", 0.50f, {0.f, 0.f, 0.f, 0.f, 0.f}, false},
    {"battleship_4", 0.62f, {0.157602f, 1.460657f, -1.546440f, 1.885152f, -0.993258f}, true}
};
static const sf::Color waterColor(85, 150, 180);

static bool sameCell(Coordinate a, Coordinate b) {
    return a.row == b.row && a.col == b.col;
}

BoardView::BoardView(const std::filesystem::path& assetsDirectory,
                     sf::Vector2f origin, sf::Vector2f cellSize)
    : origin_(origin), cellSize_(cellSize) {
    if (cellSize.x <= 0.f || cellSize.y <= 0.f) {
        throw std::invalid_argument("Cell size must be positive");
    }
    loadTextures(assetsDirectory);
    loadWaterShader(assetsDirectory);
    prepareCellShape();
}

void BoardView::loadTextures(const std::filesystem::path& assetsDirectory) {
    for (int type = 0; type < TypeCount; ++type) {
        for (int orientation = 0; orientation < 2; ++orientation) {
            std::string suffix = "_SE.png";
            if (orientation == 1) {
                suffix = "_SW.png";
            }
            const std::filesystem::path path = assetsDirectory / "ships" /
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
}

void BoardView::loadWaterShader(const std::filesystem::path& assetsDirectory) {
    const std::filesystem::path shaderPath = assetsDirectory / "shaders" / "ship_water.frag";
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

void BoardView::draw(sf::RenderTarget& target, const Board& board,
                     Coordinate hovered, Coordinate selected, bool showAllShips) {
    drawCells(target, hovered, selected);

    std::vector<ShipVisual> ships = makeFleetVisuals(board);
    for (const ShipVisual& ship : ships) {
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
    const bool horizontal = ship.direction == Direction::Horizontal;
    int orientation = 0;
    if (!horizontal) {
        orientation = 1;
    }
    const sf::Texture& texture = textures_[type][orientation];
    const Appearance& appearance = appearances[type];
    const sf::Vector2u size = texture.getSize();
    // Спрайт временный; текстуры принадлежат BoardView и живут дольше спрайта.
    sf::Sprite sprite(texture);
    sprite.setOrigin({size.x / 2.f, size.y * appearance.originY});
    const float scale = (ship.length * cellSize_.x / 2.f) / size.x;
    sprite.setScale({scale, scale});
    const float halfSpan = (ship.length - 1) / 2.f;
    float row = ship.start.row;
    float col = ship.start.col;
    if (horizontal) {
        col += halfSpan;
    } else {
        row += halfSpan;
    }
    sprite.setPosition(cellCenter(row, col));
    if (waterAvailable_ && appearance.tintWater) {
        // Передаём пять коэффициентов кривой в программу окрашивания пикселей.
        waterShader_.setUniform("curve", sf::Glsl::Vec4(
            appearance.curve[0], appearance.curve[1],
            appearance.curve[2], appearance.curve[3]));
        waterShader_.setUniform("curve4", appearance.curve[4]);
        waterShader_.setUniform("mirrored", !horizontal);
        target.draw(sprite, &waterShader_);
    } else {
        // У подлодки подводный оттенок уже есть в исходнике.
        target.draw(sprite);
    }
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
