#include "ui/Graphics.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>
#include <vector>
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#elif defined(_WIN32)
#define NOMINMAX
#include <windows.h>
// WinUser defines DrawTextEx as DrawTextExW/A; keep our drawing function name.
#ifdef DrawTextEx
#undef DrawTextEx
#endif
#else
#include <unistd.h>
#endif

namespace chess::ui {
#if defined(__APPLE__)
bool UpdateMacTextField(sf::WindowHandle handle, sf::Vector2u renderSize, Rectangle bounds, float textSize, std::u32string& value,
    bool (*acceptsCharacter)(char32_t), std::size_t maxLength);
#endif

struct FontData {
    struct TextEntry {
        sf::Text text;
        std::uint64_t lastUsed;
    };

    sf::Font font;
    std::map<std::tuple<std::string, unsigned, float>, TextEntry> texts;
    std::uint64_t textAccessCount = 0;
};

namespace {
std::unique_ptr<sf::RenderWindow> window;
sf::RenderTarget* target = nullptr;
std::shared_ptr<sf::RenderTexture> canvas;
sf::RenderStates states;
sf::View priorCamera, priorScissor;
sf::Clock frameClock;
float frameTime = 1.0f/60, displayTime = 0;
unsigned flags=0, nextId=1, fps=60;
bool closeRequested=false, testInput=false, fullscreen=false;
sf::Vector2u windowedSize{1440,810}, minimumSize{1280,720};
std::string windowTitle;
std::set<sf::Keyboard::Key> keys;
std::set<sf::Mouse::Button> buttons;
std::vector<sf::Event> injected;
std::vector<sf::Event> textInput;
Vector2 mouse;
float wheel=0;
sf::Keyboard::Key exitKey=KEY_NULL;
void configureWindow() {
    window->setKeyRepeatEnabled(false);
    window->setFramerateLimit((flags & FLAG_VSYNC_HINT) ? 0 : fps);
    window->setVerticalSyncEnabled((flags & FLAG_VSYNC_HINT)!=0);
    if (!fullscreen) window->setMinimumSize(minimumSize);
}
void handleEvent(const sf::Event& event, bool input) {
    if (event.is<sf::Event::Closed>()) closeRequested=true;
    if (const auto* resized=event.getIf<sf::Event::Resized>()) {
        window->setView(sf::View(sf::FloatRect{{0,0},{float(resized->size.x),float(resized->size.y)}}));
    }
    if (!input) return;
    if (const auto* key=event.getIf<sf::Event::KeyPressed>()) {
        keys.insert(key->code);
        if (key->code == sf::Keyboard::Key::Backspace ||
            (key->code == sf::Keyboard::Key::V && (key->control || key->system))) textInput.push_back(event);
    }
    if (event.is<sf::Event::TextEntered>()) textInput.push_back(event);
    if (const auto* button=event.getIf<sf::Event::MouseButtonPressed>()) {
        buttons.insert(button->button); mouse={float(button->position.x),float(button->position.y)};
    }
    if (const auto* moved=event.getIf<sf::Event::MouseMoved>()) mouse={float(moved->position.x),float(moved->position.y)};
    if (const auto* scroll=event.getIf<sf::Event::MouseWheelScrolled>()) wheel+=scroll->delta;
}
sf::Text& cachedText(const Font& font, const char* value, float size, float spacing) {
    constexpr std::size_t maxCachedTexts = 512;
    auto& data = *font.data;
    const auto characterSize = static_cast<unsigned>(std::round(size));
    auto key = std::make_tuple(std::string(value), characterSize, spacing);
    const auto access = ++data.textAccessCount;
    auto cached = data.texts.find(key);
    if (cached != data.texts.end()) {
        cached->second.lastUsed = access;
        return cached->second.text;
    }

    // Keep common labels cached as clocks and move history introduce new strings.
    if (data.texts.size() == maxCachedTexts) {
        auto oldest = std::min_element(data.texts.begin(), data.texts.end(),
            [](const auto& a, const auto& b) { return a.second.lastUsed < b.second.lastUsed; });
        data.texts.erase(oldest);
    }

    sf::Text text(data.font, sf::String::fromUtf8(value, value + std::strlen(value)), characterSize);
    const float space = data.font.getGlyph(U' ', characterSize, false).advance;
    if (space > 0) text.setLetterSpacing(1.0f + spacing / (space / 3.0f));
    return data.texts.emplace(std::move(key), FontData::TextEntry{std::move(text), access}).first->second.text;
}
class RoundedShape final : public sf::Shape {
public:
    explicit RoundedShape(std::vector<sf::Vector2f> points) : points_(std::move(points)) { update(); }
    std::size_t getPointCount() const override { return points_.size(); }
    sf::Vector2f getPoint(std::size_t index) const override { return points_[index]; }
private:
    std::vector<sf::Vector2f> points_;
};
RoundedShape rounded(Rectangle rect,float roundness,int segments) {
    const float radius=std::min(rect.width,rect.height)*std::clamp(roundness,0.0f,1.0f)/2;
    segments=std::max(segments,2);
    std::vector<sf::Vector2f> points(static_cast<std::size_t>(4*(segments+1)));
    const sf::Vector2f centers[]={{rect.x+rect.width-radius,rect.y+radius},{rect.x+rect.width-radius,rect.y+rect.height-radius},{rect.x+radius,rect.y+rect.height-radius},{rect.x+radius,rect.y+radius}};
    std::size_t index=0;
    for (int corner=0;corner<4;++corner) for(int step=0;step<=segments;++step) {
        float angle=(-90+corner*90+step*90.0f/segments)*3.14159265f/180;
        points[index++]=centers[corner]+sf::Vector2f{std::cos(angle)*radius,std::sin(angle)*radius};
    }
    return RoundedShape(std::move(points));
}
}
void SetConfigFlags(unsigned value) { flags=value; }
void InitWindow(int width,int height,const char* title) {
    windowTitle=title; windowedSize={unsigned(width),unsigned(height)};
    sf::ContextSettings settings; settings.antiAliasingLevel=(flags&FLAG_MSAA_4X_HINT)?4:0;
    window=std::make_unique<sf::RenderWindow>(sf::VideoMode(windowedSize),title,sf::Style::Default,sf::State::Windowed,settings);
    configureWindow(); target=window.get(); states=sf::RenderStates{};
    closeRequested=false; fullscreen=false; (void)frameClock.restart();
}
void CloseWindow() { CloseNativeTextField(); canvas.reset(); target=nullptr; window.reset(); keys.clear(); buttons.clear(); injected.clear(); textInput.clear(); }
void SetWindowSize(int w,int h) {
    window->setSize({unsigned(w),unsigned(h)});
    window->setView(sf::View(sf::FloatRect{{0,0},{float(w),float(h)}}));
}
void SetWindowMinSize(int w,int h) { minimumSize={unsigned(w),unsigned(h)};window->setMinimumSize(minimumSize); }
void SetExitKey(sf::Keyboard::Key key) {exitKey=key;}
void SetTargetFPS(int value) {fps=unsigned(std::max(0,value));if(window)window->setFramerateLimit((flags & FLAG_VSYNC_HINT) ? 0 : fps);}
void ToggleFullscreen() {
    CloseNativeTextField();
    if(!fullscreen) windowedSize=window->getSize();
    fullscreen=!fullscreen;
    window->create(fullscreen?sf::VideoMode::getDesktopMode():sf::VideoMode(windowedSize),windowTitle,sf::Style::Default,fullscreen?sf::State::Fullscreen:sf::State::Windowed);
    configureWindow();target=window.get();
}
int GetScreenWidth() {return int(window->getSize().x);}
int GetScreenHeight() {return int(window->getSize().y);}
float GetFrameTime() {return frameTime;}
float GetDisplayTime() {return displayTime;}
const char* GetApplicationDirectory() {
    static std::string directory=[] {
        std::filesystem::path executable;
#if defined(__APPLE__)
        uint32_t size=0; _NSGetExecutablePath(nullptr,&size);
        std::vector<char> path(size); _NSGetExecutablePath(path.data(),&size); executable=path.data();
#elif defined(_WIN32)
        std::vector<wchar_t> path(32768);auto size=GetModuleFileNameW(nullptr,path.data(),DWORD(path.size()));
        executable=std::wstring(path.data(),size);
#else
        executable=std::filesystem::read_symlink("/proc/self/exe");
#endif
        return std::filesystem::weakly_canonical(executable).parent_path().string();
    }(); return directory.c_str();
}
void PollInput() {
    keys.clear();buttons.clear();wheel=0;closeRequested=false;
    textInput.clear();
    while(auto event=window->pollEvent()) handleEvent(*event,!testInput);
    for(const auto& event:injected) handleEvent(event,true);
    injected.clear();
    if(!testInput) { auto position=sf::Mouse::getPosition(*window);mouse={float(position.x),float(position.y)}; }
}
bool WindowShouldClose() {return closeRequested || (exitKey!=KEY_NULL && keys.count(exitKey));}
bool IsKeyPressed(sf::Keyboard::Key key) {return keys.count(key)!=0;}
bool IsMouseButtonPressed(sf::Mouse::Button button) {return buttons.count(button)!=0;}
Vector2 GetMousePosition() {return mouse;}
float GetMouseWheelMove() {return wheel;}
const std::vector<sf::Event>& GetTextInput() {return textInput;}
bool UpdateNativeTextField([[maybe_unused]] Rectangle bounds, [[maybe_unused]] float textSize,
    [[maybe_unused]] std::u32string& value, [[maybe_unused]] bool (*acceptsCharacter)(char32_t),
    [[maybe_unused]] std::size_t maxLength) {
#if defined(__APPLE__)
    if (!testInput) return UpdateMacTextField(window->getNativeHandle(), window->getSize(), bounds, textSize,
        value, acceptsCharacter, maxLength);
#endif
    return false;
}
#if !defined(__APPLE__)
void CloseNativeTextField() {}
#endif
void EnableTestInput(bool enabled) {testInput=enabled;}
void InjectEvent(const sf::Event& event) {injected.push_back(event);}
Color Fade(Color c,float opacity) {c.a=static_cast<std::uint8_t>(255*std::clamp(opacity,0.0f,1.0f));return c;}
bool CheckCollisionPointRec(Vector2 p,Rectangle r) {return p.x>=r.x&&p.x<=r.x+r.width&&p.y>=r.y&&p.y<=r.y+r.height;}
bool CheckCollisionPointCircle(Vector2 p,Vector2 c,float r) {return (p.x-c.x)*(p.x-c.x)+(p.y-c.y)*(p.y-c.y)<=r*r;}
Texture2D LoadTexture(const char* path) {
    auto texture=std::make_shared<sf::Texture>();
    if(!texture->loadFromFile(path)) throw std::runtime_error(std::string("Cannot load texture: ")+path);
    auto size=texture->getSize();return {nextId++,int(size.x),int(size.y),texture,{}};
}
void UnloadTexture(Texture2D& texture) {texture={};}
void SetTextureFilter(Texture2D texture,int) {if(texture.native)texture.native->setSmooth(true);if(texture.render)texture.render->setSmooth(true);}
Font LoadFont(const char* path) {
    auto data = std::make_shared<FontData>();
    if (!data->font.openFromFile(path)) throw std::runtime_error(std::string("Cannot load font: ") + path);
    return {std::move(data)};
}
void UnloadFont(Font& font) {font={};}
RenderTexture2D LoadRenderTexture(int w,int h) {
    auto rt=std::make_shared<sf::RenderTexture>(sf::Vector2u{unsigned(w),unsigned(h)});
    return {{nextId++,w,h,{},rt}};
}
void UnloadRenderTexture(RenderTexture2D& texture) {texture={};}
Shader LoadShader(const char*,const char* fragment) {
    if(!sf::Shader::isAvailable())return {};
    auto shader=std::make_shared<sf::Shader>();
    if(!shader->loadFromFile(fragment,sf::Shader::Type::Fragment))return {};
    shader->setUniform("texture0",sf::Shader::CurrentTexture);
    return {nextId++,shader};
}
void UnloadShader(Shader& shader) {shader={};}
void BeginShaderMode(Shader shader) {states.shader=shader.native.get();}
void EndShaderMode() {states.shader=nullptr;}
void BeginDrawing() {target=window.get();}
void EndDrawing() {
    sf::Clock timer;
    window->display();
    displayTime=timer.getElapsedTime().asSeconds();
    frameTime=frameClock.restart().asSeconds();
}
void BeginTextureMode(RenderTexture2D rt) {canvas=rt.texture.render;target=canvas.get();}
void EndTextureMode() {canvas->display();canvas.reset();target=window.get();}
void ClearBackground(Color color) {target->clear(color);}
void BeginMode2D(Camera2D camera) {
    priorCamera=target->getView();auto view=priorCamera;
    view.move({camera.target.x-camera.offset.x,camera.target.y-camera.offset.y});
    view.zoom(1.0f/camera.zoom);view.setRotation(sf::degrees(camera.rotation));target->setView(view);
}
void EndMode2D() {target->setView(priorCamera);}
void BeginScissorMode(int x,int y,int w,int h) {
    priorScissor=target->getView();auto view=priorScissor;auto size=target->getSize();
    view.setScissor({{float(x)/size.x,float(y)/size.y},{float(w)/size.x,float(h)/size.y}});target->setView(view);
}
void EndScissorMode() {target->setView(priorScissor);}
void BeginBlendMode(int) {states.blendMode=sf::BlendAdd;}
void EndBlendMode() {states.blendMode=sf::BlendAlpha;}
void DrawTexturePro(Texture2D texture,Rectangle s,Rectangle d,Vector2 origin,float rotation,Color tint) {
    if(!texture.id)return;
    // Float UVs preserve the subpixel grid calibration of the original artwork.
    sf::Vertex vertices[6];
    const sf::Vector2f pos[]={{0,0},{d.width,0},{d.width,d.height},{0,0},{d.width,d.height},{0,d.height}};
    const sf::Vector2f uv[]={{s.x,s.y},{s.x+s.width,s.y},{s.x+s.width,s.y+s.height},{s.x,s.y},{s.x+s.width,s.y+s.height},{s.x,s.y+s.height}};
    for(int i=0;i<6;++i)vertices[i]={pos[i],tint,uv[i]};
    auto draw=states;draw.texture=&texture.get();
    draw.transform.translate({d.x,d.y}).rotate(sf::degrees(rotation)).translate({-origin.x,-origin.y});
    if(draw.shader)const_cast<sf::Shader*>(draw.shader)->setUniform("textureSize",sf::Glsl::Vec2(float(texture.width),float(texture.height)));
    target->draw(vertices,6,sf::PrimitiveType::Triangles,draw);
}
Vector2 MeasureTextEx(const Font& font,const char* value,float size,float spacing) {
    auto bounds = cachedText(font, value, size, spacing).getLocalBounds();
    return {bounds.size.x,size};
}
void DrawTextEx(const Font& font,const char* value,Vector2 position,float size,float spacing,Color color) {
    auto& text = cachedText(font, value, size, spacing);
    // Align all strings by font ascent, rather than their individual glyph bounds.
    const auto characterSize = text.getCharacterSize();
    const float ascent = font.data->font.getGlyph(U'H', characterSize, false).bounds.position.y + characterSize;
    text.setPosition({position.x,position.y-ascent});text.setFillColor(color);target->draw(text,states);
}
void DrawRectangle(int x,int y,int w,int h,Color color) {sf::RectangleShape shape({float(w),float(h)});shape.setPosition({float(x),float(y)});shape.setFillColor(color);target->draw(shape,states);}
void DrawRectangleLinesEx(Rectangle r,float thickness,Color color) {
    sf::RectangleShape shape({r.width,r.height});shape.setPosition({r.x,r.y});shape.setFillColor(BLANK);shape.setOutlineColor(color);shape.setOutlineThickness(-thickness);target->draw(shape,states);
}
void DrawRectangleRounded(Rectangle r,float roundness,int segments,Color color) {auto shape=rounded(r,roundness,segments);shape.setFillColor(color);target->draw(shape,states);}
void DrawRectangleRoundedLinesEx(Rectangle r,float roundness,int segments,float thickness,Color color) {auto shape=rounded(r,roundness,segments);shape.setFillColor(BLANK);shape.setOutlineColor(color);shape.setOutlineThickness(-thickness);target->draw(shape,states);}
void DrawLineEx(Vector2 from,Vector2 to,float thickness,Color color) {
    float dx=to.x-from.x,dy=to.y-from.y;sf::RectangleShape shape({std::hypot(dx,dy),thickness});
    shape.setOrigin({0,thickness/2});shape.setPosition({from.x,from.y});shape.setRotation(sf::radians(std::atan2(dy,dx)));shape.setFillColor(color);target->draw(shape,states);
}
void DrawLine(int x1,int y1,int x2,int y2,Color c) {DrawLineEx({float(x1),float(y1)},{float(x2),float(y2)},1,c);}
void DrawCircleV(Vector2 center,float radius,Color color) {sf::CircleShape shape(radius,64);shape.setOrigin({radius,radius});shape.setPosition({center.x,center.y});shape.setFillColor(color);target->draw(shape,states);}
void DrawCircleLines(int x,int y,float radius,Color c) {DrawRing({float(x),float(y)},radius-1,radius,0,360,64,c);}
void DrawRing(Vector2 center,float inner,float outer,float start,float end,int segments,Color color) {
    sf::VertexArray vertices(sf::PrimitiveType::TriangleStrip,static_cast<std::size_t>((segments+1)*2));
    for(int i=0;i<=segments;++i) {
        float angle=(start+(end-start)*i/segments)*3.14159265f/180;
        for(int side=0;side<2;++side) {
            float radius=side?outer:inner;
            vertices[std::size_t(i*2+side)]={{center.x+std::cos(angle)*radius,center.y+std::sin(angle)*radius},color};
        }
    } target->draw(vertices,states);
}
Image LoadImageFromScreen() {sf::Texture texture(window->getSize());texture.update(*window);return texture.copyToImage();}
bool ExportImage(const Image& image,const char* path) {return image.saveToFile(path);}
void UnloadImage(Image& image) {image=sf::Image{};}
}
