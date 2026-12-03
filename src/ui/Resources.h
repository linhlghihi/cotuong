#pragma once
#include "core/Types.h"
#include "ui/Graphics.h"
#include <filesystem>
#include <map>
#include <string>

namespace chess::ui {
class Resources {
public:
    explicit Resources(std::filesystem::path root);
    ~Resources();
    Resources(const Resources&) = delete;
    Resources& operator=(const Resources&) = delete;
    Texture2D texture(const std::string& name);
    Texture2D pieceTexture(Side side, PieceType type);
    const Font& font() const { return font_; }
    const Font& chinese() const { return chinese_; }
    const std::filesystem::path& root() const { return root_; }
private:
    std::filesystem::path root_;
    Font font_{};
    Font chinese_{};
    std::map<std::string, Texture2D> textures_;
};
class AudioManager {
public:
    explicit AudioManager(const std::filesystem::path& root);
    ~AudioManager();
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;
    void play(const std::string& name);
    void update();
    void volumes(float music, float effects);
private:
    struct SoundEntry {
        sf::SoundBuffer buffer;
        std::unique_ptr<sf::Sound> sound;
    };
    std::map<std::string, std::unique_ptr<SoundEntry>> sounds_;
    std::unique_ptr<sf::Music> music_;
    bool enabled_ = false;
    float effectsVolume_ = 0.7f;
};
}
