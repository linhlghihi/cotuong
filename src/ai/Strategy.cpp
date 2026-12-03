#include "ai/Strategy.h"
#include <algorithm>
#include <cmath>

namespace chess {
namespace {
int value(PieceType type) {
    constexpr int values[] = {10000, 120, 120, 300, 600, 350, 70};
    return values[static_cast<int>(type)];
}
void orderMoves(const Board& board, std::vector<Move>& moves) {
    std::stable_sort(moves.begin(), moves.end(), [&](Move left, Move right) {
        const Piece* leftTarget = board.at(left.to);
        const Piece* rightTarget = board.at(right.to);
        return (leftTarget ? value(leftTarget->type()) : 0) > (rightTarget ? value(rightTarget->type()) : 0);
    });
}
}
std::optional<Move> RandomStrategy::choose(const Board& board, Side turn, const std::atomic_bool& cancelled) {
    auto moves = Rules::legalMoves(board, turn);
    if (moves.empty() || cancelled) return std::nullopt;
    return moves[std::uniform_int_distribution<std::size_t>(0, moves.size() - 1)(random_)];
}
int MinimaxStrategy::evaluate(const Board& board, Side turn) {
    int score = 0;
    for (const Piece* piece : board.pieces()) {
        int positional = 4 - std::abs(4 - piece->position().col);
        if (piece->type() == PieceType::Soldier) {
            int advance = piece->side() == Side::Red ? 9 - piece->position().row : piece->position().row;
            positional += advance * 8;
        }
        int mobility = 0;
        for (int row = 0; row < Board::Rows; ++row)
            for (int col = 0; col < Board::Cols; ++col)
                if (piece->canMove(board, {row, col})) ++mobility;
        score += (piece->side() == turn ? 1 : -1) * (value(piece->type()) + positional + mobility);
    }
    return score;
}
int MinimaxStrategy::search(Board& board, Side turn, int depth, int alpha, int beta, const std::atomic_bool& cancelled) {
    if (cancelled || std::chrono::steady_clock::now() >= deadline_) { interrupted_ = true; return 0; }
    auto moves = Rules::legalMoves(board, turn);
    if (moves.empty()) return -100000 - depth;
    if (depth == 0) return evaluate(board, turn);
    orderMoves(board, moves);
    int best = -1000000;
    for (Move move : moves) {
        auto captured = board.apply(move);
        int score = -search(board, opposite(turn), depth - 1, -beta, -alpha, cancelled);
        board.undo(move, std::move(captured));
        if (interrupted_) return 0;
        best = std::max(best, score);
        alpha = std::max(alpha, score);
        if (alpha >= beta) break;
    }
    return best;
}
std::optional<Move> MinimaxStrategy::choose(const Board& original, Side turn, const std::atomic_bool& cancelled) {
    deadline_ = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds_);
    interrupted_ = false;
    Board board(original);
    auto moves = Rules::legalMoves(board, turn);
    if (moves.empty() || cancelled) return std::nullopt;
    orderMoves(board, moves);
    Move best = moves.front();
    for (int depth = 1; depth <= depth_; ++depth) {
        int bestScore = -1000000;
        Move candidate = best;
        for (Move move : moves) {
            auto captured = board.apply(move);
            int score = -search(board, opposite(turn), depth - 1, -1000000, -bestScore, cancelled);
            board.undo(move, std::move(captured));
            if (interrupted_) break;
            if (score > bestScore) { bestScore = score; candidate = move; }
        }
        if (interrupted_) break;
        best = candidate;
    }
    return cancelled ? std::nullopt : std::optional<Move>(best);
}
}
