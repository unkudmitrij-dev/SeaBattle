#include "Game.h"
#include "HumanPlayer.h"
#include "ComputerPlayer.h"
#include "FleetPlacement.h"
#include "FleetVisuals.h"

#include <array>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <type_traits>
#include <utility>

static_assert(std::is_same_v<decltype(std::declval<const Player&>().board()), const Board&>);

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

std::array<CellState, 100> snapshot(const Board& board) {
    std::array<CellState, 100> cells{};
    for (int row = 0; row < BOARD_SIZE; ++row)
        for (int col = 0; col < BOARD_SIZE; ++col)
            cells[row * BOARD_SIZE + col] = board.cellAt({row, col});
    return cells;
}

Board fleet(Coordinate start) {
    Board board;
    require(board.placeShip(start, 2, Direction::Horizontal), "Place two-deck ship");
    require(board.placeShip({8, 8}, 1, Direction::Horizontal), "Place patrol");
    return board;
}

void reject(Game& game, Player& actor, Coordinate target,
            const Board& humanBoard, const Board& computerBoard) {
    const auto beforeHuman = snapshot(humanBoard);
    const auto beforeComputer = snapshot(computerBoard);
    const Player* turn = &game.currentPlayer();
    const Player* winner = game.winner();
    bool rejected = false;
    try {
        game.shoot(actor, target);
    } catch (const std::invalid_argument&) {
        rejected = true;
    } catch (const std::out_of_range&) {
        rejected = true;
    }
    require(rejected, "Invalid action accepted");
    require(beforeHuman == snapshot(humanBoard), "Rejected shot changed human board");
    require(beforeComputer == snapshot(computerBoard), "Rejected shot changed computer board");
    require(turn == &game.currentPlayer() && winner == game.winner(), "Rejected shot changed game state");
}

void turnsAndSharedBoards() {
    HumanPlayer human(fleet({2, 2}));
    ComputerPlayer computer(fleet({0, 0}));
    Game game(human, computer);
    // Так же, как BoardView: постоянные ссылки на поля игроков, без снимков для рисования.
    const Board& left = human.board();
    const Board& right = computer.board();
    const auto cachedShips = makeFleetVisuals(right);
    require(&game.currentPlayer() == &human && game.winner() == nullptr, "Human starts");
    reject(game, computer, {2, 2}, left, right);
    reject(game, human, {-1, 0}, left, right);
    reject(game, human, {10, 0}, left, right);

    // Внешняя цель обходит консольный chooseShot, даже если stdin закрыт.
    const auto inputState = std::cin.rdstate();
    std::cin.setstate(std::ios::eofbit);
    const auto hit = game.shoot(human, {0, 0});
    std::cin.clear(inputState);
    require(hit.outcome == ShotOutcome::Hit, "Human hit result");
    require(right.cellAt({0, 0}) == CellState::Hit && left.cellAt({2, 2}) == CellState::Ship,
            "Human must damage only computer board");
    require(&game.currentPlayer() == &human, "Hit must retain turn");
    reject(game, human, {0, 0}, left, right);
    require(game.shoot(human, {0, 1}).outcome == ShotOutcome::Sunk, "Sink two-deck ship");
    require(&game.currentPlayer() == &human && game.winner() == nullptr, "Non-final sink retains turn");
    require(right.cellAt({0, 0}) == CellState::Sunk && right.cellAt({0, 1}) == CellState::Sunk,
            "Cached visual must see all sunk decks through live board");
    require(cachedShips.size() == right.ships().size(), "Shots must not replace fleet visuals");
    reject(game, human, {0, 1}, left, right);
    require(game.shoot(human, {5, 5}).outcome == ShotOutcome::Miss, "Human miss");
    require(&game.currentPlayer() == &computer, "Miss transfers turn to computer");
    reject(game, human, {8, 8}, left, right);
    reject(game, computer, {-1, -1}, left, right);
    require(game.shoot(computer, {2, 2}).outcome == ShotOutcome::Hit, "Computer hit");
    require(left.cellAt({2, 2}) == CellState::Hit && &game.currentPlayer() == &computer,
            "Computer damages human and retains turn");
    require(game.shoot(computer, {5, 5}).outcome == ShotOutcome::Miss, "Computer miss");
    reject(game, human, {5, 5}, left, right);
    require(game.shoot(human, {8, 8}).outcome == ShotOutcome::Sunk, "Final sink");
    require(game.winner() == &human, "Human winner");
    reject(game, human, {9, 9}, left, right);
    reject(game, computer, {9, 9}, left, right);

    game.reset(fleet({4, 4}), fleet({6, 6}));
    require(&left == &human.board() && &right == &computer.board(), "Reset must keep board addresses");
    require(left.cellAt({2, 2}) == CellState::Empty && right.cellAt({0, 0}) == CellState::Empty,
            "Reset must clear old hits and placements");
    require(left.cellAt({4, 4}) == CellState::Ship && right.cellAt({6, 6}) == CellState::Ship,
            "Reset must replace fleets");
    require(game.winner() == nullptr && &game.currentPlayer() == &human, "Reset game status");
    require(game.shoot(human, {6, 6}).outcome == ShotOutcome::Hit, "Can play after reset");
}

void botKnowledgeAndReset() {
    HumanPlayer human(fleet({2, 2}));
    ComputerPlayer computer(fleet({0, 0}));
    Game game(human, computer);
    game.shoot(human, {5, 5});
    game.shoot(computer, {2, 2});
    game.shoot(computer, {2, 3});
    bool used[BOARD_SIZE][BOARD_SIZE]{};
    for (int i = 0; i < 88; ++i) {
        Coordinate target = computer.chooseShot();
        require(!used[target.row][target.col], "Bot repeated a shot");
        require(!(target.row >= 1 && target.row <= 3 && target.col >= 1 && target.col <= 4),
                "Game must notify bot about sunk ship surroundings");
        used[target.row][target.col] = true;
    }
    bool exhausted = false;
    try { computer.chooseShot(); } catch (const std::runtime_error&) { exhausted = true; }
    require(exhausted, "Expected 88 available cells after sinking a two-deck ship");

    game.reset(fleet({4, 4}), fleet({6, 6}));
    for (auto& row : used) for (bool& cell : row) cell = false;
    for (int i = 0; i < 100; ++i) {
        Coordinate target = computer.chooseShot();
        require(!used[target.row][target.col], "Bot reset must allow all 100 unique cells");
        used[target.row][target.col] = true;
    }
}

void botSearchesForSingleDecks() {
    ComputerPlayer bot(Board{});
    const ShipPlacement fleet[] = {
        {{0, 0}, 4, Direction::Horizontal}, {{0, 6}, 3, Direction::Horizontal},
        {{2, 0}, 3, Direction::Horizontal}, {{2, 5}, 2, Direction::Horizontal},
        {{4, 0}, 2, Direction::Horizontal}, {{4, 4}, 2, Direction::Horizontal}
    };
    Board opponent;
    for (const auto& ship : fleet) {
        require(opponent.placeShip(ship.start, ship.length, ship.direction), "Place test ship");
    }

    // У двух оставшихся клеток одинаковый вес. Ставим нечётную на выбранный rand() индекс.
    constexpr unsigned seed = 1701;
    std::srand(seed);
    const int evenColumn = std::rand() % 2 == 0 ? 2 : 0;
    require(opponent.placeShip({8, 1}, 1, Direction::Horizontal), "Place test patrol");
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            if (row != 8 || (col != 1 && col != evenColumn)) {
                const Coordinate cell{row, col};
                bot.onShotResult(cell, opponent.recieveShot(cell));
            }
        }
    }
    std::srand(seed);
    const Coordinate target = bot.chooseShot();
    require(target.row == 8 && target.col == 1, "Single-deck search must include odd cells");
}

void botFinishesAfterMiss() {
    const Coordinate axes[] = {{0, 1}, {1, 0}};
    for (const Coordinate axis : axes) {
        ComputerPlayer bot(Board{});
        const Coordinate first{4, 4};
        bot.onShotResult(first, {ShotOutcome::Hit, {}});
        bot.onShotResult({first.row - axis.col, first.col - axis.row}, {ShotOutcome::Miss, {}});
        bot.onShotResult({first.row + axis.col, first.col + axis.row}, {ShotOutcome::Miss, {}});

        const Coordinate second = bot.chooseShot();
        const Coordinate step{second.row - first.row, second.col - first.col};
        require(std::abs(step.row) == axis.row && std::abs(step.col) == axis.col,
                "First hit must be followed by an available orthogonal neighbor");
        bot.onShotResult(second, {ShotOutcome::Hit, {}});

        const Coordinate before{first.row - step.row, first.col - step.col};
        const Coordinate after{second.row + step.row, second.col + step.col};
        const Coordinate missed = bot.chooseShot();
        const bool missedBefore = missed.row == before.row && missed.col == before.col;
        require(missedBefore || (missed.row == after.row && missed.col == after.col),
                "Two hits must restrict targets to the ends of the ship");
        bot.onShotResult(missed, {ShotOutcome::Miss, {}});

        const Coordinate otherEnd = missedBefore ? after : before;
        const Coordinate next = bot.chooseShot();
        require(next.row == otherEnd.row && next.col == otherEnd.col,
                "Miss at one end must leave the other end as the next target");
    }
}

void computerVictory() {
    Board single;
    require(single.placeShip({0, 0}, 1, Direction::Horizontal), "Place single ship");
    HumanPlayer human(single);
    ComputerPlayer computer(single);
    Game game(human, computer);
    game.shoot(human, {9, 9});
    game.shoot(computer, {0, 0});
    require(game.winner() == &computer && human.board().allShipsSunk(), "Computer victory");
    reject(game, human, {0, 0}, human.board(), computer.board());
}

int main() {
    try {
        std::srand(1701);
        turnsAndSharedBoards();
        botKnowledgeAndReset();
        botSearchesForSingleDecks();
        botFinishesAfterMiss();
        computerVictory();
        std::cout << "PASS: shared boards, turn rules, rejected actions, winners, reset and bot knowledge\n";
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
