#pragma once
#include "core/Board.h"

namespace chess {
class Rules {
public:
    static bool inCheck(const Board& board, Side side);
    static bool isLegalMove(const Board& board, Side turn, Move move);
    static std::vector<Move> legalMoves(const Board& board, Side turn);
    static bool hasLegalMove(const Board& board, Side turn);
};
}
