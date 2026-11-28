#include "BoardView.h"
#include "Game.h"
#include "HumanPlayer.h"
#include "ComputerPlayer.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

sf::Image render(sf::RenderTexture& target, BoardView& view, const Board& board, bool showAll) {
    target.clear(sf::Color(70, 125, 155));
    view.draw(target, board, {-1, -1}, {-1, -1}, showAll);
    target.display();
    return target.getTexture().copyToImage();
}

bool sameImage(const sf::Image& a, const sf::Image& b) {
    if (a.getSize() != b.getSize()) return false;
    const auto bytes = a.getSize().x * a.getSize().y * 4;
    return std::equal(a.getPixelsPtr(), a.getPixelsPtr() + bytes, b.getPixelsPtr());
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
        std::cout << "PASS: live player boards, hidden/hit/sunk rendering and reset fleet cache\n";
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
