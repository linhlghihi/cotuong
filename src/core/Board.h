#pragma once
#include "core/Piece.h"
#include <string>
#include <vector>

namespace chess {
class Board {
public:
    static constexpr int Rows = 10;
    static constexpr int Cols = 9;
    Board() = default;
    Board(const Board& other);
    Board& operator=(const Board& other);
    Board(Board&&) noexcept = default;
    Board& operator=(Board&&) noexcept = default;
    static Board initial(const GameConfig& config = {});
    static bool contains(Position position);
    static bool inPalace(Position position, Side side);
    const Piece* at(Position position) const;
    std::vector<const Piece*> pieces() const;
    void place(std::unique_ptr<Piece> piece);
    int blockers(Position from, Position to) const;
    std::unique_ptr<Piece> apply(Move move);
    void undo(Move move, std::unique_ptr<Piece> captured);
    std::string key(Side turn) const;
private:
    std::vector<std::unique_ptr<Piece>> pieces_;
};
}
