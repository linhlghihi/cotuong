#include "storage/GameStore.h"
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <memory>
#include <stdexcept>

namespace chess {
namespace {
void require(bool condition) { if (!condition) throw std::runtime_error("Tệp lưu không hợp lệ hoặc không được hỗ trợ."); }
bool validMinutes(int minutes) { return minutes == 0 || minutes == 5 || minutes == 10 || minutes == 15; }
}
std::filesystem::path GameStore::userDirectory() {
#if defined(_WIN32) && defined(_MSC_VER)
    wchar_t* value = nullptr;
    const auto status = _wdupenv_s(&value, nullptr, L"LOCALAPPDATA");
    const std::unique_ptr<wchar_t, decltype(&std::free)> root(value, &std::free);
    if (status != 0 || !root) throw std::runtime_error("Không tìm thấy thư mục người dùng.");
    return std::filesystem::path(root.get()) / "CoTuong";
#else
#ifdef _WIN32
    const char* root = std::getenv("LOCALAPPDATA");
#else
    const char* root = std::getenv("HOME");
#endif
    if (!root) throw std::runtime_error("Không tìm thấy thư mục người dùng.");
#ifdef _WIN32
    return std::filesystem::path(root) / "CoTuong";
#elif defined(__APPLE__)
    return std::filesystem::path(root) / "Library" / "Application Support" / "CoTuong";
#else
    return std::filesystem::path(root) / ".local" / "share" / "CoTuong";
#endif
#endif
}
void GameStore::save(const Game& game, const std::filesystem::path& path) {
    if (!path.parent_path().empty()) std::filesystem::create_directories(path.parent_path());
    auto temporary = path;
    temporary += ".tmp";
    std::ofstream output(temporary);
    require(static_cast<bool>(output));
    const auto& config = game.config();
    output << "COTUONG 1\n" << config.versusAI << ' ' << static_cast<int>(config.humanSide) << ' '
        << static_cast<int>(config.difficulty) << ' ' << static_cast<int>(config.handicap) << ' '
        << static_cast<int>(config.handicapSide) << ' ' << config.minutes << '\n';
    output << game.history().size() << '\n' << std::setprecision(17);
    for (const auto& record : game.history())
        output << record.move.from.row << ' ' << record.move.from.col << ' ' << record.move.to.row << ' ' << record.move.to.col
               << ' ' << record.clockBefore[0] << ' ' << record.clockBefore[1] << '\n';
    output << game.clock().values()[0] << ' ' << game.clock().values()[1] << '\n'
           << static_cast<int>(game.status()) << ' ' << std::quoted(game.reason()) << '\n';
    output.close();
    require(!output.fail());
    auto backup = path;
    backup += ".bak";
    bool existing = std::filesystem::exists(path);
    if (existing) {
        std::filesystem::copy_file(path, backup, std::filesystem::copy_options::overwrite_existing);
        std::filesystem::remove(path);
    }
    try { std::filesystem::rename(temporary, path); }
    catch (...) {
        if (existing) std::filesystem::copy_file(backup, path, std::filesystem::copy_options::overwrite_existing);
        throw;
    }
    if (existing) std::filesystem::remove(backup);
}
std::unique_ptr<Game> GameStore::load(const std::filesystem::path& path) {
    require(std::filesystem::file_size(path) <= 2 * 1024 * 1024);
    std::ifstream input(path);
    std::string magic;
    int version = 0;
    input >> magic >> version;
    require(magic == "COTUONG" && version == 1);
    int ai = 0, human = 0, difficulty = 0, handicap = 0, handicapSide = 0, minutes = 0;
    input >> ai >> human >> difficulty >> handicap >> handicapSide >> minutes;
    require(input.good() && ai >= 0 && ai <= 1 && human >= 0 && human <= 1 && difficulty >= 0 && difficulty <= 2 &&
        handicap >= 0 && handicap <= 3 && handicapSide >= 0 && handicapSide <= 1 && validMinutes(minutes));
    GameConfig config{ai != 0, static_cast<Side>(human), static_cast<Difficulty>(difficulty),
        static_cast<Handicap>(handicap), static_cast<Side>(handicapSide), minutes};
    auto game = std::make_unique<Game>(config);
    int count = 0;
    input >> count;
    require(input.good() && count >= 0 && count <= 10000);
    std::array<double, 2> previous{minutes * 60.0, minutes * 60.0};
    for (int index = 0; index < count; ++index) {
        Move move;
        std::array<double, 2> clock{};
        input >> move.from.row >> move.from.col >> move.to.row >> move.to.col >> clock[0] >> clock[1];
        require(input.good() && clock[0] <= previous[0] && clock[1] <= previous[1]);
        game->restoreClock(clock);
        require(minutes == 0 || clock[static_cast<int>(game->turn())] > 0);
        require(game->tryMove(move).accepted);
        previous = clock;
    }
    std::array<double, 2> clock{};
    int status = 0;
    std::string reason;
    input >> clock[0] >> clock[1] >> status >> std::quoted(reason);
    require(!input.fail() && clock[0] <= previous[0] && clock[1] <= previous[1] && status >= 0 && status <= 3);
    game->restoreClock(clock);
    if (game->status() == GameStatus::Playing && status != 0) {
        if (reason == "Đầu hàng" && (status == 1 || status == 2)) game->resign(status == 1 ? Side::Black : Side::Red);
        else if (reason == "Hai bên đồng ý hòa" && status == 3 && !config.versusAI) game->agreeDraw();
        else if (reason == "Hết thời gian" && minutes > 0 && clock[static_cast<int>(game->turn())] == 0) game->tick(0);
        else require(false);
    }
    require(static_cast<int>(game->status()) == status && game->reason() == reason);
    require(status != 0 || minutes == 0 || clock[static_cast<int>(game->turn())] > 0);
    input >> std::ws;
    require(input.eof());
    return game;
}
}
