#include "ui/GameUI.h"
#include <filesystem>
#include <iostream>
#include <string>
#include <algorithm>
#include <chrono>
#include <numeric>
#include <vector>

using namespace chess::ui;

int main(int argc, char** argv) {
    bool smoke = false, demo = false, vsync = true, msaa = true;
    std::string screenshot;
    for (int index = 1; index < argc; ++index) {
        std::string argument = argv[index];
        if (argument == "--smoke") smoke = true;
        if (argument == "--no-vsync") vsync = false;
        if (argument == "--no-msaa") msaa = false;
        if (argument == "--demo") demo = true;
        if (argument == "--screenshot" && index + 1 < argc) screenshot = argv[++index];
    }
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | (msaa ? FLAG_MSAA_4X_HINT : 0) | (vsync ? FLAG_VSYNC_HINT : 0));
    InitWindow(1440, 810, "Co Tuong");
    SetWindowMinSize(1280, 720);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    int result = 0;
    try {
        std::filesystem::path assets = std::filesystem::path(GetApplicationDirectory()) / "assets";
        if (!std::filesystem::exists(assets / "fonts/NotoSans.ttf")) throw std::runtime_error("Missing assets next to executable");
        {
            chess::ui::GameUI application(assets);
            if (demo) application.startDemo();
            int frames = 0;
            std::vector<double> samples;
            double displaySeconds = 0;
            while (!application.shouldClose()) {
                float elapsed = GetFrameTime();
                const auto begin = std::chrono::steady_clock::now();
                application.frame(elapsed);
                const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
                ++frames;
                if (smoke && frames > 30) { samples.push_back(seconds); displaySeconds += GetDisplayTime(); }
                if (demo && frames == 60) application.advanceDemo();
                if (frames == 68 && !screenshot.empty()) {
                    Image capture = LoadImageFromScreen();
                    ExportImage(capture, screenshot.c_str());
                    UnloadImage(capture);
                }
                if (smoke && frames >= 300) break;
            }
            if (smoke && !samples.empty()) {
                const double total = std::accumulate(samples.begin(), samples.end(), 0.0);
                std::sort(samples.begin(), samples.end());
                const double count = static_cast<double>(samples.size());
                std::cout << "Performance build: 2026-12-05-ui1\n"
                          << "Scene: " << (demo ? "board" : "menu")
                          << ", VSync: " << vsync << ", MSAA: " << msaa << '\n'
                          << "Smoke average FPS (after warmup): " << count / total << '\n'
                          << "Frame ms mean/p95/max: " << total * 1000 / count << " / "
                          << samples[static_cast<std::size_t>((count-1)*0.95)] * 1000 << " / "
                          << samples.back() * 1000 << '\n'
                          << "Work outside display (ms/frame): " << (total-displaySeconds)*1000/count << '\n'
                          << "Display + driver/sync/cap wait (ms/frame): " << displaySeconds*1000/count << '\n';
            }
        }
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; result = 1; }
    CloseWindow();
    return result;
}
