#include "core/Board.h"
#include <algorithm>
#include <stdexcept>

namespace chess {
Board::Board(const Board& other) {
    for (const auto& piece : other.pieces_) pieces_.push_back(piece->clone());
}
Board& Board::operator=(const Board& other) {
    if (this != &other) { Board copy(other); pieces_.swap(copy.pieces_); }
    return *this;
}
bool Board::contains(Position position) {
    return position.row >= 0 && position.row < Rows && position.col >= 0 && position.col < Cols;
}
bool Board::inPalace(Position position, Side side) {
    return position.col >= 3 && position.col <= 5 &&
        (side == Side::Red ? position.row >= 7 && position.row <= 9 : position.row >= 0 && position.row <= 2);
}
const Piece* Board::at(Position position) const {
    for (const auto& piece : pieces_) if (piece->position() == position) return piece.get();
    return nullptr;
}
std::vector<const Piece*> Board::pieces() const {
    std::vector<const Piece*> result;
    for (const auto& piece : pieces_) result.push_back(piece.get());
    return result;
}
void Board::place(std::unique_ptr<Piece> piece) {
    if (!piece || !contains(piece->position()) || at(piece->position())) throw std::invalid_argument("Invalid placement");
    pieces_.push_back(std::move(piece));
}
Board Board::initial(const GameConfig& config) {
    Board board;
    const PieceType back[] = {PieceType::Rook, PieceType::Horse, PieceType::Elephant, PieceType::Advisor,
        PieceType::General, PieceType::Advisor, PieceType::Elephant, PieceType::Horse, PieceType::Rook};
    for (Side side : {Side::Black, Side::Red}) {
        int row = side == Side::Red ? 9 : 0;
        for (int col = 0; col < Cols; ++col) {
            bool skip = side == config.handicapSide &&
                ((config.handicap == Handicap::LeftRook && col == 0) ||
                 (config.handicap == Handicap::LeftHorse && col == 1));
            if (!skip) board.place(makePiece(back[col], side, {row, col}));
        }
        for (int col : {1, 7}) {
            if (side == config.handicapSide && config.handicap == Handicap::LeftCannon && col == 1) continue;
            board.place(makePiece(PieceType::Cannon, side, {side == Side::Red ? 7 : 2, col}));
        }
        for (int col = 0; col < Cols; col += 2)
            board.place(makePiece(PieceType::Soldier, side, {side == Side::Red ? 6 : 3, col}));
    }
    return board;
}
int Board::blockers(Position from, Position to) const {
    if (from == to || (from.row != to.row && from.col != to.col)) return -1;
    int rowStep = (to.row > from.row) - (to.row < from.row);
    int colStep = (to.col > from.col) - (to.col < from.col);
    int count = 0;
    for (Position current{from.row + rowStep, from.col + colStep}; current != to;
         current = {current.row + rowStep, current.col + colStep}) {
        if (at(current)) ++count;
    }
    return count;
}
std::unique_ptr<Piece> Board::apply(Move move) {
    if (!contains(move.from) || !contains(move.to) || move.from == move.to || !at(move.from))
        throw std::invalid_argument("Invalid board move");
    std::unique_ptr<Piece> captured;
    auto target = std::find_if(pieces_.begin(), pieces_.end(), [&](const auto& piece) { return piece->position() == move.to; });
    if (target != pieces_.end()) { captured = std::move(*target); pieces_.erase(target); }
    for (auto& piece : pieces_) if (piece->position() == move.from) { piece->position_ = move.to; break; }
    return captured;
}
void Board::undo(Move move, std::unique_ptr<Piece> captured) {
    for (auto& piece : pieces_) if (piece->position() == move.to) { piece->position_ = move.from; break; }
    if (captured) pieces_.push_back(std::move(captured));
}
std::string Board::key(Side turn) const {
    std::string result(91, '.');
    result[90] = turn == Side::Red ? 'R' : 'B';
    for (const auto& piece : pieces_) {
        int offset = piece->side() == Side::Red ? 0 : 7;
        result[piece->position().row * Cols + piece->position().col] = static_cast<char>('A' + offset + static_cast<int>(piece->type()));
    }
    return result;
}
}
