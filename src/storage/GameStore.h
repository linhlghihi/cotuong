#pragma once
#include "core/Game.h"
#include <filesystem>
#include <memory>

namespace chess {
class GameStore {
public:
    static void save(const Game& game, const std::filesystem::path& path);
    static std::unique_ptr<Game> load(const std::filesystem::path& path);
    static std::filesystem::path userDirectory();
};
}
