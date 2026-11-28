#include "GameWindow.h"
#include "FleetPlacement.h"

#include <stdexcept>

// -----------------------------------------------------------------
// Игроки создаются до Game, окно и ресурсы — до отображений.
// srand() уже вызван в main() до создания GameWindow.
// -----------------------------------------------------------------
GameWindow::GameWindow(const std::filesystem::path& assets)
    : human_(FleetPlacement::generateRandomBoard()),
      computer_(FleetPlacement::generateRandomBoard()),
      game_(human_, computer_),
      selectedCell_({-1, -1}),
      window_(sf::VideoMode({1280, 720}),
              "Sea Battle - 10 ships | R: new fleet",
              sf::Style::Default, sf::State::Windowed,
              []() { sf::ContextSettings s; s.antiAliasingLevel = 4; return s; }()),
      shipResources_(assets),
      playerView_(shipResources_, {350.f, 200.f}, {60.f, 36.f}),
      enemyView_(shipResources_, {1050.f, 200.f}, {60.f, 36.f})
{
    updateWindowView();
    window_.setFramerateLimit(60);
    window_.setKeyRepeatEnabled(false);

    // Начальное кэширование списков кораблей.
    playerView_.updateFleet(human_.board());
    enemyView_.updateFleet(computer_.board());

    showStatus("Select a cell on the RIGHT");
}

// -----------------------------------------------------------------
// Основной цикл.
// -----------------------------------------------------------------
void GameWindow::run() {
    while (window_.isOpen()) {
        processEvents();

        if (!window_.isOpen()) {
            break;
        }
        updateComputerTurn();
        draw();
    }
}

// -----------------------------------------------------------------
// Обработка всех событий, накопившихся перед кадром.
// -----------------------------------------------------------------
void GameWindow::processEvents() {
    while (std::optional<sf::Event> event = window_.pollEvent()) {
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
        shootSelectedCell();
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
            selectedCell_ = {-1, -1};
        } else {
            selectedCell_ = clickedCell;
        }
    } else {
        // Клик по своему полю или фону снимает выбор.
        selectedCell_ = {-1, -1};
        showStatus("Select a cell on the RIGHT");
    }
}

// -----------------------------------------------------------------
// Создание новых флотов и обновление кэшированных списков.
// -----------------------------------------------------------------
void GameWindow::reset() {
    game_.reset(FleetPlacement::generateRandomBoard(),
                FleetPlacement::generateRandomBoard());
    computerShotClock_.restart();

    playerView_.updateFleet(human_.board());
    enemyView_.updateFleet(computer_.board());

    selectedCell_ = {-1, -1};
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

    const Board& playerBoard = human_.board();
    const Board& enemyBoard = computer_.board();

    // Своё поле: корабли видны всегда, выбор невозможен.
    playerView_.draw(window_, playerBoard, {-1, -1}, {-1, -1}, true);
    // Поле противника: видны отметки и потопленные корабли.
    enemyView_.draw(window_, enemyBoard, hoveredCell, selectedCell_, false);

    window_.display();
}

// Space передаёт выбранную цель в Game; HumanPlayer::chooseShot() здесь не нужен.
void GameWindow::shootSelectedCell() {
    if (game_.winner() != nullptr || &game_.currentPlayer() != &human_) {
        return;
    }
    if (!selectedCell_.IsInside()) {
        showStatus("Select a cell first");
        return;
    }

    try {
        ShotResult result = game_.shoot(human_, selectedCell_);
        computerShotClock_.restart();
        showShot(human_, selectedCell_, result);
    } catch (const std::invalid_argument& error) {
        showStatus(error.what());
    } catch (const std::out_of_range& error) {
        showStatus(error.what());
    }
}

void GameWindow::updateComputerTurn() {
    if (game_.winner() != nullptr || &game_.currentPlayer() != &computer_) {
        return;
    }
    // По одному выстрелу с интервалом: события и отрисовка не блокируются.
    if (computerShotClock_.getElapsedTime() < sf::seconds(0.45f)) {
        return;
    }
    Coordinate target = computer_.chooseShot();
    ShotResult result = game_.shoot(computer_, target);
    computerShotClock_.restart();
    showShot(computer_, target, result);
}

void GameWindow::showShot(const Player& attacker, Coordinate target,
                          const ShotResult& result) {
    std::string message = &attacker == &human_ ? "You: " : "Computer: ";
    message += static_cast<char>('A' + target.col);
    message += std::to_string(target.row + 1);
    switch (result.outcome) {
        case ShotOutcome::Miss:
            message += " - Miss";
            break;
        case ShotOutcome::Hit:
            message += " - Hit";
            break;
        case ShotOutcome::Sunk:
            message += " - Sunk";
            break;
    }
    showStatus(message);
}

void GameWindow::showStatus(const std::string& message) {
    std::string turn;
    if (game_.winner() != nullptr) {
        turn = game_.winner() == &human_ ? "YOU WIN" : "COMPUTER WINS";
    } else {
        turn = &game_.currentPlayer() == &human_ ? "Your turn" : "Computer's turn";
    }
    const std::string title = "Sea Battle | LEFT: YOU | RIGHT: ENEMY | " + turn
        + " | " + message + " | Space: fire | R: reset";
    // Сообщения об ошибках ядра содержат русский текст в UTF-8.
    window_.setTitle(sf::String::fromUtf8(title.begin(), title.end()));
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
