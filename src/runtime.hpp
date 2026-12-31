#pragma once
#include "engine.hpp"
#include "interface.hpp"
#include <deque>
#include <chrono>
#include <unordered_set>

struct SceneOcclusion {
 struct Box {Vec3 position,size;std::array<float,9> r;};
 std::vector<Box> boxes;
 ULONGLONG next=0;
 void update(Engine& e,bool needed) {
  if(!needed||GetTickCount64()<next||!e.reader()||!validAddress(e.workspace()))return;
  next=GetTickCount64()+1800;boxes.clear();
  std::vector<std::pair<Address,int>> todo{{e.workspace(),0}};int budget=4500;
  auto* m=e.reader();auto& o=e.offsetTable();
  while(!todo.empty()&&budget-->0){
   auto [parent,depth]=todo.back();todo.pop_back();
   for(auto c:e.childrenOf(parent)){
    auto cls=e.classOf(c);
    if(cls=="Model"){
     bool character=false;for(auto ch:e.childrenOf(c))if(e.classOf(ch)=="Humanoid"){character=true;break;}
     if(character)continue;
    }
    if((cls=="Model"||cls=="Folder")&&depth<5){todo.push_back({c,depth+1});continue;}
    if(cls!="Part"&&cls!="MeshPart"&&cls!="UnionOperation"&&cls!="WedgePart")continue;
    float transparency=m->number(c+o.at("BasePart.Transparency"));
    if(!std::isfinite(transparency)||transparency>.5f)continue;
    Address p=e.field(c,"BasePart.Primitive");Box b;
    b.position=m->read<Vec3>(p+o.at("Primitive.Position"),{NAN,NAN,NAN});
    b.size=m->read<Vec3>(p+o.at("Primitive.Size"),{NAN,NAN,NAN});
    if(!std::isfinite(b.position.x+b.position.y+b.position.z+b.size.x+b.size.y+b.size.z)||
      b.size.x<=.3f||b.size.y<=.3f||b.size.z<=.3f||b.size.x*b.size.y*b.size.z<3)continue;
    if(!m->bytes(p+o.at("Primitive.Rotation"),b.r.data(),sizeof(b.r)))continue;
    boxes.push_back(b);if(boxes.size()>=1600)return;
   }
  }
 }
 bool visible(Vec3 from,Vec3 to) const {
  for(auto& b:boxes){
   float start[3],delta[3],half[]={b.size.x*.5f,b.size.y*.5f,b.size.z*.5f};
   Vec3 p{from.x-b.position.x,from.y-b.position.y,from.z-b.position.z},dir{to.x-from.x,to.y-from.y,to.z-from.z};
   bool inside=true;
   for(int k=0;k<3;k++){
    start[k]=b.r[k]*p.x+b.r[3+k]*p.y+b.r[6+k]*p.z;
    delta[k]=b.r[k]*dir.x+b.r[3+k]*dir.y+b.r[6+k]*dir.z;
    inside=inside&&std::abs(start[k])<=half[k];
   }
   if(inside)continue; 
   float low=.002f,high=.996f;bool intersects=true;
   for(int k=0;k<3;k++){
    if(std::abs(delta[k])<1e-6f){if(std::abs(start[k])>half[k])intersects=false;continue;}
    float a=(-half[k]-start[k])/delta[k],z=(half[k]-start[k])/delta[k];
    if(a>z)std::swap(a,z);low=std::max(low,a);high=std::min(high,z);
   }
   if(intersects&&low<=high)return false;
  }return true;
 }
};
struct Runtime {
 Engine engine;
 SceneOcclusion occlusion;
 std::unordered_map<Address,std::deque<std::pair<Vec3,float>>> trails;
 std::vector<Visual> actors;
 std::array<float,16> matrix{};
 Vec3 camera{};
 Address locked=0;
 Vec2 remainder{};
 uint64_t frames=0;
 int renderedActors=0;
 struct AimState {
  uint64_t target=0;int candidates=0,projected=0;float nearest=INFINITY;
  bool enabled=false,held=false;DWORD inputError=0;unsigned inputCalls=0;
 } aimState;
 explicit Runtime(const Offsets& o):engine(o){}
 bool sampleKey(const std::string& key) const {
  int vk=key=="Mouse Dir."||key=="MouseRight"?VK_RBUTTON:key=="Mouse Esq."||key=="MouseLeft"?VK_LBUTTON:
   key=="Mouse Meio"||key=="MouseMiddle"?VK_MBUTTON:key=="Mouse 4"?VK_XBUTTON1:key=="Mouse 5"?VK_XBUTTON2:0;
  if(!vk&&key=="Insert")vk=VK_INSERT;
  if(!vk&&key=="Home")vk=VK_HOME;
  if(!vk&&key=="Delete")vk=VK_DELETE;
  if(!vk&&key=="PageUp")vk=VK_PRIOR;
  if(!vk&&key=="PageDown")vk=VK_NEXT;
  if(!vk&&key.size()==1)vk=VkKeyScanA(key[0])&255;
  if(!vk){for(int k=ImGuiKey_NamedKey_BEGIN;k<ImGuiKey_GamepadStart;k++){
   if(key==ImGui::GetKeyName(ImGuiKey(k))){
    if(k>=ImGuiKey_A&&k<=ImGuiKey_Z)vk='A'+k-ImGuiKey_A;
    else if(k>=ImGuiKey_F1&&k<=ImGuiKey_F12)vk=VK_F1+k-ImGuiKey_F1;
    else if(k==ImGuiKey_LeftShift)vk=VK_LSHIFT;
    else if(k==ImGuiKey_LeftCtrl)vk=VK_LCONTROL;
    else if(k==ImGuiKey_LeftAlt)vk=VK_LMENU;
    else if(k==ImGuiKey_Space)vk=VK_SPACE;
    break;
   }
  }}
  return vk>0&&(GetAsyncKeyState(vk)&0x8000);
 }
 void update(const xyz::DisplayState& s,int w,int h,float time){
  Settings st;st.maxDistance=int(std::max(s.ranges[4],s.ranges[1])/.28f)+50;
  st.includeSelf=s.checks[1].enabled;st.npcs=s.checks[2].enabled||s.checks[33].enabled;st.dead=s.checks[3].enabled;
  actors=engine.read(w,h,st);matrix=engine.viewMatrix();frames++;
  if(engine.reader()&&validAddress(engine.workspace())){
   Address c=engine.field(engine.workspace(),"Workspace.CurrentCamera");
   camera=engine.reader()->read<Vec3>(c+engine.offsetTable().at("Camera.Position"),{NAN,NAN,NAN});
  }
  occlusion.update(engine,s.checks[4].enabled||s.checks[5].enabled||s.checks[6].enabled||s.checks[32].enabled);
  std::unordered_set<Address> alive;
  for(auto& v:actors){
   alive.insert(v.id);auto& trail=trails[v.id];
   float life=std::clamp(s.ranges[18],100.f,8000.f)/1000.f;
   bool moved=trail.empty();
   if(!moved){
    auto p=trail.back().first;
    moved=(p.x-v.rootPos.x)*(p.x-v.rootPos.x)+(p.y-v.rootPos.y)*(p.y-v.rootPos.y)+(p.z-v.rootPos.z)*(p.z-v.rootPos.z)>.012f;
   }
   if(moved&&(trail.empty()||time-trail.back().second>.045f))trail.push_back({v.rootPos,time});
   while(!trail.empty()&&(time-trail.front().second>life||trail.size()>180))trail.pop_front();
  }
  for(auto it=trails.begin();it!=trails.end();)if(!alive.count(it->first))it=trails.erase(it);else ++it;
 }
 xyz::EspActor convert(const Visual& v,int w,int h,float time)const {
  xyz::EspActor a;a.id=v.id;a.name=v.name;a.tool=v.tool.empty()?"Desarmado":v.tool;
  a.hp=v.hp;a.maxHp=v.maxHp;a.armor=v.armor;a.distance=v.distance*.28f;
  a.npc=v.npc;a.local=v.local;
  a.min={v.top.x-v.width*.5f,v.top.y};a.max={v.top.x+v.width*.5f,v.bottom.y};
  a.head={v.aim.x,v.aim.y};a.root={v.bottom.x,(v.top.y+v.bottom.y)*.5f};
  auto point=[&](Vec3 q)->std::optional<ImVec2>{auto z=project(q,matrix,w,h);if(!z)return {};return ImVec2{z->x,z->y};};
  if(auto q=point(v.headPos))a.head=*q;
  for(int k=0;k<20;k++)if(v.hasWorld[k])if(auto q=point(v.world[k])){a.joints[k]=*q;a.valid[k]=true;}
  if(v.hasWorld[2])a.edges.assign(std::begin(r15Edges),std::end(r15Edges));
  else a.edges.assign(std::begin(r6Edges),std::end(r6Edges));
  auto R=v.rotation;
  Vec3 look{v.headPos.x-R[2]*3,v.headPos.y-R[5]*3,v.headPos.z-R[8]*3};
  a.look=point(look).value_or(a.head);
  auto rad=point({v.headPos.x+.55f,v.headPos.y,v.headPos.z});
  a.headRadius=rad?std::clamp(std::hypot(rad->x-a.head.x,rad->y-a.head.y),2.f,100.f):10;
  a.box3d=true;
  for(int k=0;k<8;k++){
   Vec3 local{(k&1?1.6f:-1.6f),(k&2?2.7f:-3.f),(k&4?.9f:-.9f)};
   Vec3 q{v.rootPos.x+R[0]*local.x+R[1]*local.y+R[2]*local.z,
    v.rootPos.y+R[3]*local.x+R[4]*local.y+R[5]*local.z,
    v.rootPos.z+R[6]*local.x+R[7]*local.y+R[8]*local.z};
   auto p=point(q);if(!p){a.box3d=false;break;}a.corners[k]=*p;
  }
  for(int k=0;k<40;k++){
   float t=6.2831853f*k/40+time*.8f;
   auto q=point({v.rootPos.x+std::cos(t)*2.4f,v.rootPos.y+.3f+std::sin(time)*1.15f,v.rootPos.z+std::sin(t)*2.4f});
   if(q)a.hoop.push_back(*q);
   q=point({v.headPos.x+std::cos(t)*1.2f,v.headPos.y+.55f,v.headPos.z+std::sin(t)*1.2f});
   if(q)a.hat.push_back(*q);
  }
  a.hatTip=point({v.headPos.x,v.headPos.y+1.35f,v.headPos.z}).value_or(a.head);
  auto it=trails.find(v.id);
  if(it!=trails.end())for(auto& n:it->second)if(auto q=point({n.first.x,n.first.y-2.8f,n.first.z}))a.trail.push_back(*q);
  std::string tool=v.tool;std::transform(tool.begin(),tool.end(),tool.begin(),[](unsigned char c){return char(std::tolower(c));});
  a.category=tool.empty()?"Unarmed":tool.find("gren")!=std::string::npos||tool.find("granad")!=std::string::npos?"Granadas":
   tool.find("knife")!=std::string::npos||tool.find("faca")!=std::string::npos||tool.find("sword")!=std::string::npos?"Corpo a Corpo":"Armas";
  a.visibilityKnown=std::isfinite(camera.x+camera.y+camera.z)&&occlusion.next>0;
  if(a.visibilityKnown)a.visible=occlusion.visible(camera,v.headPos);
  return a;
 }
 
 void draw(const xyz::DisplayState& s,ImFont* font,int w,int h,float time,float dt,bool active){
  auto d=ImGui::GetBackgroundDrawList();Vec2 center{w*.5f,h*.5f};
  renderedActors=0;
  aimState.target=0;aimState.candidates=0;aimState.projected=0;aimState.nearest=INFINITY;
  aimState.enabled=s.checks[35].enabled;aimState.held=sampleKey(s.keys[0]);
  const Visual* target=nullptr;float best=INFINITY;Vec2 targetPoint{};
  for(auto& v:actors) {
   auto a=convert(v,w,h,time);
   renderedActors+=xyz::renderActor(d,font,a,s,time).actors;
   if(v.local||v.hp<=0||(v.npc&&!s.checks[33].enabled)||(v.teammate&&s.checks[54].enabled)||a.distance>s.ranges[1])continue;
   Vec3 aim=s.choices[0]==1?v.rootPos:v.headPos;
   if(s.checks[32].enabled&&(!a.visibilityKnown||!a.visible))continue;
   if(s.checks[55].enabled&&std::isfinite(v.velocity.x+v.velocity.y+v.velocity.z)&&
      std::abs(v.velocity.x)+std::abs(v.velocity.y)+std::abs(v.velocity.z)<3000){
    float t=std::clamp(s.ranges[10],0.f,250.f)/1000;
    aim.x+=v.velocity.x*t;aim.y+=v.velocity.y*t;aim.z+=v.velocity.z*t;
   }
   auto q=project(aim,matrix,w,h);if(!q)continue;
   if(s.choices[0]==2)for(int k=0;k<20;k++)if(s.marks[k]&&v.hasWorld[k]){
    auto j=project(v.world[k],matrix,w,h);
    if(j&&std::hypot(j->x-center.x,j->y-center.y)<std::hypot(q->x-center.x,q->y-center.y))q=j;
   }
   float dist=(q->x-center.x)*(q->x-center.x)+(q->y-center.y)*(q->y-center.y);
   aimState.projected++;aimState.nearest=std::min(aimState.nearest,std::sqrt(dist));
   bool in=dist<=s.ranges[0]*s.ranges[0];
   if(in)aimState.candidates++;
   bool sticky=s.checks[31].enabled&&v.id==locked;
   float score=s.checks[30].enabled?dist:a.distance*a.distance;
   if(in&&(sticky||(!target||score<best))){
    if(target&&target->id==locked&&s.checks[31].enabled)continue;
    target=&v;best=score;targetPoint=*q;
   }
  }
  auto col=s.colors[26];
  if(s.checks[37].enabled)col=ImColor::HSV(std::fmod(time*.15f,1.f),.8f,1.f);
  if(s.checks[36].enabled)d->AddCircle({center.x,center.y},s.ranges[0],col,96,1.2f);
  if(target)aimState.target=target->id;
  if(!active||!aimState.enabled||!aimState.held||!target){locked=0;remainder={};return;}
  locked=target->id;
  if(s.checks[56].enabled)d->AddLine({center.x,center.y},{targetPoint.x,targetPoint.y},col,1.3f);
  if(s.checks[57].enabled)d->AddCircle({targetPoint.x,targetPoint.y},5,col,24,1.5f);
  auto step=aimStep({targetPoint.x-center.x,targetPoint.y-center.y},s.ranges[9],1,dt);
  step.x+=remainder.x;step.y+=remainder.y;
  LONG dx=LONG(std::lround(std::clamp(step.x,-1000.f,1000.f))),dy=LONG(std::lround(std::clamp(step.y,-1000.f,1000.f)));
  remainder={step.x-dx,step.y-dy};
  if(dx||dy){INPUT input{};input.type=INPUT_MOUSE;input.mi.dx=dx;input.mi.dy=dy;input.mi.dwFlags=MOUSEEVENTF_MOVE;
   aimState.inputCalls++;
   if(SendInput(1,&input,sizeof(input))!=1){aimState.inputError=GetLastError();remainder={};}
   else aimState.inputError=0;}
 }
};
