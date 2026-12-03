#include "core/Piece.h"
#include "core/Board.h"
#include <cmath>
#include <stdexcept>

namespace chess {
namespace {
bool validTarget(const Piece& piece, const Board& board, Position target) {
    const Piece* occupant = board.at(target);
    return Board::contains(target) && target != piece.position() && (!occupant || occupant->side() != piece.side());
}
}
bool General::canMove(const Board& board, Position target) const {
    if (!validTarget(*this, board, target)) return false;
    const auto* occupant = board.at(target);
    if (occupant && occupant->type() == PieceType::General && target.col == position().col && board.blockers(position(), target) == 0) return true;
    return Board::inPalace(target, side()) && std::abs(target.row - position().row) + std::abs(target.col - position().col) == 1;
}
bool Advisor::canMove(const Board& board, Position target) const {
    return validTarget(*this, board, target) && Board::inPalace(target, side()) &&
        std::abs(target.row - position().row) == 1 && std::abs(target.col - position().col) == 1;
}
bool Elephant::canMove(const Board& board, Position target) const {
    return validTarget(*this, board, target) && (side() == Side::Red ? target.row >= 5 : target.row <= 4) &&
        std::abs(target.row - position().row) == 2 && std::abs(target.col - position().col) == 2 &&
        !board.at({(target.row + position().row) / 2, (target.col + position().col) / 2});
}
bool Horse::canMove(const Board& board, Position target) const {
    if (!validTarget(*this, board, target)) return false;
    int rowDelta = target.row - position().row;
    int colDelta = target.col - position().col;
    if (std::abs(rowDelta) == 2 && std::abs(colDelta) == 1)
        return !board.at({position().row + rowDelta / 2, position().col});
    if (std::abs(rowDelta) == 1 && std::abs(colDelta) == 2)
        return !board.at({position().row, position().col + colDelta / 2});
    return false;
}
bool Rook::canMove(const Board& board, Position target) const {
    return validTarget(*this, board, target) && board.blockers(position(), target) == 0;
}
bool Cannon::canMove(const Board& board, Position target) const {
    if (!validTarget(*this, board, target)) return false;
    return board.blockers(position(), target) == (board.at(target) ? 1 : 0);
}
bool Soldier::canMove(const Board& board, Position target) const {
    if (!validTarget(*this, board, target)) return false;
    int direction = side() == Side::Red ? -1 : 1;
    bool crossed = side() == Side::Red ? position().row <= 4 : position().row >= 5;
    return (target.row == position().row + direction && target.col == position().col) ||
        (crossed && target.row == position().row && std::abs(target.col - position().col) == 1);
}
std::unique_ptr<Piece> makePiece(PieceType type, Side side, Position position) {
    switch (type) {
        case PieceType::General: return std::make_unique<General>(side, position);
        case PieceType::Advisor: return std::make_unique<Advisor>(side, position);
        case PieceType::Elephant: return std::make_unique<Elephant>(side, position);
        case PieceType::Horse: return std::make_unique<Horse>(side, position);
        case PieceType::Rook: return std::make_unique<Rook>(side, position);
        case PieceType::Cannon: return std::make_unique<Cannon>(side, position);
        case PieceType::Soldier: return std::make_unique<Soldier>(side, position);
    }
    throw std::invalid_argument("Unknown piece type");
}
}
