#pragma once
#include "core/Game.h"
#include <filesystem>
#include <memory>
#include <string>

namespace chess {
class GameStore {
public:
    static void save(const Game& game, const std::filesystem::path& path, const std::string& name = {});
    static std::unique_ptr<Game> load(const std::filesystem::path& path);
    static std::string savedName(const std::filesystem::path& path);
    static std::filesystem::path userDirectory();
};
}
