#include "BoardView.h"
#include "Game.h"
#include "HumanPlayer.h"
#include "ComputerPlayer.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

sf::Image render(sf::RenderTexture& target, BoardView& view, const Board& board, bool showAll,
                 Coordinate selected = {-1, -1}, Coordinate hovered = {-1, -1}) {
    target.clear(sf::Color(70, 125, 155));
    view.draw(target, board, hovered, selected, showAll);
    target.display();
    return target.getTexture().copyToImage();
}

bool sameImage(const sf::Image& a, const sf::Image& b) {
    if (a.getSize() != b.getSize()) return false;
    const auto bytes = a.getSize().x * a.getSize().y * 4;
    return std::equal(a.getPixelsPtr(), a.getPixelsPtr() + bytes, b.getPixelsPtr());
}

bool hasColorNear(const sf::Image& image, sf::Vector2f point, sf::Color color) {
    const auto pixel = sf::Vector2i(point);
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (image.getPixel(sf::Vector2u(pixel + sf::Vector2i{dx, dy})) == color) {
                return true;
            }
        }
    }
    return false;
}

void checkThreeDeckShip(sf::RenderTexture& target, ShipResources& resources,
                        Direction direction) {
    constexpr sf::Color hitColor(255, 47, 0);
    constexpr sf::Vector2f cellSize{60, 36};
    BoardView view(resources, {350, 80}, cellSize);
    Board board;
    const Coordinate start{2, 2};
    const Coordinate step = direction == Direction::Horizontal ? Coordinate{0, 1}
                                                               : Coordinate{1, 0};
    require(board.placeShip(start, 3, direction), "Three-deck fixture");
    view.updateFleet(board);
    const auto hidden = render(target, view, board, false);
    const auto afloat = render(target, view, board, true);

    for (int shot = 0; shot < 3; ++shot) {
        board.recieveShot({start.row + shot * step.row, start.col + shot * step.col});
        const auto enemy = render(target, view, board, false);
        const auto own = render(target, view, board, true);
        for (int deck = 0; deck < 3; ++deck) {
            const auto center = view.cellCenter(start.row + deck * step.row,
                                                start.col + deck * step.col);
            const bool hit = deck <= shot && shot < 2;
            require(hasColorNear(enemy, center, hitColor) == hit, "Wrong enemy hit count");
            if (!hit) {
                require(!hasColorNear(own, center, hitColor), "Unexpected hit on own deck");
            }
            if (hit) {
                const float dx = cellSize.x / 2.f - 3.f;
                const float dy = cellSize.y / 2.f - 3.f;
                require(hasColorNear(enemy, center + sf::Vector2f{dx, 0}, hitColor) &&
                        hasColorNear(enemy, center - sf::Vector2f{dx, 0}, hitColor) &&
                        hasColorNear(enemy, center + sf::Vector2f{0, dy}, hitColor) &&
                        hasColorNear(enemy, center - sf::Vector2f{0, dy}, hitColor),
                        "Hit must span both axes of the diamond");
            }
        }
        if (shot == 0) {
            const auto center = view.cellCenter(start.row, start.col);
            const auto pixel = sf::Vector2i(center);
            bool shipCoversCross = false;
            bool leftTipVisible = false;
            bool rightTipVisible = false;
            for (int dy = -19; dy <= 19; ++dy) {
                for (int dx = -31; dx <= 31; ++dx) {
                    const auto p = sf::Vector2u(pixel + sf::Vector2i{dx, dy});
                    const auto enemyColor = enemy.getPixel(p);
                    if (enemyColor == hitColor) {
                        require(std::abs(dx + 0.5f) / 30.f + std::abs(dy + 0.5f) / 18.f <= 1.f,
                                "Hit cross extends outside the diamond");
                        shipCoversCross |= std::abs(dx) <= 2 && std::abs(dy) <= 2 &&
                            afloat.getPixel(p) != hidden.getPixel(p) &&
                            own.getPixel(p) == afloat.getPixel(p);
                        leftTipVisible |= dx < -20 && own.getPixel(p) == hitColor;
                        rightTipVisible |= dx > 20 && own.getPixel(p) == hitColor;
                    } else {
                        require(enemyColor == hidden.getPixel(p), "Hit must leave water unchanged");
                        require(own.getPixel(p) == afloat.getPixel(p),
                                "Hit must leave own water and ship unchanged outside the cross");
                    }
                }
            }
            require(shipCoversCross, "Own ship sprite must cover the center of the cross");
            require(leftTipVisible && rightTipVisible, "Cross tips must remain visible on water");
        }
        if (shot == 2) {
            require(sameImage(enemy, own), "Both boards must draw the same sunk ship");
            require(!sameImage(enemy, hidden) && !sameImage(enemy, afloat),
                    "Sunk ship must be visible with a different appearance from afloat");
            view.updateFleet(Board{});
            require(sameImage(render(target, view, board, false), hidden),
                    "Sunk ship must leave no cross under its sprite");
        }
    }
}

void checkSelectedMiss(sf::RenderTexture& target, ShipResources& resources) {
    BoardView view(resources, {350, 80}, {40, 24});
    Board board;
    const Coordinate cell{3, 3};
    const sf::Vector2f center = view.cellCenter(cell.row, cell.col);
    const auto centerPixel = sf::Vector2u(center);
    const auto water = render(target, view, board, false).getPixel(centerPixel);
    board.recieveShot(cell);

    const auto miss = render(target, view, board, false);
    const auto selected = render(target, view, board, false, cell, cell);
    const auto deselected = render(target, view, board, false, {-1, -1}, cell);
    require(miss.getPixel(centerPixel) != water, "Miss must tint the water");
    require(selected.getPixel(centerPixel) == miss.getPixel(centerPixel),
            "Selection must leave the miss fill visible");
    require(hasColorNear(selected, center + sf::Vector2f{10, -6}, sf::Color(65, 225, 255)),
            "Selection must draw a blue outline");
    require(sameImage(deselected, miss), "Deselecting a hovered miss must restore the same tile");
}

int main(int argc, char** argv) {
    try {
        require(argc == 2, "Pass assets directory");
        sf::RenderTexture target({800, 500});
        ShipResources resources(argv[1]);
        BoardView left(resources, {350, 80}, {40, 24});
        BoardView right(resources, {350, 80}, {40, 24});
        Board own, enemy;
        require(own.placeShip({9, 9}, 1, Direction::Horizontal), "Own fixture");
        require(enemy.placeShip({2, 2}, 2, Direction::Horizontal), "Enemy fixture");
        HumanPlayer human(own);
        ComputerPlayer computer(enemy);
        Game game(human, computer);
        const Board& leftBoard = human.board();
        const Board& rightBoard = computer.board();
        left.updateFleet(leftBoard);
        right.updateFleet(rightBoard);
        Board empty;
        const auto emptyImage = render(target, right, empty, false);
        require(sameImage(emptyImage, render(target, right, rightBoard, false)),
                "Unhit enemy must be hidden");
        require(!sameImage(emptyImage, render(target, right, rightBoard, true)),
                "Fixture must actually draw a ship");

        game.shoot(human, {2, 2});
        require(!sameImage(emptyImage, render(target, right, rightBoard, false)),
                "Human hit must appear in the existing right Board reference");
        require(!sameImage(render(target, right, rightBoard, false), render(target, right, rightBoard, true)),
                "Partially hit enemy must remain hidden");
        game.shoot(human, {2, 3});
        require(sameImage(render(target, right, rightBoard, false), render(target, right, rightBoard, true)),
                "Sunk enemy must be fully revealed without rebuilding fleet cache");

        game.reset(own, enemy);
        left.updateFleet(leftBoard);
        right.updateFleet(rightBoard);
        const auto leftBefore = render(target, left, leftBoard, true);
        game.shoot(human, {0, 0});
        game.shoot(computer, {9, 9});
        require(!sameImage(leftBefore, render(target, left, leftBoard, true)),
                "Computer shot must appear in the existing left Board reference");

        Board newEnemy;
        require(newEnemy.placeShip({6, 6}, 2, Direction::Vertical), "New enemy fixture");
        game.reset(own, newEnemy);
        right.updateFleet(rightBoard);
        require(sameImage(emptyImage, render(target, right, rightBoard, false)),
                "Reset must remove old marks and hide the new fleet");
        game.shoot(human, {6, 6});
        game.shoot(human, {7, 6});
        BoardView freshView(resources, {350, 80}, {40, 24});
        freshView.updateFleet(rightBoard);
        require(sameImage(render(target, right, rightBoard, false), render(target, freshView, rightBoard, true)),
                "Updated cache must render the new sunk ship in the new location");
        checkThreeDeckShip(target, resources, Direction::Horizontal);
        checkThreeDeckShip(target, resources, Direction::Vertical);
        checkSelectedMiss(target, resources);
        std::cout << "PASS: fleet cache, hidden enemy, hit/sunk rendering and selected miss\n";
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
