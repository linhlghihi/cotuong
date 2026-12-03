#include "ui/BoardView.h"
#include <algorithm>
#include <cmath>

namespace chess::ui {
namespace {
constexpr Color TextYellow{255, 225, 53, 255};
constexpr Color Cream{236, 225, 203, 255};
constexpr Color RedInk{172, 61, 49, 255};
void textureFill(Texture2D texture, Rectangle rectangle, Color tint = WHITE) {
    if (texture.id) DrawTexturePro(texture, {0, 0, static_cast<float>(texture.width), static_cast<float>(texture.height)}, rectangle, {0, 0}, 0, tint);
}
}
const char* BoardView::glyph(const Piece& piece) {
    const char* red[] = {"帥", "仕", "相", "傌", "俥", "炮", "兵"};
    const char* black[] = {"將", "士", "象", "馬", "車", "砲", "卒"};
    return piece.side() == Side::Red ? red[static_cast<int>(piece.type())] : black[static_cast<int>(piece.type())];
}

Vector2 BoardView::point(Position position) { return {410 + position.col * 65.0f, 175 + position.row * 65.0f}; }
void BoardView::centered(const std::string& value, Rectangle bounds, float size, Color color) const {
    Vector2 extent = MeasureTextEx(resources_.font(), value.c_str(), size, 0.3f);
    DrawTextEx(resources_.font(), value.c_str(), {bounds.x + (bounds.width - extent.x) / 2, bounds.y + (bounds.height - extent.y) / 2}, size, 0.3f, color);
}
void BoardView::drawPiece(const Piece& piece, Vector2 center, bool selected) {
    // Keep the sprite centered on the logical intersection, including selection.
    if (selected) DrawRing(center, 30, 33, 0, 360, 48, RedInk);
    Texture2D sprite = resources_.pieceTexture(piece.side(), piece.type());
    if (sprite.id) {
        const float scale = 57.0f / std::max(sprite.width, sprite.height);
        const float width = sprite.width * scale, height = sprite.height * scale;
        textureFill(sprite, {center.x - width / 2, center.y - height / 2, width, height});
    }
}
void BoardView::draw(const Board& board, const BoardPresentation& presentation) {
    bool live = presentation.live;
    // Native board.png is 1200 x 1080. Its outer grid intersections are
    // (226, 149) and (970, 1000), measured from the artwork (not its border).
    // Map that grid to point({0,0}) .. point({9,8}); crop only the wide red
    // margins to fit between the existing panels. Input/animation stay unchanged.
    constexpr Rectangle frame{350, 112, 640, 700};
    Texture2D boardTexture = resources_.texture("board");
    if (boardTexture.id) {
        const Vector2 first = point({0, 0}), last = point({9, 8});
        const float scaleX = (last.x - first.x) / 744.0f;
        const float scaleY = (last.y - first.y) / 851.0f;
        const Rectangle source{
            226.0f + (frame.x - first.x) / scaleX,
            149.0f + (frame.y - first.y) / scaleY,
            frame.width / scaleX, frame.height / scaleY
        };
        DrawTexturePro(boardTexture, source, frame, {0, 0}, 0, WHITE);
    }
    for (int col = 0; col < 9; ++col)
        centered(std::string(1, static_cast<char>('a' + col)), {point({0, col}).x - 16, 785, 32, 25}, 15, TextYellow);
    for (int row = 0; row < 10; ++row)
        centered(std::to_string(10 - row), {366, point({row, 0}).y - 12, 26, 24}, 13, TextYellow);
    if (live && presentation.lastMove.has_value()) {
        Move last = *presentation.lastMove;
        for (Position position : {last.from, last.to}) {
            Vector2 center = point(position);
            DrawRectangleLinesEx({center.x - 29, center.y - 29, 58, 58}, 2, Fade(RedInk, 0.8f));
        }
    }
    if (live && presentation.selected) for (Move move : presentation.legalMoves) {
        Vector2 center = point(move.to);
        if (board.at(move.to)) DrawRing(center, 30, 33, 0, 360, 40, {130, 45, 32, 220});
        else { DrawCircleV(center, 7, {105, 55, 30, 210}); DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y), 11, Fade(RedInk, 0.6f)); }
    }
    bool checked = live && presentation.checked;
    for (const Piece* piece : board.pieces()) {
        if (live && presentation.animation && piece->position() == presentation.animation->to) continue;
        Vector2 center = point(piece->position());
        if (checked && piece->side() == presentation.turn && piece->type() == PieceType::General) {
            DrawRing(center, 30, 34, 0, 360, 48, Fade(RED, 0.65f + 0.25f * std::sin(presentation.time * 6)));
        }
        drawPiece(*piece, center, live && presentation.selected && *presentation.selected == piece->position());
    }
    if (live && presentation.animation) {
        const Piece* piece = board.at(presentation.animation->to);
        float amount = std::clamp(presentation.animationAge / 0.18f, 0.0f, 1.0f);
        amount = 1 - std::pow(1 - amount, 3);
        Vector2 from = point(presentation.animation->from), to = point(presentation.animation->to);
        if (piece) drawPiece(*piece, {from.x + (to.x - from.x) * amount, from.y + (to.y - from.y) * amount}, false);
    }
    if (live) {
        Vector2 center = point(presentation.cursor);
        DrawLineEx({center.x - 34, center.y - 25}, {center.x - 34, center.y - 34}, 2, Cream);
        DrawLineEx({center.x - 34, center.y - 34}, {center.x - 25, center.y - 34}, 2, Cream);
        DrawLineEx({center.x + 34, center.y + 25}, {center.x + 34, center.y + 34}, 2, Cream);
        DrawLineEx({center.x + 34, center.y + 34}, {center.x + 25, center.y + 34}, 2, Cream);
    }
}
}
