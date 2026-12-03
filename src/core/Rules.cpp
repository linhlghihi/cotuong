#include "core/Rules.h"

namespace chess {
bool Rules::inCheck(const Board& board, Side side) {
    const Piece* general = nullptr;
    for (const Piece* piece : board.pieces())
        if (piece->side() == side && piece->type() == PieceType::General) general = piece;
    if (!general) return true;
    for (const Piece* piece : board.pieces())
        if (piece->side() != side && piece->canMove(board, general->position())) return true;
    return false;
}
bool Rules::isLegalMove(const Board& board, Side turn, Move move) {
    const Piece* piece = board.at(move.from);
    const Piece* target = board.at(move.to);
    if (!piece || piece->side() != turn || (target && target->type() == PieceType::General) || !piece->canMove(board, move.to)) return false;
    Board trial(board);
    trial.apply(move);
    return !inCheck(trial, turn);
}
std::vector<Move> Rules::legalMoves(const Board& board, Side turn) {
    std::vector<Move> moves;
    for (const Piece* piece : board.pieces()) {
        if (piece->side() != turn) continue;
        for (int row = 0; row < Board::Rows; ++row)
            for (int col = 0; col < Board::Cols; ++col) {
                Move move{piece->position(), {row, col}};
                if (isLegalMove(board, turn, move)) moves.push_back(move);
            }
    }
    return moves;
}
bool Rules::hasLegalMove(const Board& board, Side turn) {
    for (const Piece* piece : board.pieces()) {
        if (piece->side() != turn) continue;
        for (int row = 0; row < Board::Rows; ++row)
            for (int col = 0; col < Board::Cols; ++col)
                if (isLegalMove(board, turn, {piece->position(), {row, col}})) return true;
    }
    return false;
}
}
