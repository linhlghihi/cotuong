#include "ui/GameUI.h"
#include <iostream>
#include <set>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <string_view>

using namespace chess;
using namespace chess::ui;
namespace {
int checks = 0;
void require(bool result, const char* message) {
    ++checks;
    if (!result) throw std::runtime_error(message);
}
void frames(GameUI& app, int count) { for (int index = 0; index < count; ++index) app.frame(1.0f / 60); }
void clickPixels(GameUI& app, int x, int y) {
    InjectEvent(sf::Event::MouseMoved{{x, y}});
    InjectEvent(sf::Event::MouseButtonPressed{sf::Mouse::Button::Left, {x, y}});
    app.frame(1.0f / 60);
    InjectEvent(sf::Event::MouseButtonReleased{sf::Mouse::Button::Left, {x, y}});
    app.frame(1.0f / 60);
}
void click(GameUI& app, int x, int y) {
    const float scale = std::min(GetScreenWidth() / 1600.0f, GetScreenHeight() / 900.0f);
    clickPixels(app, int(std::round((GetScreenWidth()-1600*scale)/2+x*scale)),
        int(std::round((GetScreenHeight()-900*scale)/2+y*scale)));
}
void key(GameUI& app, sf::Keyboard::Key code) {
    InjectEvent(sf::Event::KeyPressed{code});
    app.frame(1.0f / 60);
    InjectEvent(sf::Event::KeyReleased{code});
    app.frame(1.0f / 60);
}
void type(GameUI& app, std::u32string_view value) {
    for (char32_t character : value) InjectEvent(sf::Event::TextEntered{character});
    app.frame(1.0f / 60);
}
}
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    auto directory = std::filesystem::temp_directory_path() / ("cotuong-ui-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    InitWindow(1600, 900, "CoTuong UI integration tests");
    SetExitKey(KEY_NULL);
    EnableTestInput(true);
    SetTargetFPS(60);
    int result = 0;
    try {
        {
            Resources resources(argv[1]);
            std::set<unsigned> ids;
            for (const char* name : {"board", "menu", "red_general", "red_advisor", "red_elephant",
                    "red_horse", "red_chariot", "red_cannon", "red_soldier", "black_general",
                    "black_advisor", "black_elephant", "black_horse", "black_chariot", "black_cannon", "black_soldier"}) {
                auto texture = resources.texture(name);
                require(texture.id != 0 && texture.width > 0 && texture.height > 0, "legacy texture loaded");
                require(ids.insert(texture.id).second, "legacy textures are distinct");
            }
            require(resources.pieceTexture(Side::Red, PieceType::Rook).id == resources.texture("red_chariot").id,
                "red rook uses chariot sprite");
            require(resources.pieceTexture(Side::Black, PieceType::Rook).id == resources.texture("black_chariot").id,
                "black rook uses chariot sprite");
        }
        std::filesystem::create_directories(directory);
        { std::ofstream settings(directory / "settings.txt"); settings << "0.25 0.7 1 0 1 0"; }
        GameUI app(argv[1], directory);
        frames(app, 2);
        click(app, 200, 490);
        require(app.screen() == Screen::Setup, "menu to setup");
        click(app, 900, 750);
        require(app.game() && app.screen() == Screen::Playing, "start game");
        click(app, 475, 630);
        click(app, 475, 175);
        frames(app, 40);
        require(app.game()->history().size() == 1 && app.game()->history().back().captured != nullptr, "mouse capture and FX");
        click(app, 1130, 605);
        require(app.game()->history().empty(), "undo via UI");
        key(app, KEY_ENTER);
        key(app, KEY_W);
        key(app, KEY_ENTER);
        frames(app, 20);
        require(app.game()->history().size() == 1, "keyboard move");
        click(app, 178, 645);
        require(app.game()->paused(), "pause");
        click(app, 178, 645);
        require(!app.game()->paused(), "resume");
        auto savedKey = app.game()->board().key(app.game()->turn());
        click(app, 1160, 660);
        require(app.screen() == Screen::Slots, "save screen");
        click(app, 1060, 374);
        require(app.screen() == Screen::Slots && !std::filesystem::exists(directory / "slot1.ctg"), "save requires a name");
        key(app, KEY_Q);
        type(app, U"  Quân Đỏx");
        key(app, sf::Keyboard::Key::Backspace);
        type(app, U"  ");
        click(app, 1060, 374);
        require(app.screen() == Screen::Playing && GameStore::savedName(directory / "slot1.ctg") == "Quân Đỏ",
            "save Vietnamese name and trim spaces without opening quit dialog");
        click(app, 1160, 660);
        type(app, U"Ván cuối trang");
        click(app, 1090, 679);
        click(app, 1090, 679);
        click(app, 1060, 599);
        require(GameStore::savedName(directory / "slot12.ctg") == "Ván cuối trang", "save to slot 12");
        require(GameStore::savedName(directory / "slot1.ctg") == "Quân Đỏ", "saving another slot preserves first name");
        click(app, 410, 370);
        click(app, 410, 435);
        frames(app, 20);
        require(app.game()->history().size() == 2, "black move");
        click(app, 1410, 660);
        click(app, 1090, 679);
        click(app, 1090, 679);
        click(app, 1060, 599);
        require(app.game()->board().key(app.game()->turn()) == savedKey, "load slot 12 restores game");
        click(app, 1290, 605);
        require(app.game()->paused(), "replay pauses");
        click(app, 1120, 655);
        click(app, 178, 645);
        require(!app.game()->paused(), "leave replay");
        click(app, 178, 700);
        require(app.screen() == Screen::Settings, "settings screen");
        click(app, 950, 490);
        click(app, 950, 620);
        click(app, 950, 745);
        require(app.screen() == Screen::Playing && !app.game()->paused(), "settings returns");
        click(app, 1430, 605);
        click(app, 950, 515);
        require(app.game()->status() == GameStatus::RedWon, "resign confirmation");
        click(app, 570, 515);
        require(app.screen() == Screen::Setup, "new game from result");
        click(app, 900, 285);
        click(app, 900, 408);
        click(app, 900, 750);
        frames(app, 100);
        require(app.game()->config().versusAI && app.game()->config().humanSide == Side::Black, "AI configuration");
        require(app.game()->history().size() == 1 && app.game()->turn() == Side::Black, "AI asynchronous opening");
        SetWindowSize(1280, 720);
        frames(app, 3);
        clickPixels(app, 328, 296);
        clickPixels(app, 328, 348);
        frames(app, 70);
        require(app.game()->history().size() >= 2, "scaled mouse coordinates");
        key(app, KEY_F11);
        frames(app, 3);
        require(GetScreenWidth() > 0 && GetScreenHeight() > 0, "fullscreen renders");
        key(app, KEY_F11);
        frames(app, 3);
        require(GetScreenWidth() == 1280 && GetScreenHeight() == 720, "fullscreen restores window size");
        key(app, KEY_Q);
        click(app, 950, 515);
        require(app.shouldClose(), "quit confirmation");
        std::cout << "Passed " << checks << " UI integration checks\n";
    } catch (const std::exception& error) { std::cerr << "UI FAIL: " << error.what() << '\n'; result = 1; }
    CloseWindow();
    std::filesystem::remove_all(directory);
    return result;
}
