#pragma once
#include "core/Types.h"
#include <memory>

namespace chess {
class Board;
class Piece {
public:
    Piece(Side side, Position position) : side_(side), position_(position) {}
    virtual ~Piece() = default;
    Side side() const { return side_; }
    Position position() const { return position_; }
    virtual PieceType type() const = 0;
    virtual bool canMove(const Board& board, Position destination) const = 0;
    virtual std::unique_ptr<Piece> clone() const = 0;
private:
    friend class Board;
    Side side_;
    Position position_;
};

class General final : public Piece {
public:
    using Piece::Piece;
    PieceType type() const override { return PieceType::General; }
    bool canMove(const Board&, Position) const override;
    std::unique_ptr<Piece> clone() const override { return std::make_unique<General>(*this); }
};
class Advisor final : public Piece {
public:
    using Piece::Piece;
    PieceType type() const override { return PieceType::Advisor; }
    bool canMove(const Board&, Position) const override;
    std::unique_ptr<Piece> clone() const override { return std::make_unique<Advisor>(*this); }
};
class Elephant final : public Piece {
public:
    using Piece::Piece;
    PieceType type() const override { return PieceType::Elephant; }
    bool canMove(const Board&, Position) const override;
    std::unique_ptr<Piece> clone() const override { return std::make_unique<Elephant>(*this); }
};
class Horse final : public Piece {
public:
    using Piece::Piece;
    PieceType type() const override { return PieceType::Horse; }
    bool canMove(const Board&, Position) const override;
    std::unique_ptr<Piece> clone() const override { return std::make_unique<Horse>(*this); }
};
class Rook final : public Piece {
public:
    using Piece::Piece;
    PieceType type() const override { return PieceType::Rook; }
    bool canMove(const Board&, Position) const override;
    std::unique_ptr<Piece> clone() const override { return std::make_unique<Rook>(*this); }
};
class Cannon final : public Piece {
public:
    using Piece::Piece;
    PieceType type() const override { return PieceType::Cannon; }
    bool canMove(const Board&, Position) const override;
    std::unique_ptr<Piece> clone() const override { return std::make_unique<Cannon>(*this); }
};
class Soldier final : public Piece {
public:
    using Piece::Piece;
    PieceType type() const override { return PieceType::Soldier; }
    bool canMove(const Board&, Position) const override;
    std::unique_ptr<Piece> clone() const override { return std::make_unique<Soldier>(*this); }
};
std::unique_ptr<Piece> makePiece(PieceType type, Side side, Position position);
}
