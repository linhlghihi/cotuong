#pragma once
#include "core/Rules.h"
#include <atomic>
#include <chrono>
#include <optional>
#include <random>

namespace chess {
class MoveStrategy {
public:
    virtual ~MoveStrategy() = default;
    virtual std::optional<Move> choose(const Board& board, Side turn, const std::atomic_bool& cancelled) = 0;
};
class RandomStrategy final : public MoveStrategy {
public:
    explicit RandomStrategy(unsigned seed = std::random_device{}()) : random_(seed) {}
    std::optional<Move> choose(const Board&, Side, const std::atomic_bool&) override;
private:
    std::mt19937 random_;
};
class MinimaxStrategy final : public MoveStrategy {
public:
    explicit MinimaxStrategy(int depth = 2, int milliseconds = 1000) : depth_(depth), milliseconds_(milliseconds) {}
    std::optional<Move> choose(const Board&, Side, const std::atomic_bool&) override;
private:
    int depth_;
    int milliseconds_;
    bool interrupted_ = false;
    std::chrono::steady_clock::time_point deadline_;
    int search(Board& board, Side turn, int depth, int alpha, int beta, const std::atomic_bool& cancelled);
    static int evaluate(const Board& board, Side turn);
};
}
