#pragma once
#include "imgui.h"
#include "esp.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <filesystem>
#include <vector>


namespace xyz {
constexpr float Width = 880, Height = 540, Gap = 16, Side = 312;
constexpr float Left = 22, Top = 66, CanvasW = Left*2 + Width + Gap + Side, CanvasH = Top + Height + 22;

struct Resources {
    ImFont *regular{}, *medium{}, *semibold{}, *bold{};
    ImTextureID people{}, portrait{}, bloom{};
};
enum class Icon { Eye, Target, Car, Wand, People, Save, Gear, Brush, Pointer, Reset, Alert, Switch, Globe, Bin, Pen, Folder, Cross, Check, Lock };
enum class Popup { None, Color, Options, Menu, Binding, Name };
enum class Action { None, Quit, Minimize, Recenter, Larger, Smaller, ResetScale, Move };
enum Page { Visuals, Aim, Misc, Settings, SaveConfigs, PageCount };
struct Rect {
    float x, y, w, h;
    bool has(float px, float py) const { return px >= x && py >= y && px < x+w && py < y+h; }
};
struct Option {
    bool enabled = false;
    float t = 0;
    void set(bool value) { enabled = value; t = value ? 1.f : 0.f; }
};
struct Scroll {
    float value{}, target{}, start{};
};
struct DisplayState {
    std::array<Option, 128> checks{};
    std::array<ImU32, 64> colors{};
    std::array<float, 32> ranges{};
    std::array<int, 32> choices{};
    std::array<std::string, 12> keys{};
    std::array<bool, 20> marks{};
    std::array<bool,64> rgb{};
    bool sideOpen = true, stats = false;
};



class Panel {
public:
    explicit Panel(Resources assets);
    Action frame(float scale, float time, float dt, ImVec2 offset={0,0});
    const DisplayState& values() const {return state;}
    DisplayState& values() {return state;}
    void profile(std::string name, ImTextureID image) {profileName=std::move(name);res.portrait=image;}
    void status(std::string value) {runtimeStatus=std::move(value);}
    void save(const char* filename) const;
    bool load(const char* filename);
    void directory(std::filesystem::path p){configDirectory=std::move(p);}
    bool savePreset(const std::string& name);
    bool loadPreset(const std::string& name);
    bool deletePreset(const std::string& name);
    std::vector<std::string> presetNames() const;
    EspMetrics lastPreview{};
    int sampleMode=0;
    void select(int page, bool immediate=false);
    void setStats(bool show) { state.stats = show; }
    void setPaused(bool value) { paused = value; }
    int selected() const { return tab; }
    bool hasPreview() const { return (tab==Visuals || tab==Aim) && state.sideOpen; }
    bool hit(float x, float y) const;
    bool verified(int stage) const;
    bool isPaused() const { return paused; }
    float effectTime() const {return effectNow;}
    bool wantsKeyboard() const {return popup==Popup::Name||popup==Popup::Binding;}
    void cancelInput(){closePopup();}
private:
    std::filesystem::path configDirectory;
    Resources res;
    ImVec2 offset{};
    std::string profileName="Discord",runtimeStatus="Aguardando Roblox";
    DisplayState state;
    std::array<Scroll, 20> scrolls{};
    std::array<float, PageCount> navHeat{};
    std::array<float, 320> heat{};
    ImDrawList* d{};
    ImU32 accent{}, accentLight{}, secondary{};
    float s=1, now=0, effectNow=0, delta=0, opacity=1, mx=-1, my=-1;
    float navCenter=101, entry=1, sideVisible=1;
    float hue=0, sat=0, val=0, popT=0, messageT=0, markPulse=0;
    int tab=0, sidebarTab=0, previewMode=0, popIndex=0, active=-1, lastMark=-1, hotMark=-1;
    bool paused=false, handled=false, insidePopup=false, mouseDown=false, mousePress=false;
    double timeOffset=0;
    Rect clip{-Left,-Top,CanvasW,CanvasH}, popRect{};
    ImVec2 shift{0,0};
    std::vector<Rect> clips;
    Popup popup = Popup::None;
    std::vector<std::string> popItems;
    std::string input, message;
    Action action=Action::None;
    void resetState();
    ImVec2 p(float x,float y) const;
    ImU32 ink(ImU32 color, float a=1) const;
    void box(float x,float y,float w,float h,ImU32 col,float r=0, int flags=0);
    void border(float x,float y,float w,float h,ImU32 col,float r=0,float line=1);
    void line(float x,float y,float xx,float yy,ImU32 col,float thick=1);
    void dot(float x,float y,float radius,ImU32 c);
    void ring(float x,float y,float radius,ImU32 c,float weight=1);
    void gradient(float x,float y,float w,float h,ImU32 top,ImU32 bottom);
    void glow(float x,float y,float rx,float ry,ImU32 c,float strength=1);
    void pillGlow(float x,float y,float w,float h,ImU32 c,float strength=1);
    void clipIn(Rect r);
    void clipOut();
    void icon(Icon id,float cx,float cy,float size,ImU32 c);
    void mark(float x,float y,float size);
    void portrait(float x,float y,float size);
    float measure(const char* st,ImFont* f,float size) const;
    void text(float x,float cy,const char* st,ImFont* font,float size,ImU32 c,float align=0,float maxWidth=0);
    void mainTitle(float x,float cy,float w,const char* title,Icon id,float size=29.f);
    bool over(Rect r) const;
    bool button(Rect r,int idx=-1);
    float smooth(float prev,float aim,float rate=15) const;
    void notice(std::string value);
    void drawBackdrop();
    void rain(Rect bounds,int count,int seed,float power);
    void links(Rect bounds,int count,int seed,float power);
    void sidebar();
    void header(Rect r, const char* name,Icon id);
    float beginList(int index,Rect area,float full,float railFraction=0);
    void endList();
    bool check(int id,const char* label,float x,float y,float w,bool toggle=false,bool gold=false,bool disabled=false);
    void color(int id,const char* label,float x,float y,float w,bool enabled=true);
    bool pill(int id,const char* label,Rect r,bool lit,Icon icon=Icon::Check,bool withIcon=false);
    void combo(int id,const char* label,float x,float y,float w,float width,std::initializer_list<const char*> labels);
    void bind(int id,const char* label,float x,float y,float w,bool enabled=true,bool filled=false);
    void slider(int id,const char* name,float x,float y,float w,float lowest,float highest,const char* suffix,bool enabled=true);
    void visuals();
    void aim();
    void misc();
    void settings();
    void savedConfigs();
    void preview();
    void drawMarks(Rect frame);
    void openPopup(Popup kind,int id,Rect rect);
    void closePopup();
    void drawPopup();
    void inputEvents();
};
}
