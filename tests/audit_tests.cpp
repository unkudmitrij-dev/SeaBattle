#include "Board.h"
#include "ComputerPlayer.h"
#include "FleetPlacement.h"
#include "Game.h"
#include "HumanPlayer.h"
#include "Ship.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
struct Failure : std::runtime_error { using std::runtime_error::runtime_error; };
#define CHECK(...) do { if (!(__VA_ARGS__)) throw Failure(std::string(__func__) + ":" + std::to_string(__LINE__) + ": " + #__VA_ARGS__); } while (false)

template<class Exception, class F> void throws(F action) {
    bool caught = false;
    try { action(); } catch (const Exception&) { caught = true; }
    CHECK(caught);
}
bool same(Coordinate a, Coordinate b) { return a.row == b.row && a.col == b.col; }
int key(Coordinate c) { return c.row * BOARD_SIZE + c.col; }
Coordinate coord(int k) { return {k / BOARD_SIZE, k % BOARD_SIZE}; }
std::set<int> keys(const std::vector<Coordinate>& cells) {
    std::set<int> result;
    for (auto cell : cells) { CHECK(cell.IsInside()); CHECK(result.insert(key(cell)).second); }
    return result;
}
using Grid = std::array<CellState, BOARD_SIZE * BOARD_SIZE>;
Grid snapshot(const Board& board) {
    Grid result{};
    for (int i = 0; i < 100; ++i) result[i] = board.cellAt(coord(i));
    return result;
}
Board boardWith(std::initializer_list<ShipPlacement> fleet) {
    Board board;
    for (const auto& p : fleet) CHECK(board.placeShip(p.start, p.length, p.direction));
    return board;
}
constexpr auto H = Direction::Horizontal;
constexpr auto V = Direction::Vertical;

// Restore the process streams even when a check throws. No application changes.
struct Console {
    std::istringstream input;
    std::ostringstream output;
    std::streambuf* oldIn;
    std::streambuf* oldOut;
    std::ios::iostate oldState;
    explicit Console(const std::string& text = "") : input(text), oldState(std::cin.rdstate()) {
        oldIn = std::cin.rdbuf(input.rdbuf());
        oldOut = std::cout.rdbuf(output.rdbuf());
        std::cin.clear();
    }
    ~Console() {
        std::cin.rdbuf(oldIn);
        std::cin.clear(oldState);
        std::cout.rdbuf(oldOut);
    }
};
struct Event { Coordinate target; ShotResult result; };
class Scripted : public Player {
public:
    std::vector<Coordinate> shots;
    std::vector<Event> feedback;
    std::vector<int>& order;
    int id;
    std::size_t calls = 0;
    Scripted(const Board& b, std::vector<Coordinate> s, std::vector<int>& o, int n)
        : Player(b), shots(std::move(s)), order(o), id(n) {}
    Coordinate chooseShot() override {
        CHECK(calls < shots.size());
        order.push_back(id);
        const auto result = shots[calls++];
        if (result.row == -99) throw std::invalid_argument("scripted invalid input");
        return result;
    }
    void onShotResult(Coordinate c, const ShotResult& r) override { feedback.push_back({c, r}); }
};
void checkEvent(const Event& event, Coordinate c, ShotOutcome outcome, const std::set<int>& sunk = {}) {
    CHECK(same(event.target, c));
    CHECK(event.result.outcome == outcome);
    CHECK(keys(event.result.sunkCells) == sunk);
}

void coordinates() {
    CHECK(same(parseCoordinate("A1"), {0, 0}));
    CHECK(same(parseCoordinate("J10"), {9, 9}));
    CHECK(same(parseCoordinate("b5"), {4, 1}));
    for (const auto* s : {"", "A0", "A11", "K1", "5A", "B5x", "A-1", "A+1", " A1", "A1 ", "A 1", "A01", "A001", "A10x", "AA1", "A1\n"})
        throws<std::invalid_argument>([&] { parseCoordinate(s); });
}
void bounds() {
    Board b;
    for (auto c : {Coordinate{0, 0}, Coordinate{9, 9}}) { CHECK(c.IsInside()); CHECK(b.cellAt(c) == CellState::Empty); }
    for (auto c : {Coordinate{-1, 0}, Coordinate{10, 0}, Coordinate{0, -1}, Coordinate{0, 10}}) {
        CHECK(!c.IsInside());
        CHECK(!b.fitsOnBoard(c, 1, H));
        throws<std::out_of_range>([&] { b.cellAt(c); });
    }
    for (auto d : {H, V}) {
        CHECK(!b.fitsOnBoard({0, 0}, 0, d));
        CHECK(!b.fitsOnBoard({0, 0}, 5, d));
        CHECK(!b.placeShip({0, 0}, 0, d));
        CHECK(!b.placeShip({0, 0}, 5, d));
    }
    CHECK(b.fitsOnBoard({9, 6}, 4, H));
    CHECK(!b.fitsOnBoard({9, 7}, 4, H));
    CHECK(b.fitsOnBoard({6, 9}, 4, V));
    CHECK(!b.fitsOnBoard({7, 9}, 4, V));
    CHECK(b.placeShip({9, 6}, 4, H));
    CHECK(!b.placeShip({0, 7}, 4, H));
    Board vertical;
    CHECK(vertical.placeShip({6, 9}, 4, V));
}
void ship() {
    Ship s({{1, 1}, {1, 2}});
    CHECK(s.length() == 2 && !s.isSunk());
    CHECK(s.contains({1, 1}) && !s.contains({0, 0}));
    CHECK(!s.hit({0, 0}) && !s.isSunk());
    CHECK(s.hit({1, 1}) && !s.isSunk());
    CHECK(!s.hit({1, 1}) && !s.isSunk());
    CHECK(s.hit({1, 2}) && s.isSunk());
    CHECK(!s.hit({1, 2}) && s.isSunk());
    CHECK(keys(s.cells()) == std::set<int>({11, 12}));
    Ship single({{9, 9}});
    CHECK(single.length() == 1 && single.hit({9, 9}) && single.isSunk());
    Ship empty({});
    CHECK(empty.length() == 0 && empty.cells().empty() && !empty.isSunk());
    CHECK(!empty.contains({0, 0}) && !empty.hit({0, 0}));
}
void placement() {
    for (auto d : {H, V}) {
        Board b = boardWith({{{3, 3}, 4, d}});
        const auto before = snapshot(b);
        for (int i = 0; i < 4; ++i) {
            Coordinate deck{3 + (d == V ? i : 0), 3 + (d == H ? i : 0)};
            CHECK(b.cellAt(deck) == CellState::Ship);
            for (int dr = -1; dr <= 1; ++dr) for (int dc = -1; dc <= 1; ++dc) {
                CHECK(!b.canPlaceShip({deck.row + dr, deck.col + dc}, 1, H));
                CHECK(!b.placeShip({deck.row + dr, deck.col + dc}, 1, H));
                CHECK(snapshot(b) == before);
            }
        }
        CHECK(b.placeShip(d == H ? Coordinate{5, 3} : Coordinate{3, 5}, 4, d));
        CHECK(b.placeShip(d == H ? Coordinate{3, 8} : Coordinate{8, 3}, 1, H));
        // The collision lies beside the candidate's first/last deck.
        for (int end : {0, 3}) for (int side : {-1, 1}) {
            Board reverse;
            Coordinate obstacle = d == H ? Coordinate{3 + side, 3 + end} : Coordinate{3 + end, 3 + side};
            CHECK(reverse.placeShip(obstacle, 1, H));
            const auto saved = snapshot(reverse);
            CHECK(!reverse.placeShip({3, 3}, 4, d));
            CHECK(snapshot(reverse) == saved);
        }
    }
}
void composition() {
    std::vector<ShipPlacement> fleet;
    for (int n : {4, 3, 3, 2, 2, 2, 1, 1, 1, 1}) fleet.push_back({{0, 0}, n, H});
    CHECK(FleetPlacement::hasStandardComposition(fleet));
    auto missing = fleet; missing.pop_back();
    CHECK(!FleetPlacement::hasStandardComposition(missing));
    auto extra = fleet; extra.push_back({{0, 0}, 1, H});
    CHECK(!FleetPlacement::hasStandardComposition(extra));
    for (std::size_t i = 0; i < fleet.size(); ++i) {
        auto wrong = fleet; wrong[i].length = fleet[i].length % 4 + 1;
        CHECK(!FleetPlacement::hasStandardComposition(wrong));
    }
    for (int n : {-1, 0, 5}) { auto wrong = fleet; wrong[0].length = n; CHECK(!FleetPlacement::hasStandardComposition(wrong)); }
    CHECK(!FleetPlacement::hasStandardComposition({}));
}
void shots() {
    Board b = boardWith({{{1, 1}, 3, H}, {{5, 5}, 1, V}});
    auto miss = b.receiveShot({0, 0});
    CHECK(miss.outcome == ShotOutcome::Miss && miss.sunkCells.empty());
    CHECK(b.cellAt({0, 0}) == CellState::Miss);
    for (auto c : {Coordinate{1, 2}, Coordinate{1, 1}}) {
        auto r = b.receiveShot(c);
        CHECK(r.outcome == ShotOutcome::Hit && r.sunkCells.empty());
        CHECK(b.cellAt(c) == CellState::Hit);
    }
    auto sunk = b.receiveShot({1, 3});
    CHECK(sunk.outcome == ShotOutcome::Sunk);
    CHECK(keys(sunk.sunkCells) == std::set<int>({11, 12, 13}));
    for (auto c : sunk.sunkCells) CHECK(b.cellAt(c) == CellState::Sunk);
    auto second = b.receiveShot({5, 5}); // Also exercises the search beyond the first ship.
    CHECK(second.outcome == ShotOutcome::Sunk && keys(second.sunkCells) == std::set<int>({55}));
}
void invalidShots() {
    Board b = boardWith({{{1, 1}, 2, H}});
    b.receiveShot({0, 0}); b.receiveShot({1, 1});
    for (auto c : {Coordinate{0, 0}, Coordinate{1, 1}}) {
        const auto saved = snapshot(b);
        throws<std::invalid_argument>([&] { b.receiveShot(c); });
        CHECK(snapshot(b) == saved);
    }
    for (auto c : {Coordinate{-1, 0}, Coordinate{10, 0}, Coordinate{0, -1}, Coordinate{0, 10}}) {
        const auto saved = snapshot(b);
        throws<std::out_of_range>([&] { b.receiveShot(c); });
        CHECK(snapshot(b) == saved);
    }
    CHECK(!b.allShipsSunk());
    CHECK(b.receiveShot({1, 2}).outcome == ShotOutcome::Sunk);
    for (auto c : {Coordinate{1, 1}, Coordinate{1, 2}}) {
        const auto saved = snapshot(b);
        throws<std::invalid_argument>([&] { b.receiveShot(c); });
        CHECK(snapshot(b) == saved && b.allShipsSunk());
    }
}
void victory() {
    CHECK(!Board{}.allShipsSunk());
    Board b = boardWith({{{0, 0}, 1, H}, {{9, 9}, 1, H}});
    CHECK(!b.allShipsSunk()); b.receiveShot({0, 0});
    CHECK(!b.allShipsSunk()); b.receiveShot({9, 9}); CHECK(b.allShipsSunk());
}
void copyPlayer() {
    static_assert(std::is_abstract_v<Player>);
    static_assert(std::has_virtual_destructor_v<Player>);
    static_assert(std::is_same_v<decltype(std::declval<const Player&>().board()), const Board&>);
    Board original = boardWith({{{0, 0}, 2, H}});
    Board copy = original;
    copy.receiveShot({0, 0});
    CHECK(original.cellAt({0, 0}) == CellState::Ship);
    CHECK(original.receiveShot({0, 1}).outcome == ShotOutcome::Hit);
    CHECK(copy.cellAt({0, 1}) == CellState::Ship);
    CHECK(copy.receiveShot({0, 1}).outcome == ShotOutcome::Sunk);
    CHECK(!original.allShipsSunk());
    Board pristine = boardWith({{{0, 0}, 2, H}});
    std::vector<int> order;
    Scripted a(pristine, {{4, 4}}, order, 1), b(pristine, {}, order, 2);
    a.board().receiveShot({0, 0});
    CHECK(b.board().cellAt({0, 0}) == CellState::Ship && pristine.cellAt({0, 0}) == CellState::Ship);
    CHECK(b.board().receiveShot({0, 1}).outcome == ShotOutcome::Hit);
    CHECK(a.board().cellAt({0, 1}) == CellState::Ship);
    CHECK(a.board().receiveShot({0, 1}).outcome == ShotOutcome::Sunk);
    CHECK(!b.board().allShipsSunk() && !pristine.allShipsSunk());
    const Player& constPlayer = a;
    CHECK(&constPlayer.board() == &a.board());
    Player& base = a;
    CHECK(same(base.chooseShot(), {4, 4}));
    base.onShotResult({4, 4}, {ShotOutcome::Miss, {}});
    CHECK(a.feedback.size() == 1);
    // The default, empty base implementation is callable as well.
    a.Player::onShotResult({4, 4}, {ShotOutcome::Miss, {}});
}
void humanInput() {
    Console console("\nK1\nB5x\nb5\n");
    HumanPlayer human(Board{});
    Player& base = human;
    CHECK(same(base.chooseShot(), {4, 1}));
    const auto output = console.output.str();
    std::size_t prompts = 0, pos = 0;
    const std::string prompt = "Клетка для выстрела:";
    while ((pos = output.find(prompt, pos)) != std::string::npos) { ++prompts; pos += prompt.size(); }
    CHECK(prompts == 4);
}
void humanEof() {
    for (const auto* input : {"", "wrong\n"}) {
        Console console(input);
        HumanPlayer human(Board{});
        throws<std::runtime_error>([&] { human.chooseShot(); });
    }
}

// Independent four-neighbor connected components, NOT Board::canPlaceShip().
void validateFleet(const Board& board) {
    const auto grid = snapshot(board);
    std::array<int, 100> component;
    component.fill(-1);
    std::vector<std::set<int>> ships;
    for (int start = 0; start < 100; ++start) {
        CHECK(grid[start] == CellState::Empty || grid[start] == CellState::Ship);
        if (grid[start] != CellState::Ship || component[start] != -1) continue;
        const int id = static_cast<int>(ships.size());
        std::set<int> cells;
        std::vector<int> queue{start};
        component[start] = id;
        for (std::size_t next = 0; next < queue.size(); ++next) {
            const int k = queue[next]; cells.insert(k);
            const auto c = coord(k);
            for (auto step : {Coordinate{-1, 0}, Coordinate{1, 0}, Coordinate{0, -1}, Coordinate{0, 1}}) {
                Coordinate n{c.row + step.row, c.col + step.col};
                if (n.IsInside() && grid[key(n)] == CellState::Ship && component[key(n)] == -1) {
                    component[key(n)] = id; queue.push_back(key(n));
                }
            }
        }
        ships.push_back(cells);
    }
    CHECK(ships.size() == 10);
    std::vector<int> lengths;
    int decks = 0;
    Board copy = board;
    for (const auto& cells : ships) {
        const auto first = coord(*cells.begin());
        bool sameRow = true, sameCol = true;
        for (int k : cells) {
            sameRow = sameRow && coord(k).row == first.row;
            sameCol = sameCol && coord(k).col == first.col;
        }
        CHECK(sameRow || sameCol);
        lengths.push_back(static_cast<int>(cells.size())); decks += static_cast<int>(cells.size());
        int shotCount = 0;
        for (int k : cells) {
            const auto c = coord(k);
            for (int dr = -1; dr <= 1; ++dr) for (int dc = -1; dc <= 1; ++dc) {
                Coordinate n{c.row + dr, c.col + dc};
                if (n.IsInside() && grid[key(n)] == CellState::Ship) CHECK(component[k] == component[key(n)]);
            }
            const auto result = copy.receiveShot(c);
            if (++shotCount == static_cast<int>(cells.size())) {
                CHECK(result.outcome == ShotOutcome::Sunk);
                CHECK(keys(result.sunkCells) == cells);
                for (int deck : cells) CHECK(copy.cellAt(coord(deck)) == CellState::Sunk);
            } else CHECK(result.outcome == ShotOutcome::Hit && result.sunkCells.empty());
        }
    }
    std::sort(lengths.begin(), lengths.end());
    CHECK(lengths == std::vector<int>({1, 1, 1, 1, 2, 2, 2, 3, 3, 4}));
    CHECK(decks == 20 && copy.allShipsSunk());
    CHECK(snapshot(board) == grid);
}
void randomFleet() {
    for (unsigned seed = 0; seed < 1000; ++seed) {
        std::srand(seed);
        try { validateFleet(FleetPlacement::generateRandomBoard()); }
        catch (const std::exception& e) { throw Failure("seed=" + std::to_string(seed) + ": " + e.what()); }
    }
    std::cout << "Validated 1000 fleets, seeds 0..999\n";
}
void gameScript() {
    Console console;
    std::vector<int> order;
    Scripted a(boardWith({{{3, 3}, 2, H}}), {{0, 0}, {1, 1}, {1, 2}}, order, 1);
    Scripted b(boardWith({{{1, 1}, 2, H}}), {{3, 3}, {3, 3}, {9, 9}}, order, 2);
    Game(a, b).start();
    CHECK(order == std::vector<int>({1, 2, 2, 2, 1, 1}));
    CHECK(a.calls == 3 && b.calls == 3);
    CHECK(a.feedback.size() == 3 && b.feedback.size() == 2);
    checkEvent(a.feedback[0], {0, 0}, ShotOutcome::Miss);
    checkEvent(b.feedback[0], {3, 3}, ShotOutcome::Hit);
    checkEvent(b.feedback[1], {9, 9}, ShotOutcome::Miss);
    checkEvent(a.feedback[1], {1, 1}, ShotOutcome::Hit);
    checkEvent(a.feedback[2], {1, 2}, ShotOutcome::Sunk, {11, 12});
    CHECK(b.board().allShipsSunk() && !a.board().allShipsSunk());
    CHECK(console.output.str().find("Победил игрок 1!") != std::string::npos);
}
void gameSunkTurn() {
    Console console;
    std::vector<int> order;
    Scripted a(boardWith({{{9, 9}, 1, H}}), {{1, 1}, {1, 1}, {5, 5}}, order, 1);
    Scripted b(boardWith({{{1, 1}, 1, H}, {{5, 5}, 1, H}}), {}, order, 2);
    Game(a, b).start();
    CHECK(order == std::vector<int>({1, 1, 1}));
    CHECK(a.feedback.size() == 2 && b.feedback.empty() && b.calls == 0);
    checkEvent(a.feedback[0], {1, 1}, ShotOutcome::Sunk, {11});
    checkEvent(a.feedback[1], {5, 5}, ShotOutcome::Sunk, {55});
    CHECK(b.board().allShipsSunk());
}
void gameSecondWins() {
    Console console;
    std::vector<int> order;
    Scripted a(boardWith({{{3, 3}, 2, H}}), {{0, 0}}, order, 1);
    Scripted b(boardWith({{{1, 1}, 2, H}}), {{3, 3}, {3, 4}}, order, 2);
    Game(a, b).start();
    CHECK(order == std::vector<int>({1, 2, 2}));
    CHECK(a.feedback.size() == 1 && b.feedback.size() == 2);
    checkEvent(a.feedback[0], {0, 0}, ShotOutcome::Miss);
    checkEvent(b.feedback[0], {3, 3}, ShotOutcome::Hit);
    checkEvent(b.feedback[1], {3, 4}, ShotOutcome::Sunk, {33, 34});
    CHECK(a.board().allShipsSunk() && !b.board().allShipsSunk());
    CHECK(console.output.str().find("Победил игрок 2!") != std::string::npos);
}
void gameChooseError() {
    Console console;
    std::vector<int> order;
    Scripted a(boardWith({{{9, 9}, 1, H}}), {{-99, 0}, {-1, 0}, {10, 0}, {0, 0}, {0, 0}, {1, 1}}, order, 1);
    Scripted b(boardWith({{{1, 1}, 1, H}}), {{0, 0}}, order, 2);
    Game(a, b).start();
    CHECK(order == std::vector<int>({1, 1, 1, 1, 2, 1, 1}));
    CHECK(a.feedback.size() == 2 && b.feedback.size() == 1);
    checkEvent(a.feedback[0], {0, 0}, ShotOutcome::Miss);
    checkEvent(a.feedback[1], {1, 1}, ShotOutcome::Sunk, {11});
    checkEvent(b.feedback[0], {0, 0}, ShotOutcome::Miss);
}
void botUnique() {
    std::srand(1701);
    ComputerPlayer bot(Board{});
    std::set<int> seen;
    for (int i = 0; i < 100; ++i) {
        auto c = bot.chooseShot(); CHECK(c.IsInside()); CHECK(seen.insert(key(c)).second);
        if (i < 50) CHECK((c.row + c.col) % 2 == 0);
        if (i == 0) CHECK(c.row >= 3 && c.row <= 6 && c.col >= 3 && c.col <= 6);
    }
    CHECK(seen.size() == 100);
    throws<std::runtime_error>([&] { bot.chooseShot(); });
    throws<std::runtime_error>([&] { bot.chooseShot(); });
}
void botSunk() {
    int cases = 0;
    // All 680 in-bounds placements: center, every edge/corner, lengths 1..4.
    for (auto d : {H, V}) for (int length = 1; length <= 4; ++length)
        for (int r = 0; r < 10; ++r) for (int c = 0; c < 10; ++c) {
            if (r + (d == V ? length : 1) > 10 || c + (d == H ? length : 1) > 10) continue;
            std::srand(static_cast<unsigned>(2000 + cases++));
            ComputerPlayer bot(Board{});
            std::vector<Coordinate> decks;
            for (int i = 0; i < length; ++i) decks.push_back({r + (d == V ? i : 0), c + (d == H ? i : 0)});
            bot.onShotResult(decks.back(), {ShotOutcome::Sunk, decks});
            std::set<int> expected;
            for (int k = 0; k < 100; ++k) {
                auto cell = coord(k);
                bool excluded = false;
                for (auto deck : decks) excluded = excluded || (std::abs(deck.row - cell.row) <= 1 && std::abs(deck.col - cell.col) <= 1);
                if (!excluded) expected.insert(k);
            }
            for (std::size_t i = 0, count = expected.size(); i < count; ++i) {
                auto chosen = bot.chooseShot(); CHECK(chosen.IsInside()); CHECK(expected.erase(key(chosen)) == 1);
            }
            CHECK(expected.empty());
            throws<std::runtime_error>([&] { bot.chooseShot(); });
        }
    CHECK(cases == 680);
    std::cout << "Validated 680 sunk-ship exclusion geometries (including B5-C5 and A1)\n";
}
void botKnowledge() {
    Board empty, occupied = boardWith({{{0, 0}, 4, H}});
    auto sequence = [](const Board& b) {
        std::srand(31415);
        ComputerPlayer bot(b);
        bot.onShotResult({4, 4}, {ShotOutcome::Miss, {}});
        bot.onShotResult({5, 5}, {ShotOutcome::Hit, {}});
        std::vector<int> result;
        for (int i = 0; i < 98; ++i) {
            auto c = bot.chooseShot(); CHECK(c.IsInside()); CHECK(key(c) != 44 && key(c) != 55); result.push_back(key(c));
        }
        throws<std::runtime_error>([&] { bot.chooseShot(); });
        return result;
    };
    CHECK(sequence(empty) == sequence(occupied));
}
class AuditedBot : public ComputerPlayer {
public:
    Board expectedEnemy;
    std::set<int> seen;
    int calls = 0, callbacks = 0;
    Coordinate pending{};
    AuditedBot(const Board& own, const Board& enemy) : ComputerPlayer(own), expectedEnemy(enemy) {}
    Coordinate chooseShot() override {
        CHECK(calls == callbacks && calls < 100);
        pending = ComputerPlayer::chooseShot();
        CHECK(pending.IsInside() && seen.insert(key(pending)).second);
        ++calls;
        return pending;
    }
    void onShotResult(Coordinate c, const ShotResult& result) override {
        CHECK(calls == callbacks + 1 && same(c, pending));
        const auto expected = expectedEnemy.receiveShot(c);
        CHECK(expected.outcome == result.outcome && keys(expected.sunkCells) == keys(result.sunkCells));
        ++callbacks;
        ComputerPlayer::onShotResult(c, result);
    }
};
void integration() {
    int minShots = 201, maxShots = 0, firstWins = 0, secondWins = 0;
    for (unsigned seed = 10000; seed < 10100; ++seed) {
        std::srand(seed);
        try {
            auto own = FleetPlacement::generateRandomBoard();
            auto enemy = FleetPlacement::generateRandomBoard();
            AuditedBot a(own, enemy), b(enemy, own);
            Console console;
            Game(a, b).start();
            CHECK(a.board().allShipsSunk() != b.board().allShipsSunk());
            CHECK(a.calls == a.callbacks && b.calls == b.callbacks);
            CHECK(a.calls + b.calls <= 200);
            CHECK(snapshot(a.expectedEnemy) == snapshot(b.board()));
            CHECK(snapshot(b.expectedEnemy) == snapshot(a.board()));
            const bool firstWon = b.board().allShipsSunk();
            CHECK(console.output.str().find(firstWon ? "Победил игрок 1!" : "Победил игрок 2!") != std::string::npos);
            firstWins += firstWon; secondWins += !firstWon;
            minShots = std::min(minShots, a.calls + b.calls);
            maxShots = std::max(maxShots, a.calls + b.calls);
        } catch (const std::exception& e) { throw Failure("seed=" + std::to_string(seed) + ": " + e.what()); }
    }
    std::cout << "100 games, seeds 10000..10099; shots " << minShots << ".." << maxShots
              << "; wins " << firstWins << "/" << secondWins << '\n';
}
void manualPlacement() {
    Board board;
    CHECK(!board.removeLastShip());
    CHECK(!board.placeShip({9, 0}, 4, V));
    CHECK(board.placeShip({0, 0}, 4, H));
    CHECK(!board.placeShip({1, 4}, 3, V)); // касание углом
    CHECK(board.removeLastShip());
    CHECK(snapshot(board) == snapshot(Board{}));

    const Coordinate starts[] = {{0,0}, {2,0}, {0,5}, {4,4}, {4,7},
                                 {5,0}, {5,2}, {7,2}, {7,5}, {7,9}};
    for (int i = 0; i < 10; ++i) {
        const Direction direction = (i == 2 || i == 5) ? V : H;
        CHECK(board.placeShip(starts[i], FleetPlacement::standardLengths[i], direction));
    }
    const auto full = snapshot(board);
    CHECK(snapshot(FleetPlacement::loadFromFile("fleet.txt")) == full);
    CHECK(board.removeLastShip());
    CHECK(board.cellAt({7,9}) == CellState::Empty);
    CHECK(board.placeShip({7,9}, 1, H));
    CHECK(snapshot(board) == full);
    board.receiveShot({9,9});
    CHECK(!board.removeLastShip());
}

void generationExhaustion() {
    // За девять попыток нельзя поставить десять кораблей даже без промахов.
    throws<std::runtime_error>([] { FleetPlacement::generateWithLimits(2, 9); });
}

void placementAfterShots() {
    // Regression for the public Board API: placement must not erase shot history
    // or overlap/touch an existing damaged ship. All three subcases run.
    std::vector<std::string> failures;
    Board sunk = boardWith({{{0, 0}, 1, H}});
    sunk.receiveShot({0, 0});
    if (sunk.placeShip({0, 0}, 1, H)) {
        const auto repeat = sunk.receiveShot({0, 0});
        failures.push_back("Sunk A1 overwritten; repeated shot accepted; outcome=" + std::to_string(static_cast<int>(repeat.outcome))
            + "; allShipsSunk=" + std::to_string(sunk.allShipsSunk()));
    }
    Board hit = boardWith({{{0, 0}, 3, H}});
    hit.receiveShot({0, 0}); hit.receiveShot({0, 1});
    if (hit.placeShip({1, 0}, 1, H)) failures.push_back("A2 accepted adjacent to damaged A1-B1");
    Board miss;
    miss.receiveShot({0, 0});
    if (miss.placeShip({0, 0}, 1, H)) failures.push_back("Miss A1 overwritten by Ship");
    if (!failures.empty()) {
        std::string message;
        for (const auto& f : failures) message += f + "; ";
        throw Failure(message);
    }
}
} // namespace

int main(int argc, char** argv) {
    const std::map<std::string, std::function<void()>> cases{
        {"coordinates", coordinates}, {"bounds", bounds}, {"ship", ship}, {"placement", placement},
        {"composition", composition}, {"shots", shots}, {"invalid_shots", invalidShots}, {"victory", victory},
        {"copy_player", copyPlayer}, {"human_input", humanInput}, {"human_eof", humanEof},
        {"random_fleet", randomFleet}, {"game_script", gameScript}, {"game_sunk_turn", gameSunkTurn},
        {"game_second_wins", gameSecondWins}, {"game_choose_error", gameChooseError},
        {"bot_unique", botUnique}, {"bot_sunk", botSunk}, {"bot_knowledge", botKnowledge},
        {"manual_placement", manualPlacement}, {"generation_exhaustion", generationExhaustion},
        {"integration", integration}, {"placement_after_shots", placementAfterShots}
    };
    if (argc != 2) { std::cerr << "Usage: SeaBattleAuditTests <scenario>\n"; return 2; }
    const std::string name = argv[1];
    auto it = cases.find(name);
    if (it == cases.end()) { std::cerr << "Unknown scenario: " << name << '\n'; return 2; }
    try { it->second(); std::cout << "PASS " << name << '\n'; return 0; }
    catch (const std::exception& e) { std::cerr << "FAIL " << name << ": " << e.what() << '\n'; return 1; }
}
