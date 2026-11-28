#pragma once

#include "Board.h"
#include <vector>

// Тип картинки. В игровой модели и крейсер, и подлодка имеют длину 3.
// Порядок значений совпадает с таблицами в ShipResources.cpp и BoardView.cpp.
enum class ShipVisualType {
    Patrol,
    Destroyer,
    Cruiser,
    Submarine,
    Battleship
};

// Данные, которые нужны для изображения одного корабля.
// Это не новый игровой корабль: здоровье и выстрелы остаются в Board/Ship.
struct ShipVisual {
    Coordinate start;
    int length;
    Direction direction;
    ShipVisualType type;

    Coordinate lastCell() const;
};

// vector — список кораблей. Возвращаем их в порядке рисования.
// const Board& — читаем существующее поле, не копируем и не изменяем его.
std::vector<ShipVisual> makeFleetVisuals(const Board& board);
