#pragma once

#include "Game.h"
#include "HumanPlayer.h"
#include "ComputerPlayer.h"
#include "BoardView.h"

#include <filesystem>
#include <optional>
#include <string>

// Владеет игроками, партией и окном; поля принадлежат игрокам.
// Обрабатывает события, рисует кадры и управляет выбором клетки.
class GameWindow {
public:
    explicit GameWindow(const std::filesystem::path& assets);

    // Основной цикл: работает, пока окно открыто.
    void run();

private:
    enum class Mode { Placement, Battle };

    // --- Игровое состояние ---
    HumanPlayer human_;
    ComputerPlayer computer_;
    Game game_;
    Mode mode_ = Mode::Placement;
    Direction placementDirection_ = Direction::Horizontal;
    Coordinate selectedCell_;
    sf::Clock computerShotClock_;

    // --- Графика ---
    sf::RenderWindow window_;
    std::optional<sf::Vector2i> mousePixel_;
    ShipResources shipResources_;
    BoardView playerView_;
    BoardView enemyView_;

    // --- Расстановка ---
    void beginPlacement();
    void startBattle();
    void handlePlacementKey(sf::Keyboard::Scancode key);
    std::optional<ShipPlacement> placementAt(sf::Vector2f position) const;
    void placeShipAt(sf::Vector2f position);
    void updatePlacementView();

    // --- Обработка событий ---
    void processEvents();
    void handleKey(const sf::Event::KeyPressed& key); //keypressed - нажатие клавиши
    void handleClick(const sf::Event::MouseButtonPressed& click);
    void selectTargetAt(sf::Vector2f position);

    // --- Вспомогательное ---
    void draw();//нарисовать один кадр
    void updateComputerTurn();
    void showShot(const Player& attacker, Coordinate target, const ShotResult& result);
    void showStatus(const std::string& message);
    void updateWindowView();
    void shootSelectedCell();
};
