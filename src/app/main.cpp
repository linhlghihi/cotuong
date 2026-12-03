#include "ui/GameUI.h"
#include <filesystem>
#include <iostream>
#include <string>

using namespace chess::ui;

int main(int argc, char** argv) {
    bool smoke = false, demo = false;
    std::string screenshot;
    for (int index = 1; index < argc; ++index) {
        std::string argument = argv[index];
        if (argument == "--smoke") smoke = true;
        if (argument == "--demo") demo = true;
        if (argument == "--screenshot" && index + 1 < argc) screenshot = argv[++index];
    }
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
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
            double measuredSeconds = 0;
            while (!application.shouldClose()) {
                float elapsed = GetFrameTime();
                application.frame(elapsed);
                ++frames;
                if (frames > 10) measuredSeconds += elapsed;
                if (demo && frames == 60) application.advanceDemo();
                if (frames == 68 && !screenshot.empty()) {
                    Image capture = LoadImageFromScreen();
                    ExportImage(capture, screenshot.c_str());
                    UnloadImage(capture);
                }
                if (smoke && frames >= 100) break;
            }
            if (smoke && measuredSeconds > 0)
                std::cout << "Smoke average FPS (after warmup): " << (frames - 10) / measuredSeconds << '\n';
        }
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; result = 1; }
    CloseWindow();
    return result;
}
