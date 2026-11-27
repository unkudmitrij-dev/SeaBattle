#include "BoardView.h"
#include "FleetPlacement.h"

#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace {
std::filesystem::path findAssets() {
    if (std::filesystem::is_regular_file("assets/ships/battleship_4_SE.png")) {
        return "assets";
    }
#ifdef SEABATTLE_ASSET_DIR
    // CMake задаёт путь для запуска из CLion с любой рабочей папкой.
    return SEABATTLE_ASSET_DIR;
#else
    throw std::runtime_error("Cannot find assets directory");
#endif
}
}

int main() {
    try {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        Board board = FleetPlacement::generateRandomBoard();

        sf::ContextSettings settings;
        settings.antiAliasingLevel = 4;
        sf::RenderWindow window(sf::VideoMode({1000, 700}),
            "Sea Battle - 10 ships | R: new fleet", sf::Style::Default,
            sf::State::Windowed, settings);
        window.setFramerateLimit(60);
        window.setKeyRepeatEnabled(false);

        BoardView boardView(findAssets());
        Coordinate selected{-1, -1};

        while (window.isOpen()) {
            while (const auto event = window.pollEvent()) {
                if (event->is<sf::Event::Closed>()) {
                    window.close();
                    break;
                }
                if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    if (key->scancode == sf::Keyboard::Scancode::R) {
                        board = FleetPlacement::generateRandomBoard();
                        selected = {-1, -1};
                    }
                }
                if (const auto* click = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (click->button == sf::Mouse::Button::Left) {
                        const Coordinate cell = boardView.cellAtPosition(
                            window.mapPixelToCoords(click->position));
                        if (cell.IsInside()) {
                            if (selected.row == cell.row && selected.col == cell.col) {
                                selected = {-1, -1};
                                std::cout << "Selection cleared\n";
                            } else {
                                selected = cell;
                                std::cout << "Selected: row=" << cell.row
                                          << ", col=" << cell.col << '\n';
                            }
                            // Только выбор клетки. Результат выстрела определяет ядро.
                        }
                    }
                }
            }
            if (!window.isOpen()) break;

            const Coordinate hovered = boardView.cellAtPosition(
                window.mapPixelToCoords(sf::Mouse::getPosition(window)));
            window.clear(sf::Color(70, 125, 155));
            boardView.draw(window, board, hovered, selected);
            window.display();
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "SeaBattleVisual: " << error.what() << '\n';
        return 1;
    }
}
