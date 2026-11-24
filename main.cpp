#include "ComputerPlayer.h"
#include "FleetPlacement.h"
#include "Game.h"

#include <cstdlib>
#include <ctime>
#include <exception>
#include <iostream>

int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    try {
        ComputerPlayer first(FleetPlacement::generateRandomBoard());
        ComputerPlayer second(FleetPlacement::generateRandomBoard());
        Game game(first, second);

        std::cout << "Играют два компьютера. У каждого полный флот.\n";
        game.start();

        std::cout << "Партия завершена.\n";
    } catch (const std::exception& error) {
        std::cout << error.what() << '\n';
        return 1;
    }
    return 0;
}
