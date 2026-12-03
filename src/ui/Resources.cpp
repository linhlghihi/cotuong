#include "ui/Resources.h"
#include <algorithm>
#include <stdexcept>
#include <vector>

namespace chess::ui {
namespace {
// Ordered to match PieceType; the legacy artwork calls a rook "chariot".
constexpr const char* PieceTextures[] = {
    "general", "advisor", "elephant", "horse", "chariot", "cannon", "soldier"
};
}
Resources::Resources(std::filesystem::path root) : root_(std::move(root)) {
    font_ = LoadFont((root_ / "fonts/NotoSans.ttf").string().c_str());
    chinese_ = LoadFont((root_ / "fonts/NotoSerifCJK.otf").string().c_str());
    texture("board");
    texture("menu");
    for (Side side : {Side::Red, Side::Black}) {
        for (int type = 0; type < 7; ++type) pieceTexture(side, static_cast<PieceType>(type));
    }
}
Resources::~Resources() {
    for (auto& item : textures_) if (item.second.id) UnloadTexture(item.second);
    UnloadFont(chinese_);
    UnloadFont(font_);
}
Texture2D Resources::texture(const std::string& name) {
    auto found = textures_.find(name);
    if (found != textures_.end()) return found->second;
    Texture2D result = LoadTexture((root_ / "textures" / (name + ".png")).string().c_str());
    if (result.id) SetTextureFilter(result, TEXTURE_FILTER_BILINEAR);
    textures_[name] = result;
    return result;
}
Texture2D Resources::pieceTexture(Side side, PieceType type) {
    return texture(std::string(side == Side::Red ? "red_" : "black_") + PieceTextures[static_cast<int>(type)]);
}
AudioManager::AudioManager(const std::filesystem::path& root) {
    enabled_ = true;
    for (const char* name : {"select", "move", "invalid", "capture", "check", "win", "lose", "menu"}) {
        auto path = root / "audio" / (std::string(name) + ".wav");
        if (!std::filesystem::exists(path)) continue;
        auto entry = std::make_unique<SoundEntry>();
        if (entry->buffer.loadFromFile(path)) {
            entry->sound = std::make_unique<sf::Sound>(entry->buffer);
            sounds_[name] = std::move(entry);
        }
    }
    auto music = std::make_unique<sf::Music>();
    if (music->openFromFile(root / "audio/ambient.wav")) {
        music_ = std::move(music);
        music_->setLooping(true);
        music_->setVolume(25);
        music_->play();
    }
    volumes(0.25f, effectsVolume_);
}
AudioManager::~AudioManager() = default;
void AudioManager::play(const std::string& name) {
    auto found = sounds_.find(name);
    if (found != sounds_.end()) {
        found->second->sound->setVolume(effectsVolume_ * 100);
        found->second->sound->play();
    }
}
void AudioManager::update() {} // SFML streams audio on its own thread.
void AudioManager::volumes(float music, float effects) {
    effectsVolume_ = std::clamp(effects, 0.0f, 1.0f);
    if (music_) music_->setVolume(std::clamp(music, 0.0f, 1.0f) * 100);
}
}
