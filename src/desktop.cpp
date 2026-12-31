#include <cstring>
#include <chrono>
#include "platform.hpp"
#include "overlay.hpp"
#include "review.hpp"
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);
namespace desktop {
static int start(HINSTANCE instance,const char* cmd) {
    bool profileCapture=std::strcmp(cmd,"--snapshots-discord")==0;
    bool snapshots=profileCapture||std::strcmp(cmd,"--snapshots")==0;
    bool verify=std::strcmp(cmd,"--test")==0;
    bool smoke=std::strcmp(cmd,"--smoke")==0;
    bool liveCheck=std::strcmp(cmd,"--live-check")==0;
    bool offline=snapshots||verify||liveCheck;
    if(std::strcmp(cmd,"--discord")==0){
        DiscordIdentity identity;identity.pollOnce();auto v=identity.get();
        nlohmann::json result={{"connected",!v.id.empty()},{"display_name",v.name},{"avatar_bytes",v.png.size()}};
        std::ofstream file("discord-test.json");file<<result.dump(2);
        return v.id.empty()?61:0;
    }
    Renderer renderer;
    if(!renderer.init(offline))return 2;
    IMGUI_CHECKVERSION();ImGui::CreateContext();
    ImGui::GetIO().IniFilename=nullptr;ImGui::GetIO().LogFilename=nullptr;
    ImGui::GetIO().ConfigFlags|=ImGuiConfigFlags_NoMouseCursorChange;
    ImGui::GetStyle().AntiAliasedLines=true;
    ImGui::GetStyle().AntiAliasedFill=true;
    xyz::Resources assets;
    if(!renderer.load(assets)){ImGui::DestroyContext();return 3;}
    if(!ImGui_ImplDX11_Init(renderer.device.ptr,renderer.context.ptr)) {ImGui::DestroyContext();return 4;}
    if(!ImGui_ImplDX11_CreateDeviceObjects()){
        ImGui_ImplDX11_Shutdown();ImGui::DestroyContext();return 5;
    }
    if(!offline)ImGui::GetIO().ConfigFlags&=~ImGuiConfigFlags_NoMouseCursorChange;
    xyz::Panel app(assets);
    app.directory(rootPath()/"configs");
    if(profileCapture){
        DiscordIdentity identity;identity.pollOnce();auto info=identity.get();
        ImTextureID picture=0;
        if(!info.png.empty()&&renderer.decodeBytes({info.png.data(),DWORD(info.png.size())},renderer.avatar))
            picture=ImTextureID(uintptr_t(renderer.avatar.ptr));
        app.profile(info.name,picture);
    }
    int code=0;
    if(liveCheck)code=review::liveCheck(renderer,app);
    else if(snapshots)code=review::snapshots(renderer,app);
    else if(verify)code=review::test(renderer,app);
    else code=liveWindow(renderer,app,instance,smoke);
    if(smoke) {
        auto f=std::fopen("window-test.txt","wb");
        if(f){std::fprintf(f,"result=%d device=%s present=%s\n",code,renderer.software?"WARP":"hardware",renderer.swap?"DirectComposition":"layered");std::fclose(f);}
    }
    ImGui_ImplDX11_Shutdown();ImGui::DestroyContext();
    return code;
}
}
int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR cmd,int) {
    
    HANDLE single=nullptr;
    if(!*cmd){
        single=CreateMutexW(nullptr,FALSE,L"Local\\XyzRoblox.Interactive");
        if(single&&GetLastError()==ERROR_ALREADY_EXISTS){CloseHandle(single);return 0;}
    }
    auto result=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    if(FAILED(result))return 1;
    int rc=0;
    try {rc=desktop::start(instance,cmd);}
    catch(const std::exception& e){rc=70;std::ofstream log("error.log");log<<e.what();}
    CoUninitialize();
    if(rc) {
        char err[768];std::snprintf(err,sizeof(err),"Xyz Corp | %d (0x%08lX)\n%s",rc,
            static_cast<unsigned long>(desktop::lastResult),desktop::lastStep);
        if(!*cmd)MessageBoxA(nullptr,err,"Xyz Corp",MB_ICONERROR|MB_OK);
        else if(auto log=std::fopen("preview-error.txt","wb")){std::fputs(err,log);std::fclose(log);}
    }
    if(single)CloseHandle(single);
    return rc;
}
