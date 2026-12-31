
#include "interface.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cfloat>
#include <utility>
#include <fstream>
#include "third_party/json.hpp"

namespace xyz {
static constexpr float pi=3.14159265359f;
static float clamp01(float x) {return std::clamp(x,0.f,1.f);}
static float square(float x) {return x*x;}
static float noise(unsigned x) {
    x ^= x>>16; x *= 0x7feb352d; x ^= x>>15; x *= 0x846ca68b; x ^= x>>16;
    return float(x&0xFFFFFF)/16777216.f;
}
static constexpr ImU32 rgba(unsigned r,unsigned g,unsigned b,unsigned a) {return IM_COL32(r,g,b,a);}
static constexpr ImU32 rgb(unsigned r,unsigned g,unsigned b) {return rgba(r,g,b,255);}
static constexpr ImU32 white=rgb(249,250,255);
static ImU32 alpha(ImU32 c,float f) {
    return (c&0xFFFFFFu)|(ImU32(std::clamp((c>>24)*f+.5f,0.f,255.f))<<24);
}
static ImU32 blend(ImU32 a,ImU32 b,float t) {
    t=clamp01(t);ImU32 out=0;
    for(unsigned shift=0;shift<32;shift+=8)
        out|=(ImU32(((a>>shift)&255)*(1-t)+((b>>shift)&255)*t+.5f)<<shift);
    return out;
}
static ImU32 hsv(float h,float s,float v){
    float r,g,b;ImGui::ColorConvertHSVtoRGB(h,s,v,r,g,b);
    return ImGui::ColorConvertFloat4ToU32({r,g,b,1});
}

#include "drawing.hpp"
#include "effects.hpp"
#include "controls.hpp"
#include "pages.hpp"
#include "preview.hpp"
#include "popups.hpp"

Panel::Panel(Resources a):res(a) {resetState(); clips.reserve(8);}
void Panel::resetState() {
    state=DisplayState{};
    for(auto i:{0,7,13,15,16,29,30,31,36,71,72,73,74,75,76,81,87,26})state.checks[i].set(true);
    ImU32 colors[]={
        rgb(239,64,45),rgb(248,139,43),rgb(235,242,255),rgb(137,255,40),rgb(118,224,65),rgb(191,225,22),
        rgb(110,220,33),rgb(255,206,56),rgb(255,135,26),rgb(199,93,82),rgb(204,207,221),
        rgb(25,181,246),rgb(17,159,255),rgb(12,142,241),rgb(26,107,243),rgb(81,209,225),
        rgb(255,136,62),rgb(55,221,86),rgb(48,115,241),white,white,white
    };
    std::fill(state.colors.begin(),state.colors.end(),rgb(58,169,246));
    std::copy(std::begin(colors),std::end(colors),state.colors.begin());
    state.colors[26]=rgb(238,236,45);state.colors[27]=rgb(0,246,226);
    state.colors[40]=rgb(255,96,8);state.colors[41]=rgb(255,45,157);
    state.colors[42]=rgb(255,68,8);state.colors[43]=rgb(112,229,91);
    state.keys[0]="Mouse Dir.";state.keys[2]="Insert";
    const float sample[]={180,250,17,500,1500,1.3f,92,2.2f,15,7,7,450,90,0,0,100,100};
    std::copy(std::begin(sample),std::end(sample),state.ranges.begin());
    state.ranges[17]=30;state.ranges[18]=1600;state.ranges[19]=100;state.ranges[20]=12;
    for(int k:{0,2,3})state.marks[k]=true;
    scrolls={};paused=false;previewMode=0;
}
void Panel::select(int page,bool immediately) {
    if(page<0||page>=PageCount)return;
    bool changed=page!=tab;
    tab=page;
    if(page==Aim||page==Visuals)sidebarTab=page;
    if(immediately) {
        navCenter=101+53.f*tab; entry=1; sideVisible=hasPreview()?1.f:0.f;
    } else if(changed) {
        entry=state.checks[76].enabled?0.f:1.f;
    }
    active=-1; closePopup();
}
bool Panel::hit(float x,float y) const {
    return Rect{0,0,Width,Height}.has(x,y) ||
        ((tab==Aim||tab==Visuals)&&Rect{Width,242,Gap,56}.has(x,y)) ||
        (sideVisible>.05f&&Rect{Width+Gap,0,Side,Height}.has(x,y)) ||
        (state.stats&&Rect{0,-59,155,54}.has(x,y)) ||
        (popup!=Popup::None&&popRect.has(x,y));
}
void Panel::inputEvents() {
    auto key=[](ImGuiKey k){return ImGui::IsKeyPressed(k,false);};
    if(popup!=Popup::None) {
        if(key(ImGuiKey_Escape)||(mousePress&&!popRect.has(mx,my)&&popup!=Popup::Binding)){
            closePopup();handled=true;mousePress=false;
        }
        return;
    }
    if(key(ImGuiKey_Escape))action=Action::Quit;
    if(key(ImGuiKey_Space))paused=!paused;
    if(key(ImGuiKey_F8))state.sideOpen=!state.sideOpen;
    if(key(ImGuiKey_F9)){state.stats=!state.stats;state.checks[70].set(state.stats);}
    if(key(ImGuiKey_F10))action=Action::Recenter;
    if(key(ImGuiKey_F11))action=Action::Minimize;
    for(int i=0;i<PageCount;i++) {
        if(key(static_cast<ImGuiKey>(ImGuiKey_1+i))||key(static_cast<ImGuiKey>(ImGuiKey_F1+i)))select(i);
    }
    if(key(ImGuiKey_DownArrow)||key(ImGuiKey_RightArrow)||
        (key(ImGuiKey_Tab)&&!ImGui::GetIO().KeyShift))select((tab+1)%PageCount);
    if(key(ImGuiKey_UpArrow)||key(ImGuiKey_LeftArrow)||
        (key(ImGuiKey_Tab)&&ImGui::GetIO().KeyShift))select((tab+PageCount-1)%PageCount);
    if(ImGui::GetIO().KeyCtrl) {
        if(key(ImGuiKey_Equal)||key(ImGuiKey_KeypadAdd))action=Action::Larger;
        if(key(ImGuiKey_Minus)||key(ImGuiKey_KeypadSubtract))action=Action::Smaller;
        if(key(ImGuiKey_0))action=Action::ResetScale;
    }
}
Action Panel::frame(float scale,float time,float dt,ImVec2 pos) {
    offset=pos;
    s=scale;delta=std::clamp(dt,0.f,.1f);
    auto& io=ImGui::GetIO();d=ImGui::GetBackgroundDrawList();
    mx=(io.MousePos.x-offset.x)/s-Left;my=(io.MousePos.y-offset.y)/s-Top;
    mouseDown=ImGui::IsMouseDown(0);mousePress=ImGui::IsMouseClicked(0);
    
    if(!mouseDown)active=-1;
    handled=false; action=Action::None;
    inputEvents();
    
    if(paused)timeOffset=double(time)-double(now);
    else now=float(double(time)-timeOffset);
    
    if(!paused)effectNow+=delta*std::clamp(state.ranges[15],10.f,200.f)/100.f;
    
    
    float wave=.5f-.5f*std::cos(2.f*effectNow+.12f);
    if(!state.checks[87].enabled)wave=0;
    accent=wave<.49f?blend(state.colors[40],rgb(254,62,85),wave/.49f)
                    :blend(rgb(254,62,85),state.colors[41],(wave-.49f)/.51f);
    accentLight=blend(accent,white,.2f);
    secondary=rgb(134,140,157);
    for(auto& v:state.checks)v.t=smooth(v.t,v.enabled?1.f:0.f,22);
    entry=smooth(entry,1,20);
    sideVisible=smooth(sideVisible,hasPreview()?1.f:0.f,20);
    markPulse=smooth(markPulse,0,5);
    opacity=1;shift={0,0};clip={-Left,-Top,CanvasW,CanvasH};
    drawBackdrop();
    sidebar();
    clipIn({181,1,698,538});
    shift.y=9*(1-entry);opacity=.4f+entry*.6f;
    switch(tab) {
        case Visuals:visuals();break;
        case Aim:aim();break;
        case Misc:misc();break;
        case Settings:settings();break;
        case SaveConfigs:savedConfigs();break;
    }
    opacity=1;shift={0,0};
    clipOut();
    preview();
    if(state.stats) {
        box(1,-59,154,54,rgba(13,16,24,219),6);
        text(12,-43,"FPS",res.medium,18,white);text(12,-22,"Frame",res.medium,18,white);
        char fps[24],frameTime[32];float rate=std::max(1.f,io.Framerate);
        std::snprintf(fps,sizeof(fps),"%.0f",rate);
        std::snprintf(frameTime,sizeof(frameTime),"%.2f ms",1000.f/rate);
        text(91,-43,fps,res.semibold,18,rgb(134,255,45));
        text(91,-22,frameTime,res.semibold,18,rgb(134,255,45));
    }
    if(messageT>0) {
        messageT=std::max(0.f,messageT-delta);
        opacity=clamp01(messageT*6);
        float w=std::min(550.f,measure(message.c_str(),res.medium,20)+48);
        box(Width/2-w/2,475,w,40,rgba(8,10,18,251),8);
        border(Width/2-w/2,475,w,40,alpha(accent,.6f),8);
        text(Width/2,495,message.c_str(),res.medium,20,white,.5f,w-18);
        opacity=1;
    }
    if(popup!=Popup::None)drawPopup();
    if(popup==Popup::None&&!handled&&mousePress&&active<0&&hit(mx,my)) {
        if(my<60 || (mx>=Width+Gap))action=Action::Move;
    }
    return action;
}

bool Panel::verified(int k) const {
 if(k==1)return state.checks[0].enabled;
 if(k==2)return !state.checks[7].enabled;
 if(k==3)return popup==Popup::Color;
 if(k==4)return state.colors[2]!=rgb(235,242,255);
 if(k==5)return scrolls[0].value>10;
 if(k==6)return tab==Aim&&state.ranges[0]>120;
 if(k==7)return tab==Aim&&state.choices[0]==1;
 if(k==8)return !state.sideOpen;
 if(k==9)return state.sideOpen;
 if(k==13)return popup==Popup::None;
 if(k==14)return !state.keys[0].empty();
 if(k==19)return clips.empty()&&std::isfinite(now);
 return false;
}
void Panel::save(const char* filename) const {
 nlohmann::json j; j["version"]=2;
 for(int k=0;k<128;k++)j["checks"].push_back(state.checks[k].enabled);
 j["colors"]=state.colors;j["ranges"]=state.ranges;j["choices"]=state.choices;
 j["keys"]=state.keys;j["marks"]=state.marks;j["side"]=state.sideOpen;
 j["rgb"]=state.rgb;
 std::ofstream f(filename);f<<j.dump(2);
}
bool Panel::load(const char* filename) {
 std::ifstream f(filename);if(!f)return false;
 auto j=nlohmann::json::parse(f,nullptr,false);if(!j.is_object()||j.value("version",0)!=2)return false;
 try{
 auto candidate=state;
 auto checks=j.at("checks").get<std::array<bool,128>>();
 for(int k=0;k<128;k++)candidate.checks[k].set(checks[k]);
 candidate.colors=j.at("colors").get<decltype(state.colors)>();
 candidate.ranges=j.at("ranges").get<decltype(state.ranges)>();
 candidate.choices=j.at("choices").get<decltype(state.choices)>();
 candidate.keys=j.at("keys").get<decltype(state.keys)>();
 candidate.marks=j.at("marks").get<decltype(state.marks)>();
 candidate.rgb=j.value("rgb",decltype(state.rgb){});
 candidate.sideOpen=j.value("side",true);
 candidate.stats=candidate.checks[70].enabled;
 for(float v:candidate.ranges)if(!std::isfinite(v)||v<0||v>10000)return false;
 for(auto& key:candidate.keys)if(key.size()>64)return false;
 candidate.ranges[4]=std::clamp(candidate.ranges[4],1.f,10000.f);
 candidate.ranges[5]=std::clamp(candidate.ranges[5],.5f,6.f);
 candidate.ranges[9]=std::clamp(candidate.ranges[9],1.f,30.f);
 candidate.ranges[8]=std::clamp(candidate.ranges[8],10.f,28.f);
 if(!j.contains("rgb")){
  candidate.ranges[17]=30;candidate.ranges[18]=1600;candidate.ranges[19]=100;candidate.ranges[20]=12;
 }
 state=std::move(candidate);return true;
 }catch(...){return false;}
}
} 

namespace xyz {
static bool validPresetName(const std::string& name) {
 if(name.empty()||name.size()>48||name.front()=='.'||name.back()=='.'||name.back()==' ')return false;
 for(unsigned char c:name)if(c<32||std::string(R"BAD(<>:"/\|?*)BAD").find(char(c))!=std::string::npos)return false;
 std::string lower=name;for(char& c:lower)c=char(std::tolower((unsigned char)c));
 lower=lower.substr(0,lower.find('.'));
 if(lower=="con"||lower=="prn"||lower=="aux"||lower=="nul")return false;
 for(int i=1;i<10;i++)if(lower=="com"+std::to_string(i)||lower=="lpt"+std::to_string(i))return false;
 return true;
}
std::vector<std::string> Panel::presetNames() const {
 std::vector<std::string> names;std::error_code ec;
 if(configDirectory.empty())return names;
 for(auto& item:std::filesystem::directory_iterator(configDirectory,ec))
  if(item.is_regular_file()&&item.path().extension()==".json")names.push_back(item.path().stem().string());
 std::sort(names.begin(),names.end());return names;
}
bool Panel::savePreset(const std::string& name) {
 if(!validPresetName(name)||configDirectory.empty())return false;
 std::error_code ec;std::filesystem::create_directories(configDirectory,ec);if(ec)return false;
 auto path=configDirectory/(name+".json");
 save(path.string().c_str());
 bool ok=std::filesystem::exists(path,ec)&&std::filesystem::file_size(path,ec)>0;
 notice(ok?"Perfil salvo":"Falha ao salvar");return ok;
}
bool Panel::loadPreset(const std::string& name) {
 if(!validPresetName(name))return false;
 auto path=configDirectory/(name+".json");bool ok=load(path.string().c_str());
 notice(ok?"Perfil carregado":"Falha ao carregar");return ok;
}
bool Panel::deletePreset(const std::string& name) {
 if(!validPresetName(name))return false;
 std::error_code ec;bool ok=std::filesystem::remove(configDirectory/(name+".json"),ec);
 notice(ok?"Perfil removido":"Falha ao remover");return ok&&!ec;
}
}
