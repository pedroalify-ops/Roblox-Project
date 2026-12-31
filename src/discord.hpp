#pragma once


#include <windows.h>
#include <winhttp.h>
#include <atomic>
#include <mutex>
#include <thread>
#include "third_party/json.hpp"

struct DiscordProfile {
    std::string name="Discord", username, id, avatar, status="Abra o Discord";
    std::vector<unsigned char> png;
    uint64_t revision=0;
};
class DiscordIdentity {
    std::atomic<bool> quit{false};
    std::mutex mutex;
    DiscordProfile current;
    std::thread worker;
    static bool safe(const std::string& s,bool digits=false) {
        return !s.empty()&&s.size()<90&&std::all_of(s.begin(),s.end(),[=](unsigned char c){
            return (c>='0'&&c<='9')||(!digits&&((c>='a'&&c<='f')||c=='_'));});
    }
    bool readBytes(HANDLE pipe,void* dest,DWORD n) {
        auto* out=(BYTE*)dest; auto until=GetTickCount64()+2500;
        while(n&&!quit&&GetTickCount64()<until){
            DWORD ready=0;
            if(!PeekNamedPipe(pipe,nullptr,0,nullptr,&ready,nullptr))return false;
            if(!ready){Sleep(15);continue;}
            DWORD got=0;
            if(!ReadFile(pipe,out,std::min(n,ready),&got,nullptr)||!got)return false;
            n-=got;out+=got;
        }
        return n==0;
    }
    std::vector<unsigned char> download(const std::string& id,const std::string& hash) {
        std::vector<unsigned char> bytes;
        if(!safe(id,true)||!safe(hash))return bytes;
        HINTERNET session=WinHttpOpen(L"XyzProfile/1.0",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0);
        if(!session)return bytes;
        WinHttpSetTimeouts(session,2500,2500,2500,2500);
        HINTERNET host=WinHttpConnect(session,L"cdn.discordapp.com",INTERNET_DEFAULT_HTTPS_PORT,0);
        std::string uri="/avatars/"+id+"/"+hash+".png?size=128";
        std::wstring path(uri.begin(),uri.end());
        HINTERNET req=host?WinHttpOpenRequest(host,L"GET",path.c_str(),nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE):nullptr;
        DWORD redirect=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
        if(req)WinHttpSetOption(req,WINHTTP_OPTION_REDIRECT_POLICY,&redirect,sizeof(redirect));
        if(req&&WinHttpSendRequest(req,WINHTTP_NO_ADDITIONAL_HEADERS,0,nullptr,0,0,0)&&WinHttpReceiveResponse(req,nullptr)){
            DWORD status=0,size=sizeof(status);
            WinHttpQueryHeaders(req,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&size,nullptr);
            DWORD avail=0;
            if(status==200)while(!quit&&WinHttpQueryDataAvailable(req,&avail)&&avail){
                if(bytes.size()+avail>2*1024*1024){bytes.clear();break;}
                auto n=bytes.size();bytes.resize(n+avail);DWORD got=0;
                if(!WinHttpReadData(req,bytes.data()+n,avail,&got)){bytes.clear();break;}
                bytes.resize(n+got);
            }
        }
        if(req)WinHttpCloseHandle(req);if(host)WinHttpCloseHandle(host);WinHttpCloseHandle(session);
        return bytes;
    }
    void refresh() {
        HANDLE pipe=INVALID_HANDLE_VALUE;
        for(int i=0;i<10&&pipe==INVALID_HANDLE_VALUE&&!quit;i++){
            std::wstring path=L"\\\\?\\pipe\\discord-ipc-"+std::to_wstring(i);
            pipe=CreateFileW(path.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr);
        }
        if(pipe==INVALID_HANDLE_VALUE){std::lock_guard guard(mutex);current.status="IPC indisponivel ("+std::to_string(GetLastError())+")";return;}
        const std::string body=R"({"v":1,"client_id":"1585200032817090592"})";
        uint32_t header[]={0,uint32_t(body.size())};DWORD written=0;
        bool ok=WriteFile(pipe,header,sizeof(header),&written,nullptr)&&written==sizeof(header);
        if(ok)ok=WriteFile(pipe,body.data(),DWORD(body.size()),&written,nullptr)&&written==body.size();
        std::string response;
        if(ok&&readBytes(pipe,header,sizeof(header))&&header[0]==1&&header[1]<65536){
            response.resize(header[1]);ok=readBytes(pipe,response.data(),header[1]);
        } else ok=false;
        CloseHandle(pipe);
        if(!ok){std::lock_guard guard(mutex);current.status="Handshake IPC incompleto";return;}
        auto j=nlohmann::json::parse(response,nullptr,false);
        if(!j.is_object()||j.value("evt","")!="READY"||!j.contains("data")||!j["data"].contains("user")){
         std::lock_guard guard(mutex);current.status="Resposta IPC sem perfil";return;
        }
        const auto& user=j["data"]["user"];
        auto string=[&](const char* k){return user.contains(k)&&user[k].is_string()?user[k].get<std::string>():"";};
        DiscordProfile next;next.id=string("id");next.username=string("username");
        next.name=string("global_name");if(next.name.empty())next.name=next.username;
        next.avatar=string("avatar");if(next.name.empty()||!safe(next.id,true))return;
        if(next.name.size()>128)next.name.resize(128);
        bool imageChanged;
        {std::lock_guard guard(mutex);imageChanged=next.id!=current.id||next.avatar!=current.avatar||current.png.empty();}
        if(imageChanged)next.png=download(next.id,next.avatar);
        std::lock_guard guard(mutex);
        if(!imageChanged)next.png=current.png;
        next.revision=current.revision+1;next.status="Discord conectado";current=std::move(next);
    }
public:
    void start(){worker=std::thread([this]{
        while(!quit){try{refresh();}catch(...){}
            for(int n=0;n<100&&!quit;n++)Sleep(100);}
    });}
    ~DiscordIdentity(){quit=true;if(worker.joinable())worker.join();}
    DiscordProfile get(){std::lock_guard guard(mutex);return current;}
    void pollOnce(){refresh();}
};
