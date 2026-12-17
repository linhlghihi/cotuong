#include "core/Game.h"
#include "ai/Strategy.h"
#include "storage/GameStore.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace chess;
namespace {
int assertions = 0;
void check(bool condition, const char* message) {
    ++assertions;
    if (!condition) throw std::runtime_error(message);
}
Board kings() {
    Board board;
    board.place(std::make_unique<General>(Side::Red, Position{9, 4}));
    board.place(std::make_unique<General>(Side::Black, Position{0, 3}));
    return board;
}
void movement() {
    Board board = Board::initial();
    check(board.pieces().size() == 32, "32 initial pieces");
    check(Rules::legalMoves(board, Side::Red).size() == 44, "44 opening moves");
    check(!Rules::inCheck(board, Side::Red), "initial red safe");
    check(!Rules::isLegalMove(board, Side::Black, {{6, 0}, {5, 0}}), "wrong side rejected");
    check(!board.at({9, 0})->canMove(board, {9, 1}), "friendly capture rejected");
    check(!board.at({9, 0})->canMove(board, {5, 0}), "rook blocker");
    check(board.at({9, 0})->canMove(board, {7, 0}), "rook straight");
    check(!board.at({9, 0})->canMove(board, {-1, 0}), "bounds");
    check(!board.at({9, 0})->canMove(board, {9, 0}), "stationary");
    check(board.at({9, 1})->canMove(board, {7, 0}), "horse jump");
    board.place(std::make_unique<Soldier>(Side::Red, Position{8, 1}));
    check(!board.at({9, 1})->canMove(board, {7, 0}), "horse leg");
    check(board.at({9, 2})->canMove(board, {7, 4}), "elephant move");
    board.place(std::make_unique<Soldier>(Side::Red, Position{8, 3}));
    check(!board.at({9, 2})->canMove(board, {7, 4}), "elephant eye");
    Board special;
    special.place(std::make_unique<Elephant>(Side::Red, Position{5, 2}));
    check(!special.at({5, 2})->canMove(special, {3, 4}), "elephant river");
    special.place(std::make_unique<Soldier>(Side::Red, Position{4, 0}));
    check(special.at({4, 0})->canMove(special, {4, 1}), "soldier crossed sideways");
    check(!special.at({4, 0})->canMove(special, {5, 0}), "soldier never backward");
    special.place(std::make_unique<Advisor>(Side::Red, Position{7, 3}));
    check(!special.at({7, 3})->canMove(special, {6, 4}), "advisor palace");
    check(special.at({7, 3})->canMove(special, {8, 4}), "advisor diagonal");
    Board cannon;
    cannon.place(std::make_unique<Cannon>(Side::Red, Position{7, 1}));
    cannon.place(std::make_unique<Rook>(Side::Black, Position{0, 1}));
    check(!cannon.at({7, 1})->canMove(cannon, {0, 1}), "cannon needs screen");
    cannon.place(std::make_unique<Soldier>(Side::Red, Position{4, 1}));
    check(cannon.at({7, 1})->canMove(cannon, {0, 1}), "cannon capture");
    check(!cannon.at({7, 1})->canMove(cannon, {2, 1}), "cannon cannot jump to empty");
    cannon.place(std::make_unique<Soldier>(Side::Black, Position{2, 1}));
    check(!cannon.at({7, 1})->canMove(cannon, {0, 1}), "cannon two screens");
}
void globalRules() {
    Board board;
    board.place(std::make_unique<General>(Side::Red, Position{9, 4}));
    board.place(std::make_unique<General>(Side::Black, Position{0, 4}));
    check(Rules::inCheck(board, Side::Red), "facing generals check");
    board.place(std::make_unique<Rook>(Side::Red, Position{5, 4}));
    check(!Rules::isLegalMove(board, Side::Red, {{5, 4}, {5, 5}}), "expose general rejected");
    check(!Rules::isLegalMove(board, Side::Red, {{5, 4}, {0, 4}}), "general is never captured");
    Board mate = kings();
    mate.place(std::make_unique<Rook>(Side::Black, Position{8, 0}));
    mate.place(std::make_unique<Rook>(Side::Black, Position{9, 0}));
    check(Rules::inCheck(mate, Side::Red), "checkmate check");
    check(!Rules::hasLegalMove(mate, Side::Red), "checkmate no escape");
    Board stale = kings();
    stale.place(std::make_unique<Rook>(Side::Black, Position{8, 0}));
    stale.place(std::make_unique<Rook>(Side::Black, Position{0, 5}));
    check(!Rules::inCheck(stale, Side::Red), "stalemate safe");
    check(!Rules::hasLegalMove(stale, Side::Red), "stalemate no escape");
}
void ownershipAndGame() {
    Board original = Board::initial();
    Board copy(original);
    std::string key = copy.key(Side::Red);
    auto capture = copy.apply({{7, 1}, {0, 1}});
    check(capture && capture->type() == PieceType::Horse, "capture ownership");
    check(original.pieces().size() == 32 && copy.pieces().size() == 31, "deep clone independent");
    copy.undo({{7, 1}, {0, 1}}, std::move(capture));
    check(copy.key(Side::Red) == key, "undo exact board");
    Game game;
    check(game.tryMove({{6, 0}, {5, 0}}).accepted, "legal game move");
    check(game.turn() == Side::Black, "turn switches");
    check(game.history().size() == 1, "history records");
    check(game.boardAt(0).key(Side::Red) == key, "replay initial");
    game.pause(true);
    check(!game.tick(900), "pause freezes clock");
    check(!game.tryMove({{3, 0}, {4, 0}}).accepted, "pause rejects move");
    game.pause(false);
    check(game.tick(601), "timeout");
    check(game.status() == GameStatus::RedWon, "timeout winner");
    check(!game.tick(1), "finish only once");
    check(game.undo() && game.clock().remaining(Side::Black) == 600, "undo restores clock");
    check(game.board().key(game.turn()) == key, "undo exact game");
    Game repeat;
    const Move cycle[] = {{{9, 1}, {7, 2}}, {{0, 1}, {2, 2}}, {{7, 2}, {9, 1}}, {{2, 2}, {0, 1}}};
    for (int count = 0; count < 2; ++count) for (Move move : cycle) check(repeat.tryMove(move).accepted, "repetition sequence");
    check(repeat.status() == GameStatus::Draw, "threefold draw");
    GameConfig config;
    config.handicap = Handicap::LeftCannon;
    Game handicap(config);
    check(handicap.board().pieces().size() == 31 && !handicap.board().at({7, 1}), "handicap layout");
}
void persistence() {
    auto directory = std::filesystem::temp_directory_path() / ("cotuong-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(directory);
    auto file = directory / "slot.ctg";
    Game game;
    game.tick(3);
    game.tryMove({{7, 1}, {0, 1}});
    game.tick(2);
    GameStore::save(game, file);
    check(GameStore::savedName(file).empty(), "legacy save has no name");
    auto loaded = GameStore::load(file);
    check(loaded->board().key(loaded->turn()) == game.board().key(game.turn()), "save roundtrip");
    check(loaded->clock().values() == game.clock().values(), "clock roundtrip");
    check(loaded->history().front().captured->type() == PieceType::Horse, "captured history roundtrip");
    loaded->undo();
    check(loaded->clock().remaining(Side::Red) == 597, "undo after load");
    game.resign(Side::Black);
    const std::string name = "Ván \"khai cuộc\" \\ Đỏ";
    GameStore::save(game, file, name);
    check(GameStore::savedName(file) == name, "Unicode and quoted name roundtrip when replacing a legacy slot");
    check(GameStore::load(file)->status() == GameStatus::RedWon, "terminal save");
    std::ofstream(file) << "COTUONG 999\n";
    bool rejected = false;
    try { auto invalid = GameStore::load(file); } catch (const std::exception&) { rejected = true; }
    check(rejected, "corrupt save rejected");
    std::filesystem::remove_all(directory);
}
void ai() {
    std::atomic_bool cancelled{false};
    Board board = Board::initial();
    RandomStrategy random(42);
    auto move = random.choose(board, Side::Red, cancelled);
    check(move && Rules::isLegalMove(board, Side::Red, *move), "random legal");
    MinimaxStrategy search(3, 150);
    auto start = std::chrono::steady_clock::now();
    move = search.choose(board, Side::Red, cancelled);
    check(move && Rules::isLegalMove(board, Side::Red, *move), "minimax legal");
    check(std::chrono::steady_clock::now() - start < std::chrono::seconds(2), "AI budget");
    cancelled = true;
    check(!search.choose(board, Side::Red, cancelled), "AI cancellation");
}
}
int main() {
    try {
        movement(); globalRules(); ownershipAndGame(); persistence(); ai();
        std::cout << "Passed " << assertions << " assertions\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << "FAIL: " << error.what() << '\n'; return 1; }
}
