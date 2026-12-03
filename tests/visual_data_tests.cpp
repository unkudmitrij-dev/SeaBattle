#include "FleetVisuals.h"
#include "FleetPlacement.h"
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <type_traits>
#include <utility>

static_assert(std::is_same_v<decltype(std::declval<Board&>().ships()),
                             const std::vector<Ship>&>);

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

int main() {
    try {
        require(makeFleetVisuals(Board{}).empty(), "Empty board must have no visuals");
        bool sawHorizontal = false;
        bool sawVertical = false;
        for (unsigned seed = 0; seed < 1000; ++seed) {
            std::srand(seed);
            Board board = FleetPlacement::generateRandomBoard();
            const auto visuals = makeFleetVisuals(board);
            require(visuals.size() == 10, "Expected ten ship visuals");
            int types[5]{};
            int decks[BOARD_SIZE][BOARD_SIZE]{};
            for (const auto& visual : visuals) {
                ++types[static_cast<int>(visual.type)];
                const ShipPlacement& placement = visual.placement;
                if (placement.length > 1) {
                    sawHorizontal |= placement.direction == Direction::Horizontal;
                    sawVertical |= placement.direction == Direction::Vertical;
                }
                for (int i = 0; i < placement.length; ++i) {
                    Coordinate cell = placement.start;
                    if (placement.direction == Direction::Horizontal) cell.col += i;
                    else cell.row += i;
                    require(cell.IsInside(), "Visual extends outside board");
                    require(++decks[cell.row][cell.col] == 1, "Visual decks overlap");
                    require(board.cellAt(cell) == CellState::Ship, "Visual has no model deck");
                }
            }
            const int expected[] = {4, 3, 1, 1, 1};
            for (int i = 0; i < 5; ++i) require(types[i] == expected[i], "Wrong visual composition");
            int totalDecks = 0;
            for (int row = 0; row < BOARD_SIZE; ++row) {
                for (int col = 0; col < BOARD_SIZE; ++col) {
                    require((decks[row][col] == 1) ==
                        (board.cellAt({row, col}) == CellState::Ship), "Model/visual mismatch");
                    totalDecks += decks[row][col];
                }
            }
            require(totalDecks == 20, "Expected twenty decks");
            // Повторное построение и попадание не меняют внешний вид подлодки.
            const auto same = makeFleetVisuals(board);
            const Coordinate target = board.ships().front().cells().front();
            board.receiveShot(target);
            const auto afterShot = makeFleetVisuals(board);
            for (std::size_t i = 0; i < visuals.size(); ++i) {
                require(same[i].type == visuals[i].type &&
                        afterShot[i].type == visuals[i].type &&
                        afterShot[i].placement.start.row == visuals[i].placement.start.row &&
                        afterShot[i].placement.start.col == visuals[i].placement.start.col,
                        "Visual identity/order changed without placement change");
            }
        }
        require(sawHorizontal && sawVertical, "Both directions must be covered");
        // Порядок рисования не должен зависеть от порядка добавления в Board.
        Board overlap;
        require(overlap.placeShip({2, 2}, 1, Direction::Horizontal), "Fixture near ship");
        require(overlap.placeShip({0, 0}, 4, Direction::Horizontal), "Fixture far ship");
        const auto ordered = makeFleetVisuals(overlap);
        require(ordered.front().placement.length == 4 && ordered.back().placement.length == 1,
                "Far ship must be drawn before near ship");
        std::cout << "PASS: 1000 fleets, 10000 visuals, 20000 decks; one submarine; both directions\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
