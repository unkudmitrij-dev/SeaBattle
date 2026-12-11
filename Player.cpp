#include "Player.h"

Player::Player(const Board& board) : board_(board) {}

void Player::reset(const Board& board) {
    board_ = board;
}
