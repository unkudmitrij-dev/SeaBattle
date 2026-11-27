#include "BoardView.h"
#include "FleetPlacement.h"
#include "InputTrace.h"

#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>

// Сначала ищем картинки рядом с программой.
// Если их нет, используем путь, который CMake записал при сборке.
static std::filesystem::path findAssets() {
    if (std::filesystem::is_regular_file("assets/ships/battleship_4_SE.png")) {
        return "assets";
    }
#ifdef SEABATTLE_ASSET_DIR
    return SEABATTLE_ASSET_DIR;
#else
    throw std::runtime_error("Cannot find assets directory");
#endif
}

// Меняет только выбор клетки. Сам выстрел выполняется отдельно по Space.
static void selectCell(Coordinate clickedCell, Coordinate& selectedCell) {
    bool sameRow = clickedCell.row == selectedCell.row;
    bool sameColumn = clickedCell.col == selectedCell.col;

    if (sameRow && sameColumn) {
        selectedCell = {-1, -1}; // Такой клетки на поле нет: выбор снят.
        std::cout << "Selection cleared\n";
    } else {
        selectedCell = clickedCell;
        std::cout << "Selected: row=" << clickedCell.row
                  << ", col=" << clickedCell.col << '\n';
    }
}

// Возвращает сообщение для заголовка окна и консоли.
// Правила попадания и потопления уже реализованы в Board.
static std::string shootSelectedCell(Board& board, Coordinate selectedCell) {
    if (!selectedCell.IsInside()) {
        return "Select a cell first";
    }
    if (board.allShipsSunk()) {
        return "All ships sunk! Press R for a new fleet";
    }

    CellState state = board.cellAt(selectedCell);
    if (state == CellState::Miss || state == CellState::Hit || state == CellState::Sunk) {
        return "Already fired at this cell";
    }

    ShotResult result = board.recieveShot(selectedCell);

    // Столбцы A..J, строки 1..10. Внутри Board нумерация начинается с нуля.
    char column = static_cast<char>('A' + selectedCell.col);
    std::string message = std::string(1, column) + std::to_string(selectedCell.row + 1);
    switch (result.outcome) {
        case ShotOutcome::Miss:
            message += ": Miss";
            break;
        case ShotOutcome::Hit:
            message += ": Hit";
            break;
        case ShotOutcome::Sunk:
            message += ": Sunk";
            break;
    }
    if (board.allShipsSunk()) {
        message += " | All ships sunk!";
    }
    return message;
}

static void showStatus(sf::RenderWindow& window, const std::string& message) {
    window.setTitle("Sea Battle | LEFT: YOU | RIGHT: ENEMY | " + message
                    + " | Space: fire | R: reset");
    std::cout << message << '\n';
}

// Сохраняем пропорции ромбов при изменении размера окна.
// И рисование, и mapPixelToCoords используют один и тот же вид.
static void updateWindowView(sf::RenderWindow& window) {
    sf::Vector2u size = window.getSize();
    if (size.x == 0 || size.y == 0) {
        return;
    }

    sf::View view(sf::FloatRect({0.f, 0.f}, {1400.f, 800.f}));
    float windowRatio = static_cast<float>(size.x) / size.y;
    float sceneRatio = 1400.f / 800.f;
    sf::FloatRect viewport({0.f, 0.f}, {1.f, 1.f});
    if (windowRatio > sceneRatio) {
        viewport.size.x = sceneRatio / windowRatio;
        viewport.position.x = (1.f - viewport.size.x) / 2.f;
    } else {
        viewport.size.y = windowRatio / sceneRatio;
        viewport.position.y = (1.f - viewport.size.y) / 2.f;
    }
    view.setViewport(viewport);
    window.setView(view);
}

int main() {
    try {
        // 1. Подготовка игры и окна — выполняется один раз.
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        Board playerBoard = FleetPlacement::generateRandomBoard();
        Board enemyBoard = FleetPlacement::generateRandomBoard();

        sf::ContextSettings settings;
        settings.antiAliasingLevel = 4;
        sf::RenderWindow window(sf::VideoMode({1280, 720}),
            "Sea Battle - 10 ships | R: new fleet", sf::Style::Default,
            sf::State::Windowed, settings);
        showStatus(window, "Select a cell on the RIGHT");
        updateWindowView(window);
        window.setFramerateLimit(60);
        window.setKeyRepeatEnabled(false); // Отключает повтор клавиш, не мыши.

        // Положение — верхняя вершина поля. Одинаковый размер клеток у обоих.
        std::filesystem::path assets = findAssets();
        BoardView playerView(assets, {350.f, 200.f}, {60.f, 36.f});
        BoardView enemyView(assets, {1050.f, 200.f}, {60.f, 36.f});
        Coordinate selectedCell = {-1, -1};

        // Диагностика не управляет игрой. Без SEABATTLE_INPUT_TRACE=1
        // этот объект не создаёт файл и не печатает подробные события.
        InputTrace trace(window.hasFocus());
        unsigned long long frameNumber = 0;

        while (window.isOpen()) {
            ++frameNumber;

            // 2. Обрабатываем все события, накопившиеся перед этим кадром.
            // optional означает: событие может быть, а может отсутствовать.
            while (std::optional<sf::Event> event = window.pollEvent()) {
                trace.event(*event, frameNumber, window, enemyView);

                if (event->is<sf::Event::Closed>()) {
                    window.close();
                    break;
                }

                if (event->is<sf::Event::Resized>()) {
                    updateWindowView(window);
                }

                // getIf возвращает указатель на данные нужного события.
                // nullptr означает, что это событие другого типа.
                const sf::Event::KeyPressed* key =
                    event->getIf<sf::Event::KeyPressed>();
                if (key != nullptr) {
                    if (key->scancode == sf::Keyboard::Scancode::R) {
                        playerBoard = FleetPlacement::generateRandomBoard();
                        enemyBoard = FleetPlacement::generateRandomBoard();
                        Coordinate previousSelection = selectedCell;
                        selectedCell = {-1, -1};
                        trace.transition(frameNumber, previousSelection,
                                         selectedCell, "visual_main:R");
                        showStatus(window, "New fleets. Select a cell on the RIGHT");
                    } else if (key->scancode == sf::Keyboard::Scancode::Space) {
                        std::string result = shootSelectedCell(enemyBoard, selectedCell);
                        showStatus(window, result);
                    }
                }

                const sf::Event::MouseButtonPressed* click =
                    event->getIf<sf::Event::MouseButtonPressed>();
                if (click != nullptr) {
                    if (click->button == sf::Mouse::Button::Left) {
                        sf::Vector2f position = window.mapPixelToCoords(click->position);
                        Coordinate clickedCell = enemyView.cellAtPosition(position);

                        if (clickedCell.IsInside()) {
                            Coordinate previousSelection = selectedCell;
                            selectCell(clickedCell, selectedCell);
                            trace.transition(frameNumber, previousSelection,
                                             selectedCell, "visual_main:left-press");
                        } else {
                            // Клик по своему полю или фону не оставляет старую цель.
                            Coordinate previousSelection = selectedCell;
                            selectedCell = {-1, -1};
                            trace.transition(frameNumber, previousSelection,
                                             selectedCell, "visual_main:outside-enemy");
                            showStatus(window, "Select a cell on the RIGHT");
                        }
                    }
                }
            }

            if (!window.isOpen()) {
                break;
            }

            // 3. Наведение обновляется каждый кадр, независимо от выбора.
            sf::Vector2i mousePixel = sf::Mouse::getPosition(window);
            sf::Vector2f mousePosition = window.mapPixelToCoords(mousePixel);
            Coordinate hoveredCell = enemyView.cellAtPosition(mousePosition);

            // 4. Полностью рисуем один кадр и только потом показываем его.
            window.clear(sf::Color(70, 125, 155));
            trace.draw(frameNumber, selectedCell);
            // Своё поле нельзя выбрать для выстрела; его корабли видны всегда.
            playerView.draw(window, playerBoard, {-1, -1}, {-1, -1}, true);
            // У противника видны отметки выстрелов и потопленные корабли.
            enemyView.draw(window, enemyBoard, hoveredCell, selectedCell, false);
            window.display();
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "SeaBattleVisual: " << error.what() << '\n';
        return 1;
    }
}
