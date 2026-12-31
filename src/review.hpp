#pragma once
namespace review {
static int liveCheck(desktop::Renderer& gpu,xyz::Panel& panel){
 Offsets offsets(rootPath()/"roblox-offsets.json");Runtime runtime(offsets);
 int w=1920,h=1080;
 runtime.update(panel.values(),w,h,1);
 if(runtime.engine.window){RECT r{};if(GetClientRect(runtime.engine.window,&r)&&r.right>0&&r.bottom>0){w=r.right;h=r.bottom;}}
 if(!gpu.connect(nullptr,unsigned(w),unsigned(h)))return 86;
 auto& io=ImGui::GetIO();io.DisplaySize={float(w),float(h)};io.DeltaTime=1.f/60;
 for(int k=0;k<8;k++){runtime.update(panel.values(),w,h,1+k*.08f);Sleep(80);}
 auto draw=[&](){
  ImGui_ImplDX11_NewFrame();ImGui::NewFrame();
  runtime.draw(panel.values(),io.Fonts->Fonts[1],w,h,2,1.f/60,false);
  ImGui::Render();gpu.render(true);
 };
 draw();
 nlohmann::json report={{"status",runtime.engine.status},{"players",runtime.actors.size()},
  {"rendered_actors",runtime.renderedActors},{"normal_fov",panel.values().ranges[0]},
  {"normal_candidates",runtime.aimState.candidates},{"normal_target_selected",runtime.aimState.target!=0}};
 panel.values().ranges[0]=600;draw();
 report["wide_fov_candidates"]=runtime.aimState.candidates;
 report["wide_fov_target_selected"]=runtime.aimState.target!=0;
 report["mouse_input_calls"]=runtime.aimState.inputCalls;
 report["dimensions"]={w,h};
 gpu.snapshot(L"live-esp-overlay.png",0,0,w,h);
 std::ofstream out("live-verification.json");out<<report.dump(2);
 return runtime.renderedActors>0&&runtime.aimState.target&&runtime.aimState.inputCalls==0?0:87;
}
struct Stage{
 desktop::Renderer& gpu;xyz::Panel& panel;
 float time=1,scale=1;
 bool init(float z=1){
  scale=z;
  auto& io=ImGui::GetIO();
  io.ConfigInputTrickleEventQueue=false;
  if(!gpu.connect(nullptr,unsigned(xyz::CanvasW*z),unsigned(xyz::CanvasH*z)))return false;
  io.DisplaySize={float(gpu.width),float(gpu.height)};return true;
 }
 void advance(bool render=false){
  auto& io=ImGui::GetIO();io.DeltaTime=1.f/60;
  ImGui_ImplDX11_NewFrame();ImGui::NewFrame();time+=io.DeltaTime;
  panel.frame(scale,time,io.DeltaTime);ImGui::Render();if(render)gpu.render(true);
 }
 void settle(){for(int k=0;k<24;k++)advance();}
 void move(float x,float y){ImGui::GetIO().AddMousePosEvent((x+xyz::Left)*scale,(y+xyz::Top)*scale);}
 void click(float x,float y){move(x,y);auto& io=ImGui::GetIO();io.AddMouseButtonEvent(0,true);advance();io.AddMouseButtonEvent(0,false);advance();}
 void key(ImGuiKey k){auto& io=ImGui::GetIO();io.AddKeyEvent(k,true);advance();io.AddKeyEvent(k,false);advance();}
};
static int snapshots(desktop::Renderer& gpu,xyz::Panel& panel){
 Stage s{gpu,panel};if(!s.init())return 81;
 const wchar_t* names[xyz::PageCount]={L"01-ESP.png",L"02-Aimbot.png",L"07-Misc.png",L"04-Configs.png",L"05-Save-Configs.png"};
 for(int k=0;k<xyz::PageCount;k++){
  panel.select(k,true);s.advance(true);
  unsigned width=k==xyz::Misc?unsigned(xyz::Width+xyz::Left*2):gpu.width;
  if(!gpu.snapshot(names[k],0,44,width,584))return 82;
 }
 panel.select(0,true);
 for(int k=0;k<20;k++){
  auto& st=panel.values();
  for(int j=7;j<26;j++)st.checks[j].set(true);
  st.checks[29].set(true);st.checks[21].set(true);st.checks[22].set(true);
  st.rgb[15]=true;st.rgb[16]=true;
  st.choices[6]=1;s.advance(true);
 }
 if(!gpu.snapshot(L"03-ESP-completo.png",0,44,gpu.width,584))return 83;
 s.move(650,300);ImGui::GetIO().AddMouseWheelEvent(0,-4);s.settle();s.advance(true);
 if(!gpu.snapshot(L"06-Customize-RGB.png",0,44,gpu.width,584))return 83;
 return 0;
}
static int test(desktop::Renderer& gpu,xyz::Panel& panel){
 std::ofstream out("verification.txt");int fail=0;
 auto check=[&](bool v,std::string name){out<<(v?"PASS ":"FAIL ")<<name<<"\n";if(!v)fail++;};
 for(auto viewport:{ImVec2{1920,1080},ImVec2{1366,768},ImVec2{3840,2160},ImVec2{800,600}}){
  float k=desktop::compactScale(unsigned(viewport.x),unsigned(viewport.y));
  float width=(xyz::Width+xyz::Gap+xyz::Side)*k,height=xyz::Height*k;
  check(width<=1090.01f&&height<=494.01f&&width<=viewport.x-31&&height<=viewport.y-31,
   "original compact dimensions "+std::to_string(int(viewport.x)));
 }
 Stage t{gpu,panel};if(!t.init())return 84;
 t.advance();check(panel.lastPreview.actors==1,"ESP starts with visible preview");
 check(panel.lastPreview.parts[0]>0,"default skeleton is drawn");
 t.click(488,309);check(!panel.values().checks[7].enabled,"skeleton toggle changes state");
 t.click(489,309);check(panel.values().checks[7].enabled,"skeleton toggle restores state");
 t.click(830,140);check(panel.verified(3),"color picker opens");
 t.click(730,210);check(panel.verified(4),"color picker changes actual ESP color");
 t.key(ImGuiKey_Escape);
 t.click(780,140);check(panel.values().rgb[2],"RGB toggle beside skeleton color");
 t.move(282,300);ImGui::GetIO().AddMouseWheelEvent(0,-4);t.settle();
 check(panel.verified(5),"ESP list scrolls");
 t.key(ImGuiKey_2);t.settle();check(panel.selected()==xyz::Aim,"Aimbot navigation");
 t.click(494,285);check(panel.values().checks[35].enabled,"aim activation");
 t.click(452,480);check(panel.values().ranges[0]>200,"FOV slider updates");
 t.click(888,269);t.settle();check(!panel.hasPreview(),"collapse preview");
 t.click(888,269);t.settle();check(panel.hasPreview(),"open preview");
 auto& values=panel.values();
 values.rgb[15]=true;values.rgb[16]=true;
 panel.save("roundtrip.json");
 float saved=values.ranges[0];values.ranges[0]=12;
 check(panel.load("roundtrip.json")&&values.ranges[0]==saved,"configuration roundtrip");
 check(values.rgb[15]&&values.rgb[16],"independent RGB settings persist");
 check(xyz::effectColor(values,15,0)!=xyz::effectColor(values,15,1),"RGB hat animates over time");
 check(xyz::effectColor(values,15,0,0)!=xyz::effectColor(values,15,0,.5f),"RGB hat rim has a rainbow gradient");
 check(xyz::effectColor(values,16,0,.1f)!=xyz::effectColor(values,16,0,.7f),"RGB movement trail has a rainbow gradient");
 auto fixed=values;fixed.rgb[15]=false;
 check(xyz::effectColor(fixed,15,0)==xyz::effectColor(fixed,15,1),"static hat color stays static");
 {std::ofstream bad("roundtrip.json");bad<<R"({"version":2,"checks":[]})";}
 check(!panel.load("roundtrip.json")&&values.ranges[0]==saved,"invalid config preserves state");
 std::filesystem::remove("roundtrip.json");
 panel.directory(std::filesystem::current_path()/"test-profiles");
 check(panel.savePreset("Teste"),"save named profile to disk");
 auto names=panel.presetNames();check(std::find(names.begin(),names.end(),"Teste")!=names.end(),"list saved profiles");
 check(panel.loadPreset("Teste"),"load named profile from disk");
 check(!panel.savePreset("../escape"),"reject profile path traversal");
 check(!panel.savePreset("CON"),"reject reserved device name");
 check(panel.deletePreset("Teste"),"delete named profile");
 t.key(ImGuiKey_4);t.settle();check(panel.selected()==xyz::Settings,"Configs navigation");
 t.key(ImGuiKey_5);t.settle();check(panel.selected()==xyz::SaveConfigs,"Save Configs navigation");
 t.click(100,207);t.settle();check(panel.selected()==xyz::Misc,"Misc sidebar navigation");
 check(!panel.hasPreview(),"Misc uses its embedded effects preview");
 const int miscIds[]={70,71,72,73,74,75,76,87};
 for(int k=0;k<8;k++){
  bool before=values.checks[miscIds[k]].enabled;
  t.click(480,77+37.f*k);
  check(values.checks[miscIds[k]].enabled!=before,"Misc effect switch "+std::to_string(miscIds[k]));
  if(k==0)check(values.stats==values.checks[70].enabled,"Misc information switch updates measured statistics");
  t.click(480,77+37.f*k);
 }
 values.ranges[15]=50;float start=panel.effectTime();t.advance();float half=panel.effectTime()-start;
 values.ranges[15]=200;start=panel.effectTime();t.advance();float fast=panel.effectTime()-start;
 check(std::abs(fast-half*4)<.0001f,"Misc speed controls the effects clock");
 t.click(695,504);float frozen=panel.effectTime();t.settle();
 check(panel.isPaused()&&panel.effectTime()==frozen,"Misc pause freezes effects without clock drift");
 t.click(695,504);t.advance();check(!panel.isPaused()&&panel.effectTime()>frozen,"Misc resume continues effects");
 bool esp=values.checks[7].enabled;auto espColor=values.colors[2];
 values.ranges[15]=10;values.ranges[16]=0;
 for(int id:miscIds)if(id!=70)values.checks[id].set(false);
 t.click(350,504);t.settle();
 bool restored=values.ranges[15]==100&&values.ranges[16]==100;
 for(int id:miscIds)if(id!=70)restored=restored&&values.checks[id].enabled;
 check(restored,"Misc restore resets decorative effects");
 check(values.checks[7].enabled==esp&&values.colors[2]==espColor,"Misc restore preserves ESP settings");
 for(int k=0;k<3;k++){
  auto before=values.colors[40+k];float y=77+38.f*k;
  t.click(830,y);t.click(700,y+80);t.key(ImGuiKey_Escape);
  check(values.colors[40+k]!=before,"Misc theme color picker "+std::to_string(k));
 }
 values.checks[70].set(true);values.stats=true;values.ranges[15]=63;values.ranges[16]=37;
 auto primary=values.colors[40];panel.save("misc-roundtrip.json");
 values.checks[70].set(false);values.stats=false;values.ranges[15]=100;values.ranges[16]=100;values.colors[40]=0;
 check(panel.load("misc-roundtrip.json")&&values.stats&&values.ranges[15]==63&&values.ranges[16]==37&&values.colors[40]==primary,
       "Misc effects and information persist in saved profiles");
 std::filesystem::remove("misc-roundtrip.json");
 values.stats=false;values.checks[70].set(false);
 panel.select(0,true);
 for(int rig=0;rig<2;rig++){
  auto actor=xyz::previewActor({20,60},{280,406},1,rig);
  actor.armor=60;
  for(int index=0;index<20;index++){
   xyz::DisplayState state=values;
   for(int k=7;k<26;k++)state.checks[k].set(false);
   state.checks[0].set(true);state.checks[5].set(false);
   state.checks[7+std::min(index,18)].set(true);
   if(index==19){state.checks[7].set(true);state.checks[29].set(true);}
   if(index>=14&&index<=18){
    state.checks[21].set(true);
    actor.category=index==16?"Granadas":index==17?"Corpo a Corpo":index==18?"Unarmed":"Armas";
    state.checks[index==14?22:7+index].set(true);
   }
   ImGui::GetIO().DeltaTime=1.f/60;
   ImGui_ImplDX11_NewFrame();ImGui::NewFrame();
   auto draw=ImGui::GetBackgroundDrawList();int before=draw->VtxBuffer.Size;
   auto metrics=xyz::renderActor(draw,ImGui::GetIO().Fonts->Fonts[1],actor,state,1);
   check(metrics.parts[index]>0&&draw->VtxBuffer.Size>before,
    std::string(rig?"R6 ":"R15 ")+xyz::effectNames[index]);
   ImGui::Render();
  }
 }
 auto actor=xyz::previewActor({20,60},{280,406},1);auto state=values;
 auto count=[&](const xyz::EspActor& a,const xyz::DisplayState& s){
  ImGui::GetIO().DeltaTime=1.f/60;ImGui_ImplDX11_NewFrame();ImGui::NewFrame();
  auto m=xyz::renderActor(ImGui::GetBackgroundDrawList(),ImGui::GetIO().Fonts->Fonts[1],a,s,1);
  ImGui::Render();return m.actors;
 };
 state.checks[0].set(false);check(!count(actor,state),"ESP master switch");
 state.checks[0].set(true);state.checks[1].set(false);actor.local=true;
 check(!count(actor,state),"self filter");actor.local=false;
 actor.npc=true;state.checks[2].set(false);check(!count(actor,state),"NPC filter");
 state.checks[2].set(true);check(count(actor,state),"NPC inclusion");actor.npc=false;
 actor.hp=0;state.checks[3].set(false);check(!count(actor,state),"dead filter");
 state.checks[3].set(true);check(count(actor,state),"dead inclusion");actor.hp=100;
 actor.distance=5001;check(!count(actor,state),"maximum distance");
 actor.distance=20;actor.visible=false;state.checks[5].set(true);check(!count(actor,state),"occluded sample filter");
 actor.visible=true;check(count(actor,state),"visible sample inclusion");
 {
  auto clean=state;for(int k=7;k<26;k++)clean.checks[k].set(false);
  clean.checks[7].set(true);clean.checks[27].set(false);clean.checks[28].set(false);
  clean.checks[5].set(false);
  ImGui::GetIO().DeltaTime=1.f/60;ImGui_ImplDX11_NewFrame();ImGui::NewFrame();
  auto dl=ImGui::GetBackgroundDrawList();
  xyz::renderActor(dl,ImGui::GetIO().Fonts->Fonts[1],actor,clean,1);
  int blacks=0;
  for(auto& v:dl->VtxBuffer)if((v.col>>24)>40&&(v.col&0xffffff)==0)blacks++;
  check(blacks==0,"clean skeleton has no black outline");
  ImGui::Render();
 }
 SceneOcclusion blocker;blocker.boxes.push_back({{0,0,5},{2,2,2},{1,0,0,0,1,0,0,0,1}});
 check(!blocker.visible({0,0,0},{0,0,10}),"occlusion box intersection");
 check(blocker.visible({0,0,0},{10,0,0}),"occlusion clear ray");
 for(float scale:{.65f,1.f,1.5f}){
  bool ok=t.init(scale);for(int tab=0;tab<xyz::PageCount&&ok;tab++){panel.select(tab,true);t.advance(true);ok=panel.verified(19)&&ImGui::GetDrawData()->TotalVtxCount>500;}
  check(ok,"layout scale "+std::to_string(scale));
 }
 std::array<float,16> matrix={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
 auto center=project({0,0,0},matrix,1920,1080);
 check(center&&center->x==960&&center->y==540,"world projection");
 check(!project({NAN,0,0},matrix,1920,1080),"invalid world coordinates");
 out<<"Failures: "<<fail<<"\n";return fail?85:0;
}
}

