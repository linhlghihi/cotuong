#pragma once
#include <string>
#include <vector>

namespace chess {
enum class Side { Red, Black };
inline Side opposite(Side side) { return side == Side::Red ? Side::Black : Side::Red; }
enum class PieceType { General, Advisor, Elephant, Horse, Rook, Cannon, Soldier };
enum class GameStatus { Playing, RedWon, BlackWon, Draw };
enum class Handicap { None, LeftRook, LeftHorse, LeftCannon };
enum class Difficulty { Easy, Medium, Hard };
struct Position {
    int row = 0;
    int col = 0;
    bool operator==(Position other) const { return row == other.row && col == other.col; }
    bool operator!=(Position other) const { return !(*this == other); }
};
struct Move { Position from; Position to; };
struct GameConfig {
    bool versusAI = false;
    Side humanSide = Side::Red;
    Difficulty difficulty = Difficulty::Medium;
    Handicap handicap = Handicap::None;
    Side handicapSide = Side::Red;
    int minutes = 10;
};
enum class EventType { Moved, Captured, Check, Finished };
struct GameEvent { EventType type; Move move; Side side; PieceType piece; };
struct MoveResult {
    bool accepted = false;
    std::string message;
    std::vector<GameEvent> events;
};
inline const char* sideName(Side side) { return side == Side::Red ? "Đỏ" : "Đen"; }
inline const char* pieceName(PieceType type) {
    switch (type) {
        case PieceType::General: return "Tướng";
        case PieceType::Advisor: return "Sĩ";
        case PieceType::Elephant: return "Tượng";
        case PieceType::Horse: return "Mã";
        case PieceType::Rook: return "Xe";
        case PieceType::Cannon: return "Pháo";
        case PieceType::Soldier: return "Tốt";
    }
    return "";
}
}
