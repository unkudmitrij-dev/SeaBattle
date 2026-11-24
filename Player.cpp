#include "Player.h"

Player::Player(const Board& board) : board_(board) {}

Board& Player::board() {
    return board_;
}

const Board& Player::board() const {
    return board_;
}