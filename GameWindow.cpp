#include "GameWindow.h"
#include "FleetPlacement.h"

#include <iostream>

// -----------------------------------------------------------------
// Конструктор: создаёт окно, два поля и два отображения.
// srand() уже вызван в main() до создания GameWindow.
// -----------------------------------------------------------------
GameWindow::GameWindow(const std::filesystem::path& assets)
    : playerBoard_(FleetPlacement::generateRandomBoard()),
      enemyBoard_(FleetPlacement::generateRandomBoard()),
      selectedCell_({-1, -1}),
      window_(sf::VideoMode({1280, 720}),
              "Sea Battle - 10 ships | R: new fleet",
              sf::Style::Default, sf::State::Windowed,
              []() { sf::ContextSettings s; s.antiAliasingLevel = 4; return s; }()),
      shipResources_(assets),
      playerView_(shipResources_, {350.f, 200.f}, {60.f, 36.f}),
      enemyView_(shipResources_, {1050.f, 200.f}, {60.f, 36.f}),
      trace_(window_.hasFocus()),
      frameNumber_(0)
{
    updateWindowView();
    window_.setFramerateLimit(60);
    window_.setKeyRepeatEnabled(false);

    // Начальное кэширование списков кораблей.
    playerView_.updateFleet(playerBoard_);
    enemyView_.updateFleet(enemyBoard_);

    showStatus("Select a cell on the RIGHT");
}

// -----------------------------------------------------------------
// Основной цикл.
// -----------------------------------------------------------------
void GameWindow::run() {
    while (window_.isOpen()) {
        ++frameNumber_;
        processEvents();

        if (!window_.isOpen()) {
            break;
        }
        draw();
    }
}

// -----------------------------------------------------------------
// Обработка всех событий, накопившихся перед кадром.
// -----------------------------------------------------------------
void GameWindow::processEvents() {
    while (std::optional<sf::Event> event = window_.pollEvent()) {
        trace_.event(*event, frameNumber_, window_, enemyView_);

        if (event->is<sf::Event::Closed>()) {
            window_.close();
            break;
        }

        if (event->is<sf::Event::Resized>()) {
            updateWindowView();
        }

        const sf::Event::KeyPressed* key =
            event->getIf<sf::Event::KeyPressed>();
        if (key != nullptr) {
            handleKey(*key);
        }

        const sf::Event::MouseButtonPressed* click =
            event->getIf<sf::Event::MouseButtonPressed>();
        if (click != nullptr) {
            handleClick(*click);
        }
    }
}

// -----------------------------------------------------------------
// Обработка клавиши.
// -----------------------------------------------------------------
void GameWindow::handleKey(const sf::Event::KeyPressed& key) {
    if (key.scancode == sf::Keyboard::Scancode::R) {
        reset();
    } else if (key.scancode == sf::Keyboard::Scancode::Space) {
        std::string result = shootSelectedCell();
        showStatus(result);
    }
}

// -----------------------------------------------------------------
// Обработка клика мыши.
// -----------------------------------------------------------------
void GameWindow::handleClick(const sf::Event::MouseButtonPressed& click) {
    if (click.button != sf::Mouse::Button::Left) {
        return;
    }

    sf::Vector2f position = window_.mapPixelToCoords(click.position);
    Coordinate clickedCell = enemyView_.cellAtPosition(position);

    if (clickedCell.IsInside()) {
        // Повторный клик по выбранной клетке снимает выбор.
        bool sameRow = clickedCell.row == selectedCell_.row;
        bool sameCol = clickedCell.col == selectedCell_.col;
        if (sameRow && sameCol) {
            setSelection({-1, -1}, "visual_main:left-press");
            std::cout << "Selection cleared\n";
        } else {
            setSelection(clickedCell, "visual_main:left-press");
            std::cout << "Selected: row=" << clickedCell.row
                      << ", col=" << clickedCell.col << '\n';
        }
    } else {
        // Клик по своему полю или фону снимает выбор.
        setSelection({-1, -1}, "visual_main:outside-enemy");
        showStatus("Select a cell on the RIGHT");
    }
}

// -----------------------------------------------------------------
// Единый метод изменения выбора с записью перехода.
// -----------------------------------------------------------------
void GameWindow::setSelection(Coordinate newSelection, const std::string& reason) {
    Coordinate previous = selectedCell_;
    selectedCell_ = newSelection;
    trace_.transition(frameNumber_, previous, selectedCell_, reason);
}

// -----------------------------------------------------------------
// Создание новых флотов и обновление кэшированных списков.
// -----------------------------------------------------------------
void GameWindow::reset() {
    playerBoard_ = FleetPlacement::generateRandomBoard();
    enemyBoard_ = FleetPlacement::generateRandomBoard();

    playerView_.updateFleet(playerBoard_);
    enemyView_.updateFleet(enemyBoard_);

    setSelection({-1, -1}, "visual_main:R");
    showStatus("New fleets. Select a cell on the RIGHT");
}

// -----------------------------------------------------------------
// Наведение и рисование одного кадра.
// -----------------------------------------------------------------
void GameWindow::draw() {
    sf::Vector2i mousePixel = sf::Mouse::getPosition(window_);
    sf::Vector2f mousePosition = window_.mapPixelToCoords(mousePixel);
    Coordinate hoveredCell = enemyView_.cellAtPosition(mousePosition);

    window_.clear(sf::Color(70, 125, 155));
    trace_.draw(frameNumber_, selectedCell_);

    // Своё поле: корабли видны всегда, выбор невозможен.
    playerView_.draw(window_, playerBoard_, {-1, -1}, {-1, -1}, true);
    // Поле противника: видны отметки и потопленные корабли.
    enemyView_.draw(window_, enemyBoard_, hoveredCell, selectedCell_, false);

    window_.display();
}

// -----------------------------------------------------------------
// Выстрел в выбранную клетку. Возвращает сообщение для заголовка.
// -----------------------------------------------------------------
std::string GameWindow::shootSelectedCell() {
    if (!selectedCell_.IsInside()) {
        return "Select a cell first";
    }
    if (enemyBoard_.allShipsSunk()) {
        return "All ships sunk! Press R for a new fleet";
    }

    CellState state = enemyBoard_.cellAt(selectedCell_);
    if (state == CellState::Miss || state == CellState::Hit || state == CellState::Sunk) {
        return "Already fired at this cell";
    }

    ShotResult result = enemyBoard_.recieveShot(selectedCell_);

    // Столбцы A..J, строки 1..10.
    char column = static_cast<char>('A' + selectedCell_.col);
    std::string message = std::string(1, column) + std::to_string(selectedCell_.row + 1);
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
    if (enemyBoard_.allShipsSunk()) {
        message += " | All ships sunk!";
    }
    return message;
}

// -----------------------------------------------------------------
// Заголовок окна и консоль.
// -----------------------------------------------------------------
void GameWindow::showStatus(const std::string& message) {
    window_.setTitle("Sea Battle | LEFT: YOU | RIGHT: ENEMY | " + message
                     + " | Space: fire | R: reset");
    std::cout << message << '\n';
}

// -----------------------------------------------------------------
// Пропорции вида при изменении размера окна.
// -----------------------------------------------------------------
void GameWindow::updateWindowView() {
    sf::Vector2u size = window_.getSize();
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
    window_.setView(view);
}
