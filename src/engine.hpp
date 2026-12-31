
#pragma once
#include <Windows.h>
#include <TlHelp32.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <cctype>
#include "third_party/json.hpp"
using Json = nlohmann::json;
using Address = std::uint64_t;
inline std::filesystem::path rootPath() {
 wchar_t buffer[32768]{}; GetModuleFileNameW(nullptr,buffer,32768);
 return std::filesystem::path(buffer).parent_path();
}
struct Settings {
 bool teamCheck=false,skeleton=true,includeSelf=false,npcs=false,dead=false;
 int point=0,maxDistance=10000;
};
struct Offsets {
 std::unordered_map<std::string,Address> values; std::string version;
 explicit Offsets(const std::filesystem::path& path) {
  std::ifstream input(path);auto doc=Json::parse(input);version=doc.at("version").get<std::string>();
  for(auto& [key,value]:doc.at("offsets").items()) {
   auto s=value.is_string()?value.get<std::string>():value.dump();
   values[key]=std::stoull(s,nullptr,s.rfind("0x",0)==0?16:10);
  }
  for(const auto* key:{"VisualEngine.Pointer","VisualEngine.ViewMatrix","FakeDataModel.Pointer",
   "FakeDataModel.RealDataModel","Instance.ChildrenStart","Player.LocalPlayer","BasePart.Primitive"})
   if(!at(key))throw std::runtime_error(std::string("Offset zero: ")+key);
 }
 Address at(const char* key)const{return values.at(key);}
};
struct Handle {
 HANDLE value=nullptr;
 Handle()=default;explicit Handle(HANDLE h):value(h){}
 Handle(const Handle&)=delete;Handle& operator=(const Handle&)=delete;
 ~Handle(){reset();}
 void reset(HANDLE h=nullptr){if(value&&value!=INVALID_HANDLE_VALUE)CloseHandle(value);value=h;}
 bool valid()const{return value&&value!=INVALID_HANDLE_VALUE;}
};
struct Vec2 {float x=0,y=0;};
struct Vec3 {float x=0,y=0,z=0;};
inline bool validAddress(Address a){return a>=0x10000&&a<0x0000800000000000ULL;}
struct Memory {
 Handle handle;
 explicit Memory(DWORD pid):handle(OpenProcess(PROCESS_VM_READ|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid)){}
 bool bytes(Address a,void* output,size_t n)const{
  if(!validAddress(a)||!n||n>131072)return false;
  SIZE_T read=0;return ReadProcessMemory(handle.value,reinterpret_cast<LPCVOID>(a),output,n,&read)&&read==n;
 }
 template<class T>T read(Address a,T fallback={})const{T value{};return bytes(a,&value,sizeof(value))?value:fallback;}
 Address pointer(Address a)const{return read<Address>(a);}
 float number(Address a)const{return read<float>(a,std::numeric_limits<float>::quiet_NaN());}
 std::string string(Address a,Address lengthOffset)const{
  auto len=pointer(a+lengthOffset);if(!len||len>128)return {};
  auto data=len>=16?pointer(a):a;std::string output(size_t(len),'\0');
  if(!bytes(data,output.data(),output.size()))return {};return output;
 }
};
inline std::optional<Vec2> project(Vec3 p,const std::array<float,16>& m,int width,int height){
 if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))return {};
 float w=p.x*m[12]+p.y*m[13]+p.z*m[14]+m[15];if(!std::isfinite(w)||w<.01f)return {};
 Vec2 out{(1+(p.x*m[0]+p.y*m[1]+p.z*m[2]+m[3])/w)*width*.5f,
  (1-(p.x*m[4]+p.y*m[5]+p.z*m[6]+m[7])/w)*height*.5f};
 return std::isfinite(out.x)&&std::isfinite(out.y)?std::optional<Vec2>(out):std::nullopt;
}
inline constexpr const char* partNames[]={"Head","Torso","UpperTorso","LowerTorso","Left Arm","Right Arm",
 "Left Leg","Right Leg","LeftUpperArm","LeftLowerArm","LeftHand","RightUpperArm","RightLowerArm","RightHand",
 "LeftUpperLeg","LeftLowerLeg","LeftFoot","RightUpperLeg","RightLowerLeg","RightFoot"};
inline constexpr std::pair<int,int> r15Edges[]={{0,2},{2,3},{2,8},{8,9},{9,10},{2,11},{11,12},{12,13},
 {3,14},{14,15},{15,16},{3,17},{17,18},{18,19}};
inline constexpr std::pair<int,int> r6Edges[]={{0,1},{1,4},{1,5},{1,6},{1,7}};
struct Entity {Address id,head,root,humanoid;std::string name,tool;bool seated=false;std::array<Address,20> parts{};bool local=false,npc=false,teammate=false;float armor=NAN;};
struct Visual {
 Address id;Vec2 aim,top,bottom;float width,hp,maxHp;std::string name;
 float distance=NAN;std::vector<std::pair<Vec2,Vec2>> bones;
 std::string tool;bool seated=false;Vec3 velocity{};Vec3 headPos{},rootPos{},lookDirection{};std::array<Vec3,20> world{};
 std::array<bool,20> hasWorld{};std::array<float,9> rotation{};
 bool local=false,npc=false,teammate=false;float armor=NAN;
};
inline std::optional<Visual> selectTarget(const std::vector<Visual>& list,Vec2 center,float radius,Address locked){
 std::optional<Visual> best;float score=radius*radius;
 for(const auto& v:list){float dx=v.aim.x-center.x,dy=v.aim.y-center.y,d=dx*dx+dy*dy;
  if(d>radius*radius)continue;if(v.id==locked)return v;if(d<=score){score=d;best=v;}}
 return best;
}
inline Vec2 aimStep(Vec2 delta,float smooth,float gain,float dt){
 float alpha=smooth<=1?1:1-std::exp(-180.f*std::clamp(dt,0.f,.05f)/smooth);
 return {delta.x*alpha*gain,delta.y*alpha*gain};
}
class Engine {
 const Offsets& offsets;std::unique_ptr<Memory> memory;DWORD pid=0;
 Address base=0,visual=0,players=0,localRoot=0,localPlayerAddr=0,localHumanoid=0,workspaceAddr=0;ULONGLONG nextAttach=0,nextScan=0;float aspectRatio=16.f/9.f;
 Address modelOffset=0,healthOffset=0;
 std::vector<Entity> entities;
 Address at(Address a,const char* field)const{return memory->pointer(a+offsets.at(field));}
 std::string name(Address a)const{return memory->string(at(a,"Instance.NameContainer")+offsets.at("Instance.Name"),offsets.at("Misc.StringLength"));}
 std::string cls(Address a)const{return memory->string(at(at(a,"Instance.ClassDescriptor"),"Instance.ClassName"),offsets.at("Misc.StringLength"));}
 bool isCharacterModel(Address model)const{
  if(!validAddress(model)||cls(model)!="Model")return false;
  bool humanoid=false,root=false;
  for(auto c:children(model)){if(cls(c)=="Humanoid")humanoid=true;if(name(c)=="HumanoidRootPart")root=true;}
  return humanoid&&root;
 }
 Address modelOf(Address player){
  if(!validAddress(player))return 0;
  if(modelOffset){auto m=memory->pointer(player+modelOffset);if(isCharacterModel(m))return m;modelOffset=0;}
  for(Address off: {Address(0x2d0),Address(0x2c0),Address(0x2e0),Address(0x300),Address(0x2b8),Address(0x2f0)})
   {auto m=memory->pointer(player+off);if(isCharacterModel(m)){modelOffset=off;return m;}}
  for(Address off=0x180;off<=0x400;off+=8){
   auto m=memory->pointer(player+off);if(isCharacterModel(m)){modelOffset=off;return m;}
  }
  return 0;
 }
 float healthOf(Address humanoid,float max){
  if(!memory||!validAddress(humanoid)||!std::isfinite(max)||max<=0)return NAN;
  const float hp=memory->number(humanoid+offsets.at("Humanoid.Health"));
  return std::isfinite(hp)&&hp>=-1&&hp<=max*2?hp:NAN;
 }
 float armorOf(Address model){
  for(auto node:children(model)){
   auto n=name(node),c=cls(node);
   std::transform(n.begin(),n.end(),n.begin(),[](unsigned char k){return char(std::tolower(k));});
   if(n!="armor"&&n!="armour"&&n!="shield")continue;
   if(c=="NumberValue")return float(memory->read<double>(node+offsets.at("NumberValue.Value"),NAN));
   if(c=="IntValue")return float(memory->read<int64_t>(node+offsets.at("IntValue.Value"),0));
  }
  return NAN;
 }
 std::vector<Address> children(Address a)const{
  std::vector<Address> output;auto list=at(a,"Instance.ChildrenStart");
  auto start=memory->pointer(list),end=memory->pointer(list+offsets.at("Instance.ChildrenEnd"));
  if(!validAddress(start)||end<=start||end-start>16*4096||(end-start)%16)return output;
  std::vector<Address> data(size_t((end-start)/8));if(!memory->bytes(start,data.data(),size_t(end-start)))return output;
  for(size_t i=0;i<data.size();i+=2)if(validAddress(data[i]))output.push_back(data[i]);return output;
 }
 bool attach(){
  if(GetTickCount64()<nextAttach)return false;nextAttach=GetTickCount64()+1500;
  Handle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0));if(!snapshot.valid())return false;
  PROCESSENTRY32W entry{sizeof(entry)};
  if(Process32FirstW(snapshot.value,&entry))do{if(!_wcsicmp(entry.szExeFile,L"RobloxPlayerBeta.exe")){pid=entry.th32ProcessID;break;}}while(Process32NextW(snapshot.value,&entry));
  if(!pid)return false;
  memory=std::make_unique<Memory>(pid);
  if(!memory->handle.valid()){status="OpenProcess falhou: "+std::to_string(GetLastError());pid=0;memory.reset();return false;}
  Handle modules(CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid));MODULEENTRY32W mod{sizeof(mod)};
  if(!modules.valid()||!Module32FirstW(modules.value,&mod)){disconnect();status="Não foi possível ler o módulo do Roblox";return false;}
  base=reinterpret_cast<Address>(mod.modBaseAddr);
  wchar_t path[32768]{};DWORD length=32768;
  if(QueryFullProcessImageNameW(memory->handle.value,0,path,&length)){
   std::string installed=std::filesystem::path(path).parent_path().filename().string();
   
   
  }
  nextScan=0;return true;
 }
 void scan(const Settings& s){
  entities.clear();visual=0;
  auto model=at(memory->pointer(base+offsets.at("FakeDataModel.Pointer")),"FakeDataModel.RealDataModel");
  if(!validAddress(model)||cls(model)!="DataModel"){
   players=workspaceAddr=0;status="DataModel incompatível com a tabela de offsets";return;
  }
  players=0;workspaceAddr=0;for(auto child:children(model)){
   auto c=cls(child);
   if(c=="Players")players=child;else if(c=="Workspace")workspaceAddr=child;
  }
  if(!players){status="DataModel indisponível; entre num jogo ou confira os offsets";return;}
  auto local=at(players,"Player.LocalPlayer");localPlayerAddr=local;if(!validAddress(local)){players=0;status="Aguardando LocalPlayer";return;}
  localRoot=0;localHumanoid=0;for(auto child:children(modelOf(local))){
   auto n=name(child);if(n=="HumanoidRootPart")localRoot=at(child,"BasePart.Primitive");
   if(cls(child)=="Humanoid")localHumanoid=child;}
  auto team=at(local,"Player.Team");
  std::unordered_map<Address,bool> playerModels;
  auto gather=[&](Address model,Address id,bool own,bool npc,bool teammate,const std::string& display){
   if(!validAddress(model)||entities.size()>256)return;
   Address head=0,root=0,humanoid=0;std::array<Address,20> parts{};std::string tool;
   for(auto child:children(model)){
    auto n=name(child),c=cls(child);
    if(n=="Head")head=at(child,"BasePart.Primitive");
    if(n=="HumanoidRootPart")root=at(child,"BasePart.Primitive");
    if(c=="Humanoid")humanoid=child;if(c=="Tool")tool=n;
    for(size_t i=0;i<parts.size();i++)if(n==partNames[i]){parts[i]=at(child,"BasePart.Primitive");break;}
   }
   if(validAddress(head)&&validAddress(root)&&validAddress(humanoid)){
    Entity e{id,head,root,humanoid,display,tool,false,parts};
    e.local=own;e.npc=npc;e.teammate=teammate;e.armor=armorOf(model);
    entities.push_back(e);
   }
  };
  for(auto player:children(players)){
   if(cls(player)!="Player")continue;
   Address model=modelOf(player);playerModels[model]=true;
   bool own=player==local,teammate=validAddress(team)&&at(player,"Player.Team")==team;
   if((own&&!s.includeSelf)||(s.teamCheck&&teammate&&!own))continue;
   std::string display=memory->string(player+offsets.at("Player.DisplayName"),offsets.at("Misc.StringLength"));
   if(display.empty())display=name(player);
   gather(model,player,own,false,teammate,display);
  }
  if(s.npcs&&workspaceAddr){
   std::vector<std::pair<Address,int>> todo{{workspaceAddr,0}};
   int budget=6000;
   while(!todo.empty()&&budget-->0){
    auto [node,depth]=todo.back();todo.pop_back();
    for(auto child:children(node)){
     if(playerModels.count(child))continue;
     auto type=cls(child);
     if(type=="Model"&&isCharacterModel(child))gather(child,child,false,true,false,name(child));
     else if(depth<5&&(type=="Folder"||type=="Model"))todo.push_back({child,depth+1});
    }
   }
  }
 }
 static BOOL CALLBACK findWindow(HWND w,LPARAM data){
  auto* self=reinterpret_cast<Engine*>(data);DWORD found=0;GetWindowThreadProcessId(w,&found);
  if(found==self->pid&&IsWindowVisible(w)&&!GetWindow(w,GW_OWNER)){self->window=w;return FALSE;}return TRUE;
 }
public:
 HWND window=nullptr;std::string status="Aguardando RobloxPlayerBeta.exe";
 explicit Engine(const Offsets& o):offsets(o){}
 Memory* reader()const{return memory.get();}
 DWORD processId()const{return pid;}
 Address baseAddress()const{return base;}
 Address dataModel()const{return memory?at(memory->pointer(base+offsets.at("FakeDataModel.Pointer")),"FakeDataModel.RealDataModel"):0;}
 Address workspace()const{return workspaceAddr;}
 Address localPlayer()const{return localPlayerAddr;}
 Address localHumanoidAddress()const{return localHumanoid;}
 Address localRootAddress()const{return localRoot;}
 std::vector<Address> childrenOf(Address a)const{return children(a);}
 std::string nameOf(Address a)const{return name(a);}
 std::string classOf(Address a)const{return cls(a);}
 Address field(Address a,const char* f)const{return at(a,f);}
 const Offsets& offsetTable()const{return offsets;}
 std::array<float,16> cameraMatrix()const{
  std::array<float,16> out{};if(!memory||!validAddress(workspaceAddr))return out;
  auto cam=at(workspaceAddr,"Workspace.CurrentCamera");if(!validAddress(cam))return out;
  Vec3 pos=memory->read<Vec3>(cam+offsets.at("Camera.Position"),Vec3{NAN,NAN,NAN});
  std::array<float,9> R{};float fov=memory->read<float>(cam+offsets.at("Camera.FieldOfView"),70.f);
  if(!memory->bytes(cam+offsets.at("Camera.Rotation"),R.data(),sizeof(R)))return out;
  if(!std::isfinite(pos.x+pos.y+pos.z)||!std::isfinite(fov))return out;
  if(!(fov>.05f&&fov<120.f))fov=70.f;
  if(!std::all_of(R.begin(),R.end(),[](float x){return std::isfinite(x);}))return out;
  const float aspect=std::clamp((aspectRatio>0.f?aspectRatio:16.f/9.f),.2f,5.f);
  const float halfFov=fov>3.2f?fov*3.14159265358979f/360.f:fov*0.5f; 
  const float tanY=std::tan(halfFov),tanX=tanY*aspect;
  if(!(tanY>0.01f))return out;
  const float rx=R[0],ry=R[3],rz=R[6]; 
  const float ux=R[1],uy=R[4],uz=R[7]; 
  const float bx=R[2],by=R[5],bz=R[8]; 
  out[0]=rx/tanX;out[1]=ry/tanX;out[2]=rz/tanX;out[3]=-(pos.x*rx+pos.y*ry+pos.z*rz)/tanX;
  out[4]=ux/tanY;out[5]=uy/tanY;out[6]=uz/tanY;out[7]=-(pos.x*ux+pos.y*uy+pos.z*uz)/tanY;
  out[12]=-bx;out[13]=-by;out[14]=-bz;out[15]=pos.x*bx+pos.y*by+pos.z*bz;
  return out;
 }
 std::array<float,16> viewMatrix()const{return cameraMatrix();}
 std::string debugInfo()const{
  if(!memory)return "no memory";std::ostringstream s;
  s<<"modelOffset=0x"<<std::hex<<modelOffset<<std::dec<<" healthOffset=0x"<<std::hex<<healthOffset<<std::dec;
  s<<" entities="<<entities.size()<<" localHumanoid="<<localHumanoid<<" localRoot="<<localRoot;
  if(validAddress(workspaceAddr)){
   auto cam=at(workspaceAddr,"Workspace.CurrentCamera");
   s<<" camInst="<<cam;
   if(validAddress(cam)){auto p=memory->read<Vec3>(cam+offsets.at("Camera.Position"));auto fp=memory->read<float>(cam+offsets.at("Camera.FieldOfView"),NAN);
    std::array<float,9> r{};memory->bytes(cam+offsets.at("Camera.Rotation"),r.data(),sizeof(r));
    s<<" camPos="<<p.x<<","<<p.y<<","<<p.z<<" fov="<<fp<<" rot=";for(float x:r)s<<x<<",";
   }
  }
  if(!entities.empty()){auto& e=entities[0];
   auto p=memory->read<Vec3>(e.head+offsets.at("Primitive.Position"),Vec3{NAN,NAN,NAN});
   s<<" e0.hp184="<<memory->number(e.humanoid+0x184)<<" max="<<memory->number(e.humanoid+offsets.at("Humanoid.MaxHealth"))
    <<" headPart="<<e.head<<" headPos="<<p.x<<","<<p.y<<","<<p.z;
  }
  auto cm=cameraMatrix();s<<" matrix=";for(float x:cm)s<<x<<",";
  return s.str();
 }
 void disconnect(){memory.reset();pid=0;base=visual=players=localRoot=localPlayerAddr=localHumanoid=workspaceAddr=0;window=nullptr;entities.clear();status="Aguardando RobloxPlayerBeta.exe";}
 std::vector<Visual> read(int width,int height,const Settings& settings){
  std::vector<Visual> result;
  if(memory){DWORD code=0;if(!GetExitCodeProcess(memory->handle.value,&code)||code!=STILL_ACTIVE)disconnect();}
  if(!memory&&!attach())return result;
  if(!IsWindow(window)){window=nullptr;EnumWindows(findWindow,reinterpret_cast<LPARAM>(this));}
  aspectRatio=height>0?float(width)/float(height):16.f/9.f;
  if(GetTickCount64()>=nextScan){aspectRatio=height>0?float(width)/float(height):16.f/9.f;nextScan=GetTickCount64()+700;scan(settings);}
  if(!players)return result;status="Conectado";
  std::array<float,16> matrix=cameraMatrix();
  if(!std::all_of(matrix.begin(),matrix.end(),[](float x){return std::isfinite(x);})||
   std::all_of(matrix.begin(),matrix.end(),[](float x){return x==0;})){
   status="Matriz ilegível ou inválida; confira a versão dos offsets";return result;}
  Vec3 localPosition=memory->read<Vec3>(localRoot+offsets.at("Primitive.Position"),Vec3{NAN,NAN,NAN});
  for(const auto& e:entities){
   auto hp=healthOf(e.humanoid,memory->number(e.humanoid+offsets.at("Humanoid.MaxHealth"))),max=memory->number(e.humanoid+offsets.at("Humanoid.MaxHealth"));
   if(!std::isfinite(hp)||!std::isfinite(max)||(hp<=0&&!settings.dead)||max<=0)continue;
   Vec3 bad{NAN,NAN,NAN};auto head=memory->read<Vec3>(e.head+offsets.at("Primitive.Position"),bad);
   auto root=memory->read<Vec3>(e.root+offsets.at("Primitive.Position"),bad);
   float distance=std::sqrt(std::pow(root.x-localPosition.x,2.f)+std::pow(root.y-localPosition.y,2.f)+std::pow(root.z-localPosition.z,2.f));
   if(std::isfinite(distance)&&distance>settings.maxDistance)continue;
   auto top=project({head.x,head.y+.8f,head.z},matrix,width,height);
   auto bottom=project({root.x,root.y-3,root.z},matrix,width,height);
   auto aim=project(settings.point==0?head:root,matrix,width,height);
   if(!top||!bottom||!aim)continue;
   float h=std::abs(bottom->y-top->y);if(h<2||h>height*5)continue;
   float cx=(top->x+bottom->x)/2;
   Visual v{e.id,*aim,{cx,std::min(top->y,bottom->y)},{cx,std::max(top->y,bottom->y)},h*.55f,hp,max,e.name,distance};
   v.tool=e.tool;v.seated=e.seated;v.headPos=head;v.rootPos=root;
   v.local=e.local;v.npc=e.npc;v.teammate=e.teammate;v.armor=e.armor;
   memory->bytes(e.root+offsets.at("Primitive.Rotation"),v.rotation.data(),sizeof(v.rotation));
   v.velocity=memory->read<Vec3>(e.root+offsets.at("Primitive.AssemblyLinearVelocity"),Vec3{0,0,0});
   std::array<std::optional<Vec2>,20> projected{};
   float minX=INFINITY,minY=INFINITY,maxX=-INFINITY,maxY=-INFINITY;int corners=0;
   for(size_t i=0;i<e.parts.size();i++){
    if(!validAddress(e.parts[i]))continue;
    auto position=memory->read<Vec3>(e.parts[i]+offsets.at("Primitive.Position"),bad);
    v.world[i]=position;v.hasWorld[i]=std::isfinite(position.x+position.y+position.z);
    projected[i]=project(position,matrix,width,height);
    auto size=memory->read<Vec3>(e.parts[i]+offsets.at("Primitive.Size"),bad);
    std::array<float,9> rotation{};
    if(!memory->bytes(e.parts[i]+offsets.at("Primitive.Rotation"),rotation.data(),sizeof(rotation))||
     !std::isfinite(size.x+size.y+size.z)||size.x<=0||size.y<=0||size.z<=0||size.x>100||size.y>100||size.z>100)continue;
    for(int x:{-1,1})for(int y:{-1,1})for(int z:{-1,1}){
     Vec3 d{x*size.x*.5f,y*size.y*.5f,z*size.z*.5f};
     auto corner=project({position.x+rotation[0]*d.x+rotation[1]*d.y+rotation[2]*d.z,
      position.y+rotation[3]*d.x+rotation[4]*d.y+rotation[5]*d.z,
      position.z+rotation[6]*d.x+rotation[7]*d.y+rotation[8]*d.z},matrix,width,height);
     if(corner){minX=std::min(minX,corner->x);maxX=std::max(maxX,corner->x);minY=std::min(minY,corner->y);maxY=std::max(maxY,corner->y);corners++;}
    }
   }
   if(corners>=8&&maxY-minY>=2&&maxY-minY<height*5){v.top={(minX+maxX)*.5f,minY};v.bottom={(minX+maxX)*.5f,maxY};v.width=maxX-minX;}
   if(settings.skeleton){
    auto add=[&](int a,int b){if(projected[a]&&projected[b])v.bones.push_back({*projected[a],*projected[b]});};
    if(e.parts[2])for(auto [a,b]:r15Edges)add(a,b);else for(auto [a,b]:r6Edges)add(a,b);
   }
   result.push_back(std::move(v));
  }
  status="Conectado | "+std::to_string(entities.size())+" jogadores | "+std::to_string(result.size())+" projetados";
  return result;
 }
};
