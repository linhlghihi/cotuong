#pragma once
#include "core/Board.h"
#include "ui/Resources.h"
#include <optional>

namespace chess::ui {
struct BoardPresentation {
    bool live = true;
    bool checked = false;
    Side turn = Side::Red;
    Position cursor{9, 0};
    std::optional<Position> selected;
    std::vector<Move> legalMoves;
    std::optional<Move> lastMove;
    std::optional<Move> animation;
    float animationAge = 0;
    float time = 0;
};
class BoardView {
public:
    explicit BoardView(Resources& resources) : resources_(resources) {}
    void draw(const Board& board, const BoardPresentation& presentation);
    void drawPiece(const Piece& piece, Vector2 center, bool selected = false);
    static Vector2 point(Position position);
    static const char* glyph(const Piece& piece);
private:
    Resources& resources_;
    void centered(const std::string& value, Rectangle bounds, float size, Color color) const;
};
}
