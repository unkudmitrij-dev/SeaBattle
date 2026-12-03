#include "GameWindow.h"
#include "FleetPlacement.h"

#include <stdexcept>

static sf::ContextSettings makeWindowSettings() {
    sf::ContextSettings settings;
    settings.antiAliasingLevel = 4;
    return settings;
}

// -----------------------------------------------------------------
// Игроки создаются до Game, окно и ресурсы — до отображений.
// srand() уже вызван в main() до создания GameWindow.
// -----------------------------------------------------------------
GameWindow::GameWindow(const std::filesystem::path& assets)
    : human_(Board{}),
      computer_(Board{}),
      game_(human_, computer_),
      selectedCell_({-1, -1}),
      window_(sf::VideoMode({1280, 720}),
              "Sea Battle",
              sf::Style::Default, sf::State::Windowed,
              makeWindowSettings()),
      shipResources_(assets),
      playerView_(shipResources_, {350.f, 200.f}, {60.f, 36.f}),
      enemyView_(shipResources_, {1050.f, 200.f}, {60.f, 36.f})
{
    updateWindowView();
    window_.setFramerateLimit(60);
    window_.setKeyRepeatEnabled(false);
    mousePixel_ = sf::Mouse::getPosition(window_);

    updatePlacementView();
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
        if (mode_ == Mode::Battle) {
            updateComputerTurn();
        }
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

        if (const auto* move = event->getIf<sf::Event::MouseMoved>()) {
            mousePixel_ = move->position;
        } else if (event->is<sf::Event::MouseLeft>()) {
            mousePixel_.reset();
        }

        const sf::Event::KeyPressed* key = event->getIf<sf::Event::KeyPressed>();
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
    using Key = sf::Keyboard::Scancode;
    if (mode_ == Mode::Placement) {
        handlePlacementKey(key.scancode);
    } else if (key.scancode == Key::R) {
        beginPlacement();
    } else if (key.scancode == Key::Space) {
        shootSelectedCell();
    }
}

void GameWindow::handlePlacementKey(sf::Keyboard::Scancode key) {
    using Key = sf::Keyboard::Scancode;
    switch (key) {
        case Key::Q:
            placementDirection_ = placementDirection_ == Direction::Horizontal
                ? Direction::Vertical : Direction::Horizontal;
            break;
        case Key::Backspace:
            if (human_.board().removeLastShip()) {
                updatePlacementView();
            }
            break;
        case Key::R:
            human_.board() = FleetPlacement::generateRandomBoard();
            updatePlacementView();
            break;
        case Key::L:
            try {
                human_.board() = FleetPlacement::loadFromFile("fleet.txt");
            } catch (const std::exception& error) {
                showStatus(error.what());
                return;
            }
            updatePlacementView();
            break;
        case Key::Enter:
            startBattle();
            break;
        default:
            break;
    }
}

std::optional<ShipPlacement> GameWindow::placementAt(sf::Vector2f position) const {
    const auto count = human_.board().ships().size();
    const Coordinate start = playerView_.cellAtPosition(position);
    if (!start.IsInside() || count == FleetPlacement::standardLengths.size()) {
        return std::nullopt;
    }
    return ShipPlacement{start, FleetPlacement::standardLengths[count], placementDirection_};
}

void GameWindow::placeShipAt(sf::Vector2f position) {
    const auto placement = placementAt(position);
    if (placement &&
        human_.board().placeShip(placement->start, placement->length, placement->direction)) {
        updatePlacementView();
    }
}

// -----------------------------------------------------------------
// Обработка клика мыши.
// -----------------------------------------------------------------
void GameWindow::handleClick(const sf::Event::MouseButtonPressed& click) {
    mousePixel_ = click.position;
    if (click.button != sf::Mouse::Button::Left) {
        return;
    }

    const sf::Vector2f position = window_.mapPixelToCoords(click.position);
    if (mode_ == Mode::Placement) {
        placeShipAt(position);
    } else {
        selectTargetAt(position);
    }
}

void GameWindow::selectTargetAt(sf::Vector2f position) {
    const Coordinate clickedCell = enemyView_.cellAtPosition(position);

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
// Начало расстановки и переход к бою.
// -----------------------------------------------------------------
void GameWindow::beginPlacement() {
    mode_ = Mode::Placement;
    placementDirection_ = Direction::Horizontal;
    selectedCell_ = {-1, -1};
    game_.reset(Board{}, Board{});
    enemyView_.updateFleet(computer_.board());
    updatePlacementView();
}

void GameWindow::startBattle() {
    // Ручная и случайная расстановки используют один порядок длин.
    if (human_.board().ships().size() != FleetPlacement::standardLengths.size()) {
        return;
    }

    game_.reset(human_.board(), FleetPlacement::generateRandomBoard());
    enemyView_.updateFleet(computer_.board());
    selectedCell_ = {-1, -1};
    computerShotClock_.restart();
    mode_ = Mode::Battle;
    showStatus("Select a cell on the RIGHT");
}

void GameWindow::updatePlacementView() {
    const Board& board = human_.board();
    playerView_.updateFleet(board);

    const auto count = board.ships().size();
    const auto total = FleetPlacement::standardLengths.size();
    std::string title;
    if (count == total) {
        title += "Флот готов · Enter — начать бой";
    } else {
        constexpr const char* shipNames[] = {
            "однопалубный", "двухпалубный", "трёхпалубный", "четырёхпалубный"
        };
        title += "Поставь ";
        title += shipNames[FleetPlacement::standardLengths[count] - 1];
        title += " · " + std::to_string(count) + "/" + std::to_string(total);
        title += " | Q — повернуть";
    }
    title += " | Backspace — отменить | R — случайный флот";
    showStatus(title);
}

// -----------------------------------------------------------------
// Наведение и рисование одного кадра.
// -----------------------------------------------------------------
void GameWindow::draw() {
    window_.clear(sf::Color(70, 125, 155));

    const Board& playerBoard = human_.board();
    const Board& enemyBoard = computer_.board();

    constexpr Coordinate noCell{-1, -1};
    playerView_.draw(window_, playerBoard, noCell, noCell);
    Coordinate hoveredCell = noCell;
    if (mousePixel_) {
        const sf::Vector2f mousePosition = window_.mapPixelToCoords(*mousePixel_);
        if (mode_ == Mode::Battle) {
            hoveredCell = enemyView_.cellAtPosition(mousePosition);
        } else if (const auto placement = placementAt(mousePosition)) {
            playerView_.drawPlacementPreview(window_, *placement, playerBoard.canPlaceShip(
                placement->start, placement->length, placement->direction));
        }
    }
    enemyView_.draw(window_, enemyBoard, hoveredCell, selectedCell_, game_.winner() == &computer_);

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

void GameWindow::showShot(const Player& attacker,
                          Coordinate target,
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
    if (mode_ == Mode::Placement) {
        const std::string title = "Sea Battle | L — загрузить расстановку | " + message;
        window_.setTitle(sf::String::fromUtf8(title.begin(), title.end()));
        return;
    }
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
