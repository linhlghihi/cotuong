#pragma once
#include "ui/Resources.h"
#include "ui/Effects.h"
#include "ui/BoardView.h"
#include "ai/Strategy.h"
#include "storage/GameStore.h"
#include <array>
#include <future>
#include <optional>

namespace chess::ui {
enum class Screen { Menu, Setup, Playing, Slots, Settings, About };
enum class Dialog { None, Quit, Menu, Resign, Draw };
class GameUI {
public:
    explicit GameUI(const std::filesystem::path& assets, const std::filesystem::path& dataDirectory = {});
    ~GameUI();
    void frame(float elapsed);
    bool shouldClose() const { return close_; }
    const Game* game() const { return game_.get(); }
    Screen screen() const { return screen_; }
    void startDemo();
    void advanceDemo();
private:
    Resources resources_;
    BoardView boardView_;
    AudioManager audio_;
    EffectManager effects_;
    RenderTexture2D canvas_{};
    std::unique_ptr<Game> game_;
    GameConfig setup_;
    Screen screen_ = Screen::Menu;
    Screen returnScreen_ = Screen::Menu;
    Dialog dialog_ = Dialog::None;
    Vector2 mouse_{};
    Position cursor_{9, 0};
    std::optional<Position> selected_;
    std::vector<Move> legal_;
    std::optional<Move> animation_;
    float animationAge_ = 0;
    float animationLength_ = 0;
    float shakeAge_ = 0;
    float messageAge_ = 0;
    float ambientAge_ = 0;
    std::string message_;
    int historyOffset_ = 0;
    int replayPly_ = -1;
    bool saving_ = false;
    static constexpr int SlotsPerPage = 4;
    static constexpr int SlotCount = 12;
    std::array<std::optional<std::string>, SlotCount> slotNames_{};
    std::u32string saveName_;
    int slotPage_ = 0;
    bool screenWasPaused_ = false;
    bool dialogWasPaused_ = false;
    bool close_ = false;
    bool highEffects_ = false;
    bool shake_ = false;
    bool bloom_ = false;
    float musicVolume_ = 0.25f;
    float effectsVolume_ = 0.7f;
    Shader shader_{};
    bool shaderReady_ = false;
    std::future<std::optional<Move>> aiResult_;
    std::atomic_bool cancelAI_{false};
    std::string aiBoardKey_;
    std::filesystem::path userDirectory_;
    bool humanTurn() const;
    void stopAI();
    void updateAI();
    void startGame();
    void executeMove(Move move);
    void selectAt(Position position);
    void refreshLegal();
    void notify(std::string message);
    void openDialog(Dialog dialog);
    void openScreen(Screen screen);
    void openSlots(bool saving);
    std::filesystem::path slotPath(int slot) const;
    void editSaveName();
    void loadSettings();
    void saveSettings();
    void drawMenu();
    void drawAbout();
    void drawSetup();
    void drawPlaying();
    void drawSettings();
    void drawSlots(bool nativeNameField);
    void drawDialog();
    void background(bool menu);
    void text(const std::string& value, float x, float y, float size, Color color) const;
    void centered(const std::string& value, Rectangle bounds, float size, Color color) const;
    bool button(Rectangle bounds, const std::string& label, bool primary = false, bool enabled = true, bool modal = false);
    void panel(Rectangle bounds) const;
};
}
