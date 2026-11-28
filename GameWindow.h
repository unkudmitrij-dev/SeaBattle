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
    // --- Игровое состояние ---
    HumanPlayer human_;
    ComputerPlayer computer_;
    Game game_;
    Coordinate selectedCell_;
    sf::Clock computerShotClock_;

    // --- Графика ---
    sf::RenderWindow window_;
    ShipResources shipResources_;
    BoardView playerView_;
    BoardView enemyView_;

    // --- Создание новых флотов и обновление отображений ---
    void reset();

    // --- Обработка событий ---
    void processEvents();
    void handleKey(const sf::Event::KeyPressed& key); //keypressed - нажатие клавиши
    void handleClick(const sf::Event::MouseButtonPressed& click);

    // --- Вспомогательное ---
    void draw();
    void updateComputerTurn();
    void showShot(const Player& attacker, Coordinate target, const ShotResult& result);
    void showStatus(const std::string& message);
    void updateWindowView();
    void shootSelectedCell();
};
