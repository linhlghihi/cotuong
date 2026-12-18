#include "ui/GameUI.h"
#include <SFML/Window/Clipboard.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace chess::ui {
namespace {
constexpr Color Ink{45, 17, 16, 255};
constexpr Color Panel{66, 27, 24, 245};
constexpr Color Gold{202, 165, 102, 255};
constexpr Color TextYellow{255, 225, 53, 255};
constexpr Color Muted{245, 215, 104, 255};
constexpr Color DisabledText{163, 139, 81, 255};
constexpr Color Border{128, 91, 53, 255};
constexpr float Width = 1600;
constexpr float Height = 900;
constexpr Rectangle SaveNameField{405, 248, 775, 44};
constexpr std::size_t MaxSaveNameLength = 60;
constexpr char32_t NameSpaces[] = U" \u00a0\u1680\u2000\u2001\u2002\u2003\u2004\u2005\u2006\u2007\u2008\u2009\u200a\u202f\u205f\u3000";
std::string utf8(const std::u32string& value) {
    const auto bytes = sf::String(value).toUtf8();
    return {bytes.begin(), bytes.end()};
}
bool nameCharacter(char32_t character) {
    return ((character >= U' ' && character <= U'~') || (character >= 0xa0 && character <= 0x10ffff)) &&
        character != U'\u2028' && character != U'\u2029' && !(character >= 0xd800 && character <= 0xdfff) &&
        !(character >= 0xf700 && character <= 0xf8ff);
}
std::string clockText(double seconds, bool limited) {
    if (!limited) return "-- : --";
    int total = static_cast<int>(std::ceil(seconds));
    std::ostringstream output;
    output << std::setfill('0') << std::setw(2) << total / 60 << " : " << std::setw(2) << total % 60;
    return output.str();
}
std::string square(Position position) { return std::string(1, static_cast<char>('a' + position.col)) + std::to_string(10 - position.row); }
void textureFill(Texture2D texture, Rectangle rectangle, Color tint = WHITE) {
    if (texture.id) DrawTexturePro(texture, {0, 0, static_cast<float>(texture.width), static_cast<float>(texture.height)}, rectangle, {0, 0}, 0, tint);
}
}
GameUI::GameUI(const std::filesystem::path& assets, const std::filesystem::path& dataDirectory)
    : resources_(assets), boardView_(resources_), audio_(assets) {
    canvas_ = LoadRenderTexture(static_cast<int>(Width), static_cast<int>(Height));
    SetTextureFilter(canvas_.texture, TEXTURE_FILTER_BILINEAR);
    userDirectory_ = dataDirectory.empty() ? GameStore::userDirectory() : dataDirectory;
    loadSettings();
    auto shaderPath = assets / "shaders/glow.fs";
    if (std::filesystem::exists(shaderPath)) {
        shader_ = LoadShader(nullptr, shaderPath.string().c_str());
        shaderReady_ = shader_.id != 0;
    }
}
GameUI::~GameUI() {
    stopAI();
    saveSettings();
    if (shaderReady_) UnloadShader(shader_);
    UnloadRenderTexture(canvas_);
}
void GameUI::loadSettings() {
    std::ifstream input(userDirectory_ / "settings.txt");
    float music = 0.25f, effects = 0.7f;
    int high = 0, shake = 0, legacyFlash = 0, bloom = 0;
    if (input >> music >> effects >> high >> shake >> legacyFlash >> bloom) {
        if (std::isfinite(music) && std::isfinite(effects)) {
            musicVolume_ = std::clamp(music, 0.0f, 1.0f);
            effectsVolume_ = std::clamp(effects, 0.0f, 1.0f);
        }
        highEffects_ = high != 0; shake_ = shake != 0; bloom_ = bloom != 0;
    }
    audio_.volumes(musicVolume_, effectsVolume_);
}
void GameUI::saveSettings() {
    try {
        std::filesystem::create_directories(userDirectory_);
        std::ofstream output(userDirectory_ / "settings.txt");
        output << musicVolume_ << ' ' << effectsVolume_ << ' ' << highEffects_ << ' ' << shake_ << ' ' << 0 << ' ' << bloom_;
    } catch (const std::exception&) {}
}
void GameUI::text(const std::string& value, float x, float y, float size, Color color) const {
    // A subtle dark edge keeps yellow lettering readable over the dragon artwork.
    if (color.r != Ink.r || color.g != Ink.g || color.b != Ink.b)
        DrawTextEx(resources_.font(), value.c_str(), {x + 1, y + 1}, size, 0.3f, Fade(Ink, 0.85f));
    DrawTextEx(resources_.font(), value.c_str(), {x, y}, size, 0.3f, color);
}
void GameUI::centered(const std::string& value, Rectangle bounds, float size, Color color) const {
    Vector2 extent = MeasureTextEx(resources_.font(), value.c_str(), size, 0.3f);
    text(value, bounds.x + (bounds.width - extent.x) / 2, bounds.y + (bounds.height - extent.y) / 2, size, color);
}
void GameUI::panel(Rectangle bounds) const {
    DrawRectangleRounded(bounds, 0.035f, 8, Panel);
    DrawRectangleRoundedLinesEx(bounds, 0.035f, 8, 1, Border);
}
bool GameUI::button(Rectangle bounds, const std::string& label, bool primary, bool enabled, bool modal) {
    bool hover = enabled && CheckCollisionPointRec(mouse_, bounds) && (dialog_ == Dialog::None || modal);
    Color fill = primary ? Gold : (hover ? Color{108, 47, 36, 255} : Color{77, 30, 26, 255});
    if (!enabled) fill = {53, 31, 27, 255};
    DrawRectangleRounded(bounds, 0.08f, 8, fill);
    DrawRectangleRoundedLinesEx(bounds, 0.08f, 8, 1, hover ? TextYellow : (primary ? Gold : Border));
    centered(label, bounds, 20, enabled ? (primary ? Ink : TextYellow) : DisabledText);
    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { audio_.play("menu"); return true; }
    return false;
}
void GameUI::background(bool menu) {
    ClearBackground(Ink);
    if (menu) {
        textureFill(resources_.texture("menu"), {0, 0, Width, Height});
    } else {
        // Reuse the original dragon pattern below the baked-in menu title.
        Texture2D backdrop = resources_.texture("menu");
        if (backdrop.id) DrawTexturePro(backdrop,
            {0, backdrop.height * 0.28f, static_cast<float>(backdrop.width), backdrop.height * 0.72f},
            {0, 0, Width, Height}, {0, 0}, 0, WHITE);
        DrawRectangle(0, 0, static_cast<int>(Width), static_cast<int>(Height), Fade(Ink, 0.4f));
    }
    if (screen_ == Screen::About) {
        DrawRectangleRoundedLinesEx({16, 16, Width - 32, Height - 32}, 0.025f, 8, 2, Border);
        return;
    }
    if (screen_ == Screen::Slots) {
        text("Esc: trở lại   •   F11: toàn màn hình", 56, 868, 24, TextYellow);
        return;
    }
    text("Chuột: chọn quân, sau đó chọn ô muốn đi.", 56, 836, 24, TextYellow);
    text(screen_ == Screen::Playing
        ? "WASD: di chuyển   •   Enter: chọn   •   Esc: bỏ chọn / tạm dừng   •   F11: toàn màn hình"
        : "WASD: di chuyển   •   Enter: chọn   •   Esc: trở lại   •   F11: toàn màn hình",
        56, 868, 24, TextYellow);
}
void GameUI::notify(std::string message) { message_ = std::move(message); messageAge_ = 4; }
bool GameUI::humanTurn() const { return game_ && (!game_->config().versusAI || game_->turn() == game_->config().humanSide); }
void GameUI::stopAI() {
    cancelAI_ = true;
    if (aiResult_.valid()) aiResult_.get();
    cancelAI_ = false;
}
void GameUI::openScreen(Screen screen) {
    screenWasPaused_ = game_ && game_->paused();
    if (game_) { game_->pause(true); stopAI(); }
    returnScreen_ = screen_;
    screen_ = screen;
}
std::filesystem::path GameUI::slotPath(int slot) const {
    return userDirectory_ / ("slot" + std::to_string(slot + 1) + ".ctg");
}
void GameUI::openSlots(bool saving) {
    saving_ = saving;
    slotPage_ = 0;
    saveName_.clear();
    for (int slot = 0; slot < SlotCount; ++slot) {
        auto& name = slotNames_[slot];
        name.reset();
        try {
            const auto path = slotPath(slot);
            if (std::filesystem::exists(path)) {
                name = GameStore::savedName(path);
                if (name->empty()) name = "Ván cờ đã lưu";
            }
        } catch (const std::exception&) { name = "Tệp lưu không đọc được"; }
    }
    openScreen(Screen::Slots);
}
void GameUI::editSaveName() {
    const auto append = [&](char32_t character) {
        if (saveName_.size() < MaxSaveNameLength && nameCharacter(character)) saveName_ += character;
    };
    for (const auto& event : GetTextInput()) {
        if (const auto* typed = event.getIf<sf::Event::TextEntered>()) append(typed->unicode);
        else if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Backspace) {
                if (!saveName_.empty()) saveName_.pop_back();
            } else {
                for (char32_t character : sf::Clipboard::getString().toUtf32()) append(character);
            }
        }
    }
}
void GameUI::openDialog(Dialog dialog) {
    if (dialog_ != Dialog::None) return;
    dialogWasPaused_ = game_ && game_->paused();
    dialog_ = dialog;
    if (game_) { game_->pause(true); stopAI(); }
}
void GameUI::startGame() {
    stopAI();
    game_ = std::make_unique<Game>(setup_);
    screen_ = Screen::Playing;
    dialog_ = Dialog::None;
    selected_.reset(); legal_.clear(); effects_.clear(); animation_.reset();
    replayPly_ = -1; historyOffset_ = 0; cursor_ = {9, 0};
    notify("Bắt đầu ván mới. Bên Đỏ đi trước.");
}
void GameUI::startDemo() { setup_.minutes = 10; startGame(); }
void GameUI::advanceDemo() {
    if (game_ && game_->history().empty()) executeMove({{7, 1}, {0, 1}});
}
void GameUI::refreshLegal() {
    legal_.clear();
    if (!selected_) return;
    for (Move move : Rules::legalMoves(game_->board(), game_->turn())) if (move.from == *selected_) legal_.push_back(move);
}
void GameUI::selectAt(Position position) {
    if (!game_ || game_->paused() || !humanTurn() || animation_ || game_->status() != GameStatus::Playing) return;
    const Piece* piece = game_->board().at(position);
    if (piece && piece->side() == game_->turn()) {
        selected_ = position; cursor_ = position; refreshLegal(); audio_.play("select");
    } else if (selected_) executeMove({*selected_, position});
}
void GameUI::executeMove(Move move) {
    auto result = game_->tryMove(move);
    if (!result.accepted) { audio_.play("invalid"); notify(result.message); return; }
    animation_ = move; animationAge_ = 0; animationLength_ = 0.18f;
    selected_.reset(); legal_.clear(); replayPly_ = -1; historyOffset_ = 0;
    for (const auto& event : result.events) {
        if (event.type == EventType::Moved) audio_.play("move");
        if (event.type == EventType::Captured) {
            effects_.capture(BoardView::point(move.to), highEffects_);
            animationLength_ = 0.45f;
            if (shake_) shakeAge_ = 0.25f;
            audio_.play("capture");
        }
        if (event.type == EventType::Check) { audio_.play("check"); notify(std::string("Chiếu Tướng bên ") + sideName(event.side) + "!"); }
        if (event.type == EventType::Finished) {
            bool lost = game_->config().versusAI && game_->status() != GameStatus::Draw &&
                ((game_->status() == GameStatus::RedWon) != (game_->config().humanSide == Side::Red));
            audio_.play(lost ? "lose" : "win");
            animationLength_ = 1;
        }
    }
}
void GameUI::updateAI() {
    if (!game_ || screen_ != Screen::Playing || game_->paused() || game_->status() != GameStatus::Playing || animation_ || humanTurn()) return;
    if (aiResult_.valid()) {
        if (aiResult_.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready) {
            auto move = aiResult_.get();
            if (move && aiBoardKey_ == game_->board().key(game_->turn())) executeMove(*move);
        }
        return;
    }
    Board snapshot(game_->board());
    Side turn = game_->turn();
    Difficulty difficulty = game_->config().difficulty;
    aiBoardKey_ = snapshot.key(turn);
    cancelAI_ = false;
    aiResult_ = std::async(std::launch::async, [this, snapshot = std::move(snapshot), turn, difficulty]() {
        std::unique_ptr<MoveStrategy> strategy;
        if (difficulty == Difficulty::Easy) strategy = std::make_unique<RandomStrategy>();
        else strategy = std::make_unique<MinimaxStrategy>(difficulty == Difficulty::Medium ? 2 : 3, 1000);
        return strategy->choose(snapshot, turn, cancelAI_);
    });
}
void GameUI::drawMenu() {
    // The legacy menu already includes the title; leave it unobstructed.
    text("Chơi cờ tướng", 115, 330, 31, TextYellow);
    text("Chọn ván mới để bắt đầu chơi.", 115, 385, 23, TextYellow);
    if (button({115, 464, 340, 58}, "VÁN MỚI", true)) screen_ = Screen::Setup;
    if (button({115, 537, 340, 52}, "Tiếp tục ván đang chơi", false, game_ != nullptr)) {
        screen_ = Screen::Playing; game_->pause(false); replayPly_ = -1;
    }
    if (button({115, 604, 160, 49}, "Tải ván cờ")) openSlots(false);
    if (button({290, 604, 165, 49}, "Cài đặt")) openScreen(Screen::Settings);
    if (button({115, 668, 340, 49}, "Giới thiệu")) openScreen(Screen::About);
    if (button({115, 732, 340, 49}, "Thoát")) openDialog(Dialog::Quit);
    DrawCircleLines(1130, 440, 184, Fade(Gold, 0.3f));
    DrawCircleLines(1130, 440, 174, Fade(Gold, 0.2f));
    Texture2D hero = resources_.pieceTexture(Side::Red, PieceType::General);
    if (hero.id) {
        const float scale = 240.0f / std::max(hero.width, hero.height);
        const float width = hero.width * scale, height = hero.height * scale;
        textureFill(hero, {1130 - width / 2, 440 - height / 2, width, height});
    }
}
void GameUI::drawAbout() {
    constexpr Color Cream{239, 225, 184, 255};
    constexpr Color Credits{220, 255, 159, 255};
    centered("GIỚI THIỆU", {280, 45, 1040, 140}, 100, Cream);

    const Rectangle card{280, 215, 1040, 615};
    DrawRectangleRounded(card, 0.025f, 8, Color{45, 17, 24, 165});
    DrawRectangleRoundedLinesEx(card, 0.025f, 8, 2, Gold);
    centered("Giảng viên hướng dẫn:", {320, 255, 960, 50}, 32, Credits);
    centered("TS. Trương Toàn Thịnh", {320, 310, 960, 55}, 40, Credits);
    centered("Nhóm sinh viên thực hiện:", {320, 415, 960, 50}, 32, Credits);
    centered("Nhóm 3 - 25CGD1", {320, 470, 960, 55}, 40, Credits);
    centered("Thành viên:", {320, 565, 960, 45}, 32, Credits);
    centered("Lê Thuỳ Dân  -  25310003", {320, 615, 960, 50}, 38, Credits);
    centered("Lê Gia Linh  -  25310054", {320, 670, 960, 50}, 38, Credits);
    if (button({630, 745, 340, 58}, "QUAY LẠI", true)) screen_ = returnScreen_;
}
void GameUI::drawSetup() {
    panel({360, 120, 880, 706});
    text("Thiết lập ván cờ", 405, 153, 36, TextYellow);
    text("Chọn đối thủ, thời gian và chế độ chơi.", 405, 205, 22, TextYellow);
    text("Đối thủ", 405, 273, 21, TextYellow);
    if (button({670, 260, 500, 48}, setup_.versusAI ? "Máy tính" : "Hai người cùng máy")) setup_.versusAI = !setup_.versusAI;
    text("Độ khó AI", 405, 336, 21, TextYellow);
    const char* difficulties[] = {"Dễ", "Trung bình", "Khó"};
    if (button({670, 323, 500, 48}, difficulties[static_cast<int>(setup_.difficulty)], false, setup_.versusAI))
        setup_.difficulty = static_cast<Difficulty>((static_cast<int>(setup_.difficulty) + 1) % 3);
    text("Bạn cầm quân", 405, 399, 21, TextYellow);
    if (button({670, 386, 500, 48}, sideName(setup_.humanSide), false, setup_.versusAI)) setup_.humanSide = opposite(setup_.humanSide);
    text("Thời gian mỗi bên", 405, 462, 21, TextYellow);
    if (button({670, 449, 500, 48}, setup_.minutes ? std::to_string(setup_.minutes) + " phút" : "Không giới hạn")) setup_.minutes = (setup_.minutes + 5) % 20;
    text("Chế độ", 405, 525, 21, TextYellow);
    const char* handicaps[] = {"Tiêu chuẩn", "Chấp Xe trái", "Chấp Mã trái", "Chấp Pháo trái"};
    if (button({670, 512, 500, 48}, handicaps[static_cast<int>(setup_.handicap)]))
        setup_.handicap = static_cast<Handicap>((static_cast<int>(setup_.handicap) + 1) % 4);
    text("Bên chấp quân", 405, 588, 21, TextYellow);
    if (button({670, 575, 500, 48}, sideName(setup_.handicapSide), false, setup_.handicap != Handicap::None)) setup_.handicapSide = opposite(setup_.handicapSide);
    text("Trái là cột a theo hướng nhìn bàn cờ. Đỏ luôn đi trước.", 405, 650, 22, TextYellow);
    if (button({405, 732, 240, 50}, "Trở lại")) screen_ = Screen::Menu;
    if (button({670, 732, 500, 50}, "BẮT ĐẦU VÁN CỜ", true)) startGame();
}
void GameUI::drawPlaying() {
    if (!game_) return;
    panel({48, 112, 260, 716});
    text("VÁN ĐẤU", 72, 142, 15, TextYellow);
    text(game_->config().versusAI ? "Chơi với máy" : "Hai người", 72, 177, 26, TextYellow);
    text(game_->config().handicap == Handicap::None ? "Cờ tiêu chuẩn" : "Cờ chấp", 72, 217, 17, Muted);
    for (Side side : {Side::Black, Side::Red}) {
        float top = side == Side::Black ? 276.0f : 422.0f;
        bool active = game_->turn() == side && game_->status() == GameStatus::Playing;
        DrawRectangleRounded({65, top, 226, 122}, 0.08f, 8, active ? Color{101, 53, 34, 255} : Color{57, 25, 23, 255});
        if (active) DrawRectangleRoundedLinesEx({65, top, 226, 122}, 0.08f, 8, 1, Gold);
        text(std::string(sideName(side)) + (game_->config().versusAI && side != game_->config().humanSide ? " / Máy" : " / Người chơi"), 83, top + 16, 18, active ? TextYellow : Muted);
        text(clockText(game_->clock().remaining(side), game_->clock().limited()), 83, top + 51, 34, TextYellow);
    }
    text(game_->paused() ? "ĐÃ TẠM DỪNG" : (!humanTurn() ? "Máy đang suy nghĩ..." : "Đến lượt bạn đi"), 72, 574, 20, TextYellow);
    if (button({70, 624, 216, 43}, game_->paused() ? "Tiếp tục" : "Tạm dừng")) {
        stopAI(); game_->pause(!game_->paused()); replayPly_ = -1;
    }
    if (button({70, 680, 216, 43}, "Cài đặt")) openScreen(Screen::Settings);
    if (button({70, 736, 216, 43}, "Về trang chủ")) openDialog(Dialog::Menu);

    bool live = replayPly_ < 0;
    Board replay;
    if (!live) replay = game_->boardAt(static_cast<std::size_t>(replayPly_));
    Camera2D camera{{0, 0}, {0, 0}, 0, 1};
    if (shakeAge_ > 0 && shake_) camera.offset = {std::sin(ambientAge_ * 105) * shakeAge_ * 10, std::cos(ambientAge_ * 89) * shakeAge_ * 7};
    BeginMode2D(camera);
    BoardPresentation presentation;
    presentation.live = live;
    presentation.checked = Rules::inCheck(game_->board(), game_->turn());
    presentation.turn = game_->turn();
    presentation.cursor = cursor_;
    presentation.selected = selected_;
    presentation.legalMoves = legal_;
    if (!game_->history().empty()) presentation.lastMove = game_->history().back().move;
    presentation.animation = animation_;
    presentation.animationAge = animationAge_;
    presentation.time = ambientAge_;
    boardView_.draw(live ? game_->board() : replay, presentation);
    BeginScissorMode(350, 112, 640, 716);
    effects_.draw();
    EndScissorMode();
    EndMode2D();

    panel({1032, 112, 520, 716});
    text("LỊCH SỬ", 1062, 141, 16, TextYellow);
    text("Các nước đã đi", 1062, 174, 27, TextYellow);
    text("#     QUÂN                    NƯỚC ĐI", 1062, 228, 14, Muted);
    DrawLine(1062, 259, 1522, 259, Border);
    const auto& history = game_->history();
    if (CheckCollisionPointRec(mouse_, {1040, 260, 500, 310})) {
        historyOffset_ += static_cast<int>(GetMouseWheelMove() * 2);
        historyOffset_ = std::clamp(historyOffset_, 0, std::max(0, static_cast<int>(history.size()) - 7));
    }
    int begin = std::max(0, static_cast<int>(history.size()) - 7 - historyOffset_);
    for (int index = begin; index < std::min(begin + 7, static_cast<int>(history.size())); ++index) {
        const auto& record = history[static_cast<std::size_t>(index)];
        float top = 276 + (index - begin) * 40.0f;
        if (index % 2 == 0) DrawRectangleRounded({1050, top - 4, 486, 36}, 0.1f, 4, {27, 40, 40, 255});
        text(std::to_string(index + 1), 1062, top, 17, Muted);
        text(std::string(pieceName(record.type)) + " / " + sideName(record.side), 1120, top, 17, TextYellow);
        text(square(record.move.from) + (record.captured ? " x " : " → ") + square(record.move.to), 1360, top, 17, record.captured ? TextYellow : Muted);
    }
    if (history.empty()) {
        centered("Chưa có nước đi.", {1050, 340, 486, 50}, 23, TextYellow);
        centered("Chọn quân để xem các ô có thể đi.", {1050, 380, 486, 40}, 23, TextYellow);
    }
    if (button({1062, 583, 143, 40}, "Lùi nước", false, !history.empty() && !animation_)) {
        stopAI();
        do {
            if (!game_->history().empty()) cursor_ = game_->history().back().move.from;
            if (!game_->undo()) break;
        } while (game_->config().versusAI && game_->turn() != game_->config().humanSide && !game_->history().empty());
        selected_.reset(); legal_.clear(); effects_.clear(); replayPly_ = -1;
        notify("Đã hoàn tác và phục hồi đồng hồ.");
    }
    if (button({1220, 583, 143, 40}, "Xem lại", false, !history.empty() && !animation_)) {
        stopAI(); game_->pause(true); replayPly_ = static_cast<int>(history.size());
    }
    if (button({1378, 583, 143, 40}, "Đầu hàng", false, game_->status() == GameStatus::Playing && !animation_)) openDialog(Dialog::Resign);
    if (replayPly_ >= 0) {
        if (button({1062, 637, 110, 40}, "Trước", false, replayPly_ > 0)) --replayPly_;
        centered(std::to_string(replayPly_) + " / " + std::to_string(history.size()), {1185, 637, 210, 40}, 19, TextYellow);
        if (button({1410, 637, 110, 40}, "Sau", false, replayPly_ < static_cast<int>(history.size()))) ++replayPly_;
    } else {
        if (button({1062, 637, 222, 40}, "Lưu ván cờ", false, !animation_)) openSlots(true);
        if (button({1300, 637, 222, 40}, "Tải ván cờ", false, !animation_)) openSlots(false);
    }
    if (button({1062, 692, 460, 40}, "Đề nghị hòa", false, !game_->config().versusAI && game_->status() == GameStatus::Playing && !animation_)) openDialog(Dialog::Draw);
    text("Lặp thế ba lần: hòa.", 1062, 754, 20, TextYellow);
    text("Không áp dụng luật xử phạt chiếu dai.", 1062, 785, 20, TextYellow);

    if (dialog_ == Dialog::None && screen_ == Screen::Playing) {
        if (IsKeyPressed(KEY_W)) cursor_.row = std::max(0, cursor_.row - 1);
        if (IsKeyPressed(KEY_S)) cursor_.row = std::min(9, cursor_.row + 1);
        if (IsKeyPressed(KEY_A)) cursor_.col = std::max(0, cursor_.col - 1);
        if (IsKeyPressed(KEY_D)) cursor_.col = std::min(8, cursor_.col + 1);
        if (IsKeyPressed(KEY_ENTER)) selectAt(cursor_);
        for (int row = 0; row < 10; ++row) for (int col = 0; col < 9; ++col) {
            Vector2 center = BoardView::point({row, col});
            if (CheckCollisionPointCircle(mouse_, center, 30)) {
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { cursor_ = {row, col}; selectAt(cursor_); }
                const Piece* hovered = (live ? game_->board() : replay).at({row, col});
                if (hovered) {
                    Rectangle tooltip{mouse_.x + 24, mouse_.y - 43, 150, 35};
                    DrawRectangleRounded(tooltip, 0.12f, 6, Ink);
                    centered(std::string(pieceName(hovered->type())) + " / " + sideName(hovered->side()), tooltip, 17, TextYellow);
                }
            }
        }
    }
    if (game_->status() != GameStatus::Playing && !animation_ && replayPly_ < 0) {
        panel({455, 352, 430, 205});
        std::string result = game_->status() == GameStatus::Draw ? "Ván cờ hòa" : (game_->status() == GameStatus::RedWon ? "Bên Đỏ chiến thắng" : "Bên Đen chiến thắng");
        centered(result, {470, 373, 400, 50}, 29, TextYellow);
        centered(game_->reason(), {470, 430, 400, 35}, 21, TextYellow);
        if (button({485, 491, 170, 44}, "Ván mới", true)) { setup_ = game_->config(); screen_ = Screen::Setup; }
        if (button({675, 491, 180, 44}, "Xem lại ván")) { game_->pause(true); replayPly_ = static_cast<int>(history.size()); }
    }
}
void GameUI::drawSettings() {
    panel({360, 125, 880, 690});
    text("Cài đặt", 405, 165, 35, TextYellow);
    text("Điều chỉnh âm thanh và hiệu ứng.", 405, 219, 22, TextYellow);
    const auto volumeRow = [&](const std::string& label, float top, float& value) {
        text(label, 405, top + 10, 22, TextYellow);
        if (button({790, top, 70, 44}, "-")) value = std::max(0.0f, value - 0.1f);
        centered(std::to_string(static_cast<int>(std::round(value * 100))) + "%", {874, top, 160, 44}, 23, TextYellow);
        if (button({1048, top, 70, 44}, "+")) value = std::min(1.0f, value + 0.1f);
    };
    volumeRow("Nhạc nền", 285, musicVolume_);
    volumeRow("Âm thanh", 348, effectsVolume_);
    text("Hiệu ứng hạt", 405, 423, 22, TextYellow);
    if (button({790, 410, 328, 44}, highEffects_ ? "Đầy đủ" : "Nhẹ (truyền thống)")) highEffects_ = !highEffects_;
    text("Rung bàn cờ", 405, 486, 22, TextYellow);
    if (button({790, 473, 328, 44}, shake_ ? "Bật" : "Tắt")) shake_ = !shake_;
    text("Hiệu ứng ánh sáng", 405, 612, 22, TextYellow);
    if (button({790, 599, 328, 44}, bloom_ ? "Bật" : "Tắt", false, shaderReady_)) bloom_ = !bloom_;
    if (button({405, 723, 300, 48}, "Toàn màn hình / F11")) ToggleFullscreen();
    if (button({790, 723, 328, 48}, "Lưu & trở lại", true)) {
        saveSettings(); screen_ = returnScreen_;
        if (game_ && screen_ == Screen::Playing) game_->pause(screenWasPaused_);
    }
    audio_.volumes(musicVolume_, effectsVolume_);
}
void GameUI::drawSlots(bool nativeNameField) {
    panel({360, 143, 880, 648});
    text(saving_ ? "Lưu ván cờ" : "Tải ván cờ", 405, 171, 36, TextYellow);
    const auto nameStart = saveName_.find_first_not_of(NameSpaces);
    if (saving_) {
        text("Tên ván cờ", 405, 221, 20, Muted);
        DrawRectangleRounded(SaveNameField, 0.14f, 6, Ink);
        DrawRectangleRoundedLinesEx(SaveNameField, 0.14f, 6, 1, dialog_ == Dialog::None ? Gold : Border);
        if (!nativeNameField && saveName_.empty()) {
            if (dialog_ == Dialog::None) DrawRectangle(418, 258, 2, 24, TextYellow);
            text("Nhập tên ván cờ", 428, 259, 22, DisabledText);
        } else if (!nativeNameField) {
            auto name = utf8(saveName_);
            if (dialog_ == Dialog::None) name += '|';
            const float nameWidth = MeasureTextEx(resources_.font(), name.c_str(), 22, 0.3f).x;
            const float left = std::min(418.0f, 1165.0f - nameWidth);
            BeginScissorMode(418, 251, 748, 38);
            text(name, left, 259, 22, TextYellow);
            EndScissorMode();
        }
        text(nameStart == std::u32string::npos
            ? "Nhập tên ván cờ để bật nút lưu."
            : "Chọn ô trống để lưu, hoặc ghi đè một ván đã lưu.", 405, 309, 19, Muted);
    } else {
        text("Chọn ván đã lưu để khôi phục lịch sử và đồng hồ.", 405, 231, 21, Muted);
    }
    for (int row = 0; row < SlotsPerPage; ++row) {
        const int slot = slotPage_ * SlotsPerPage + row;
        const auto& name = slotNames_[slot];
        const float top = 346 + row * 75.0f;
        DrawRectangleRounded({405, top, 775, 57}, 0.12f, 6, {54, 25, 22, 255});
        centered(std::to_string(slot + 1), {407, top, 66, 57}, 24, Muted);
        std::string label = name.value_or("Ô lưu trống");
        if (MeasureTextEx(resources_.font(), label.c_str(), 21, 0.3f).x > 470) {
            auto shortened = sf::String::fromUtf8(label.begin(), label.end()).toUtf32();
            do {
                shortened.pop_back();
                label = utf8(shortened) + "…";
            } while (MeasureTextEx(resources_.font(), label.c_str(), 21, 0.3f).x > 470);
        }
        text(label, 483, top + 17, 21, name ? TextYellow : DisabledText);
        const bool enabled = saving_ ? nameStart != std::u32string::npos : name.has_value();
        if (button({973, top + 6, 195, 45}, saving_ ? (name ? "Ghi đè" : "Lưu ván") : "Tải ván",
            saving_ && !name, enabled)) {
            try {
                const auto path = slotPath(slot);
                if (saving_) {
                    const auto nameEnd = saveName_.find_last_not_of(NameSpaces);
                    GameStore::save(*game_, path, utf8(saveName_.substr(nameStart, nameEnd - nameStart + 1)));
                    notify("Đã lưu ván cờ vào ô " + std::to_string(slot + 1) + ".");
                } else {
                    auto loaded = GameStore::load(path);
                    stopAI(); game_ = std::move(loaded); selected_.reset(); legal_.clear(); animation_.reset(); effects_.clear(); historyOffset_ = 0;
                    notify("Đã khôi phục ván cờ.");
                }
                screen_ = Screen::Playing; game_->pause(false); replayPly_ = -1;
                return;
            } catch (const std::exception& error) { notify(std::string("Không thể xử lý tệp: ") + error.what()); }
        }
    }
    constexpr int PageCount = SlotCount / SlotsPerPage;
    const bool previousPage = button({405, 657, 180, 44}, "Trang trước", false, slotPage_ > 0);
    const bool nextPage = button({1000, 657, 180, 44}, "Trang sau", false, slotPage_ + 1 < PageCount);
    centered("Trang " + std::to_string(slotPage_ + 1) + " / " + std::to_string(PageCount), {585, 657, 415, 44}, 21, Muted);
    if (previousPage) --slotPage_;
    if (nextPage) ++slotPage_;
    if (button({405, 721, 775, 44}, "Trở lại")) {
        screen_ = returnScreen_;
        if (game_ && screen_ == Screen::Playing) game_->pause(screenWasPaused_);
    }
}
void GameUI::drawDialog() {
    DrawRectangle(0, 0, static_cast<int>(Width), static_cast<int>(Height), Fade(BLACK, 0.66f));
    panel({450, 300, 700, 280});
    std::string title = dialog_ == Dialog::Quit ? "Thoát trò chơi?" : dialog_ == Dialog::Menu ? "Trở về trang chủ?" : dialog_ == Dialog::Resign ? "Xác nhận đầu hàng?" : "Hai bên đồng ý hòa?";
    centered(title, {470, 333, 660, 55}, 30, TextYellow);
    centered(dialog_ == Dialog::Quit ? "Hãy lưu ván trước khi thoát để chơi tiếp lần sau." : "Ván cờ được tạm dừng trong lúc xác nhận.", {470, 407, 660, 35}, 22, TextYellow);
    if (button({490, 491, 290, 48}, "Hủy", false, true, true)) {
        dialog_ = Dialog::None;
        if (game_ && screen_ == Screen::Playing) game_->pause(dialogWasPaused_);
    }
    if (button({820, 491, 290, 48}, "Xác nhận", true, true, true)) {
        if (dialog_ == Dialog::Quit) close_ = true;
        if (dialog_ == Dialog::Menu) screen_ = Screen::Menu;
        if (dialog_ == Dialog::Resign && game_) { game_->resign(game_->config().versusAI ? game_->config().humanSide : game_->turn()); audio_.play("lose"); }
        if (dialog_ == Dialog::Draw && game_) { game_->agreeDraw(); audio_.play("win"); }
        dialog_ = Dialog::None;
    }
}
void GameUI::frame(float elapsed) {
    PollInput();
    ambientAge_ += elapsed;
    messageAge_ = std::max(0.0f, messageAge_ - elapsed);
    audio_.update();
    const bool toggleFullscreen = IsKeyPressed(KEY_F11);
    const bool editingName = screen_ == Screen::Slots && saving_ && dialog_ == Dialog::None;
    if ((!editingName && IsKeyPressed(KEY_Q)) || WindowShouldClose()) openDialog(Dialog::Quit);
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (dialog_ != Dialog::None) { dialog_ = Dialog::None; if (game_ && screen_ == Screen::Playing) game_->pause(dialogWasPaused_); }
        else if (screen_ == Screen::Playing && selected_) { selected_.reset(); legal_.clear(); }
        else if (screen_ == Screen::Playing) { stopAI(); game_->pause(!game_->paused()); replayPly_ = -1; }
        else if (screen_ == Screen::Setup) screen_ = Screen::Menu;
        else if (screen_ != Screen::Menu) { screen_ = returnScreen_; if (game_ && screen_ == Screen::Playing) game_->pause(screenWasPaused_); }
    }
    if (screen_ == Screen::Playing && game_ && !game_->paused() && dialog_ == Dialog::None) {
        if (animation_) {
            animationAge_ += elapsed;
            if (animationAge_ >= animationLength_) animation_.reset();
        } else if (game_->tick(elapsed)) { stopAI(); audio_.play("lose"); notify("Hết thời gian."); }
        effects_.update(elapsed);
        shakeAge_ = std::max(0.0f, shakeAge_ - elapsed);
        updateAI();
    }
    float scale = std::min(GetScreenWidth() / Width, GetScreenHeight() / Height);
    Vector2 offset{(GetScreenWidth() - Width * scale) / 2, (GetScreenHeight() - Height * scale) / 2};
    bool nativeNameField = false;
    if (screen_ == Screen::Slots && saving_ && dialog_ == Dialog::None) {
        const Rectangle bounds{offset.x + (SaveNameField.x + 9) * scale, offset.y + SaveNameField.y * scale,
            (SaveNameField.width - 18) * scale, SaveNameField.height * scale};
        nativeNameField = UpdateNativeTextField(bounds, 22 * scale, saveName_, nameCharacter, MaxSaveNameLength);
        if (!nativeNameField) editSaveName();
    } else {
        CloseNativeTextField();
    }
    Vector2 realMouse = GetMousePosition();
    mouse_ = {(realMouse.x - offset.x) / scale, (realMouse.y - offset.y) / scale};
    BeginTextureMode(canvas_);
    background(screen_ == Screen::Menu);
    switch (screen_) {
        case Screen::Menu: drawMenu(); break;
        case Screen::About: drawAbout(); break;
        case Screen::Setup: drawSetup(); break;
        case Screen::Playing: drawPlaying(); break;
        case Screen::Settings: drawSettings(); break;
        case Screen::Slots: drawSlots(nativeNameField); break;
    }
    if (messageAge_ > 0) {
        DrawRectangleRounded({370, 82, 860, 34}, 0.15f, 6, Ink);
        centered(message_, {378, 84, 844, 29}, 22, TextYellow);
    }
    if (dialog_ != Dialog::None) drawDialog();
    EndTextureMode();
    BeginDrawing();
    ClearBackground(BLACK);
    if (bloom_ && shaderReady_) BeginShaderMode(shader_);
    DrawTexturePro(canvas_.texture, {0, 0, Width, Height}, {offset.x, offset.y, Width * scale, Height * scale}, {0, 0}, 0, WHITE);
    if (bloom_ && shaderReady_) EndShaderMode();
    EndDrawing();
    if (nativeNameField && screen_ != Screen::Slots) CloseNativeTextField();
    if (toggleFullscreen) ToggleFullscreen();
}
}
