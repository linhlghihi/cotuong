#pragma once
#include "core/Rules.h"
#include <array>

namespace chess {
class GameClock {
public:
    explicit GameClock(int minutes = 10);
    bool advance(Side side, double seconds);
    double remaining(Side side) const;
    bool limited() const { return limited_; }
    const std::array<double, 2>& values() const { return seconds_; }
    void restore(std::array<double, 2> seconds) { seconds_ = seconds; }
private:
    bool limited_;
    std::array<double, 2> seconds_;
};
struct MoveRecord {
    Move move;
    Side side;
    PieceType type;
    std::unique_ptr<Piece> captured;
    std::array<double, 2> clockBefore;
};
class Game {
public:
    explicit Game(GameConfig config = {});
    const Board& board() const { return board_; }
    const GameConfig& config() const { return config_; }
    const GameClock& clock() const { return clock_; }
    const std::vector<MoveRecord>& history() const { return history_; }
    Side turn() const { return turn_; }
    GameStatus status() const { return status_; }
    const std::string& reason() const { return reason_; }
    bool paused() const { return paused_; }
    void pause(bool value) { paused_ = value; }
    MoveResult tryMove(Move move);
    bool tick(double seconds);
    bool undo();
    void resign(Side side);
    void agreeDraw();
    Board boardAt(std::size_t ply) const;
    void restoreClock(std::array<double, 2> seconds);
private:
    GameConfig config_;
    Board board_;
    GameClock clock_;
    Side turn_ = Side::Red;
    GameStatus status_ = GameStatus::Playing;
    bool paused_ = false;
    std::string reason_;
    std::vector<MoveRecord> history_;
    std::vector<std::string> positionKeys_;
    void finish(GameStatus status, std::string reason);
};
}
