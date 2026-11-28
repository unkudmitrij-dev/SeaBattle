#pragma once

// Диагностика ввода: записывает события мыши и переходы выбора.
// При SEABATTLE_INPUT_TRACE=1 печатает подробности; иначе молчит.
// Файл отсутствовал в репозитории; это восстановленная заглушка,
// реализующая тот же интерфейс, который использует visual_main.cpp.

#include "BoardView.h"

#include <cstdlib>
#include <iostream>
#include <string>

class InputTrace {
public:
    explicit InputTrace(bool /* initialFocus */) {
        const char* env = std::getenv("SEABATTLE_INPUT_TRACE");
        enabled_ = env != nullptr && std::string(env) == "1";
    }

    // Вызывается для каждого SFML-события; в отключённом режиме не делает ничего.
    void event(const sf::Event& /* event */, unsigned long long /* frame */,
               const sf::RenderWindow& /* window */,
               const BoardView& /* enemyView */) {
        // Подробный вывод нужен только при включённой диагностике.
    }

    // Вызывается перед отрисовкой кадра.
    void draw(unsigned long long /* frame */, Coordinate /* selected */) {
        // Подробный вывод нужен только при включённой диагностике.
    }

    // Записывает переход выбора: какая клетка была, какая стала, причина.
    void transition(unsigned long long frame, Coordinate from, Coordinate to,
                    const std::string& reason) {
        if (!enabled_) {
            return;
        }
        std::cout << "[trace:" << frame << "] " << reason
                  << "  (" << from.row << "," << from.col << ")"
                  << " -> (" << to.row << "," << to.col << ")\n";
    }

private:
    bool enabled_ = false;
};
