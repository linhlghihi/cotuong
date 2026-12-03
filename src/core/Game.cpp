#include "core/Game.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace chess {
GameClock::GameClock(int minutes) : limited_(minutes > 0), seconds_{minutes * 60.0, minutes * 60.0} {}
double GameClock::remaining(Side side) const { return seconds_[static_cast<int>(side)]; }
bool GameClock::advance(Side side, double seconds) {
    if (!limited_ || seconds < 0 || !std::isfinite(seconds)) return false;
    double& remainingTime = seconds_[static_cast<int>(side)];
    remainingTime = std::max(0.0, remainingTime - seconds);
    return remainingTime <= 0;
}
Game::Game(GameConfig config) : config_(config), board_(Board::initial(config)), clock_(config.minutes) {
    positionKeys_.push_back(board_.key(turn_));
}
void Game::finish(GameStatus status, std::string reason) { status_ = status; reason_ = std::move(reason); }
MoveResult Game::tryMove(Move move) {
    if (paused_ || status_ != GameStatus::Playing) return {false, "Ván cờ chưa sẵn sàng.", {}};
    if (!Rules::isLegalMove(board_, turn_, move)) return {false, "Nước đi không hợp lệ hoặc để Tướng bị chiếu.", {}};
    PieceType type = board_.at(move.from)->type();
    auto captured = board_.apply(move);
    MoveResult result{true, "", {{captured ? EventType::Captured : EventType::Moved, move, turn_, type}}};
    history_.push_back({move, turn_, type, std::move(captured), clock_.values()});
    turn_ = opposite(turn_);
    positionKeys_.push_back(board_.key(turn_));
    bool checked = Rules::inCheck(board_, turn_);
    if (!Rules::hasLegalMove(board_, turn_)) {
        finish(turn_ == Side::Red ? GameStatus::BlackWon : GameStatus::RedWon, checked ? "Chiếu bí" : "Hết nước đi");
    } else if (std::count(positionKeys_.begin(), positionKeys_.end(), positionKeys_.back()) >= 3) {
        finish(GameStatus::Draw, "Lặp thế ba lần");
    }
    if (checked) result.events.push_back({EventType::Check, move, turn_, type});
    if (status_ != GameStatus::Playing) result.events.push_back({EventType::Finished, move, turn_, type});
    return result;
}
bool Game::tick(double seconds) {
    if (paused_ || status_ != GameStatus::Playing) return false;
    if (!clock_.advance(turn_, seconds)) return false;
    finish(turn_ == Side::Red ? GameStatus::BlackWon : GameStatus::RedWon, "Hết thời gian");
    return true;
}
bool Game::undo() {
    if (history_.empty()) return false;
    auto& last = history_.back();
    board_.undo(last.move, std::move(last.captured));
    clock_.restore(last.clockBefore);
    turn_ = last.side;
    history_.pop_back();
    positionKeys_.pop_back();
    status_ = GameStatus::Playing;
    reason_.clear();
    return true;
}
void Game::resign(Side side) {
    if (status_ == GameStatus::Playing) finish(side == Side::Red ? GameStatus::BlackWon : GameStatus::RedWon, "Đầu hàng");
}
void Game::agreeDraw() {
    if (status_ == GameStatus::Playing && !config_.versusAI) finish(GameStatus::Draw, "Hai bên đồng ý hòa");
}
Board Game::boardAt(std::size_t ply) const {
    Board result = Board::initial(config_);
    for (std::size_t index = 0; index < std::min(ply, history_.size()); ++index) result.apply(history_[index].move);
    return result;
}
void Game::restoreClock(std::array<double, 2> seconds) {
    for (double value : seconds)
        if (!std::isfinite(value) || value < 0 || value > config_.minutes * 60.0)
            throw std::invalid_argument("Invalid clock");
    clock_.restore(seconds);
}
}
