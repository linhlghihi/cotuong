#pragma once
// Small drawing facade backed entirely by SFML 3. No raylib dependency.
// Keeps screen layout separate from SFML window/resource ownership.
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <memory>
#include <string>
#include <vector>

namespace chess::ui {
struct Vector2 { float x = 0, y = 0; };
struct Rectangle { float x, y, width, height; };
using Color = sf::Color;
inline const Color WHITE{255,255,255}, BLACK{0,0,0}, RED{230,41,55};
inline const Color GOLD{255,203,0}, BLANK{0,0,0,0};
struct Texture2D {
    unsigned id = 0;
    int width = 0, height = 0;
    std::shared_ptr<sf::Texture> native;
    std::shared_ptr<sf::RenderTexture> render;
    const sf::Texture& get() const { return render ? render->getTexture() : *native; }
};
struct FontData;
struct Font { std::shared_ptr<FontData> data; };
struct RenderTexture2D { Texture2D texture; };
struct Shader { unsigned id = 0; std::shared_ptr<sf::Shader> native; };
struct Camera2D { Vector2 offset, target; float rotation, zoom; };
using Image = sf::Image;
constexpr unsigned FLAG_WINDOW_RESIZABLE=1, FLAG_MSAA_4X_HINT=2, FLAG_VSYNC_HINT=4;
constexpr int TEXTURE_FILTER_BILINEAR=1, BLEND_ADDITIVE=1;
constexpr auto KEY_NULL=sf::Keyboard::Key::Unknown, KEY_ENTER=sf::Keyboard::Key::Enter,
    KEY_ESCAPE=sf::Keyboard::Key::Escape, KEY_W=sf::Keyboard::Key::W,
    KEY_A=sf::Keyboard::Key::A, KEY_S=sf::Keyboard::Key::S, KEY_D=sf::Keyboard::Key::D,
    KEY_Q=sf::Keyboard::Key::Q, KEY_F11=sf::Keyboard::Key::F11;
constexpr auto MOUSE_BUTTON_LEFT=sf::Mouse::Button::Left;
void SetConfigFlags(unsigned flags);
void InitWindow(int width, int height, const char* title);
void CloseWindow();
void SetWindowSize(int width, int height);
void SetWindowMinSize(int width, int height);
void SetExitKey(sf::Keyboard::Key key);
void SetTargetFPS(int fps);
void ToggleFullscreen();
int GetScreenWidth();
int GetScreenHeight();
float GetFrameTime();
// Wall time in display(), including swap/driver waits and the optional FPS cap.
float GetDisplayTime();
const char* GetApplicationDirectory();
void PollInput();
bool WindowShouldClose();
bool IsKeyPressed(sf::Keyboard::Key key);
bool IsMouseButtonPressed(sf::Mouse::Button button);
Vector2 GetMousePosition();
float GetMouseWheelMove();
const std::vector<sf::Event>& GetTextInput();
bool UpdateNativeTextField(Rectangle bounds, float textSize, std::u32string& value,
    bool (*acceptsCharacter)(char32_t), std::size_t maxLength);
void CloseNativeTextField();
// Tests inject actual SFML event types through the same handler as OS events.
void EnableTestInput(bool enabled);
void InjectEvent(const sf::Event& event);
Color Fade(Color color, float opacity);
bool CheckCollisionPointRec(Vector2 point, Rectangle rect);
bool CheckCollisionPointCircle(Vector2 point, Vector2 center, float radius);
Texture2D LoadTexture(const char* path);
void UnloadTexture(Texture2D& texture);
void SetTextureFilter(Texture2D texture, int filter);
Font LoadFont(const char* path);
void UnloadFont(Font& font);
RenderTexture2D LoadRenderTexture(int width, int height);
void UnloadRenderTexture(RenderTexture2D& texture);
Shader LoadShader(const char* vertex, const char* fragment);
void UnloadShader(Shader& shader);
void BeginShaderMode(Shader shader);
void EndShaderMode();
void BeginDrawing();
void EndDrawing();
void BeginTextureMode(RenderTexture2D texture);
void EndTextureMode();
void ClearBackground(Color color);
void BeginMode2D(Camera2D camera);
void EndMode2D();
void BeginScissorMode(int x,int y,int width,int height);
void EndScissorMode();
void BeginBlendMode(int mode);
void EndBlendMode();
void DrawTexturePro(Texture2D texture, Rectangle source, Rectangle destination, Vector2 origin, float rotation, Color tint);
void DrawTextEx(const Font& font, const char* value, Vector2 position, float size, float spacing, Color color);
Vector2 MeasureTextEx(const Font& font, const char* value, float size, float spacing);
void DrawRectangle(int x,int y,int width,int height,Color color);
void DrawRectangleLinesEx(Rectangle rect,float thickness,Color color);
void DrawRectangleRounded(Rectangle rect,float roundness,int segments,Color color);
void DrawRectangleRoundedLinesEx(Rectangle rect,float roundness,int segments,float thickness,Color color);
void DrawLine(int x1,int y1,int x2,int y2,Color color);
void DrawLineEx(Vector2 from,Vector2 to,float thickness,Color color);
void DrawCircleV(Vector2 center,float radius,Color color);
void DrawCircleLines(int x,int y,float radius,Color color);
void DrawRing(Vector2 center,float inner,float outer,float start,float end,int segments,Color color);
Image LoadImageFromScreen();
bool ExportImage(const Image& image,const char* path);
void UnloadImage(Image& image);
}
