#pragma once

#include "Board.h"
#include "BoardView.h"
#include "InputTrace.h"

#include <filesystem>
#include <optional>
#include <string>

// Владеет окном SFML, двумя полями и двумя отображениями.
// Обрабатывает события, рисует кадры и управляет выбором клетки.
class GameWindow {
public:
    explicit GameWindow(const std::filesystem::path& assets);

    // Основной цикл: работает, пока окно открыто.
    void run();

private:
    // --- Игровое состояние ---
    Board playerBoard_;
    Board enemyBoard_;
    Coordinate selectedCell_;

    // --- Графика ---
    sf::RenderWindow window_;
    ShipResources shipResources_;
    BoardView playerView_;
    BoardView enemyView_;

    // --- Диагностика ---
    InputTrace trace_;
    unsigned long long frameNumber_;

    // --- Создание новых флотов и обновление отображений ---
    void reset();

    // --- Обработка событий ---
    void processEvents();
    void handleKey(const sf::Event::KeyPressed& key);
    void handleClick(const sf::Event::MouseButtonPressed& click);

    // --- Выбор клетки с записью перехода ---
    void setSelection(Coordinate newSelection, const std::string& reason);

    // --- Вспомогательное ---
    void draw();
    void showStatus(const std::string& message);
    void updateWindowView();
    std::string shootSelectedCell();
};
