#pragma once
void Panel::openPopup(Popup kind,int id,Rect r) {
    popup=kind; popIndex=id;popT=0; active=-1; handled=true;
    r.x=std::clamp(r.x,8.f,Width-r.w-8);
    if(r.y+r.h>Height-8)r.y-=r.h+34;
    r.y=std::clamp(r.y,7.f,Height-r.h-8);
    popRect=r;
}
void Panel::closePopup() {
    popup=Popup::None;active=-1;popItems.clear();
}
void Panel::drawPopup() {
    insidePopup=true;
    popT=smooth(popT,1,28);
    float x=popRect.x,y=popRect.y,w=popRect.w,h=popRect.h;
    opacity=.46f+popT*.54f;
    for(int i=9;i>=1;i--)box(x-i,y-i+2,w+i*2,h+i*2,rgba(0,0,0,11),10+i);
    box(x,y,w,h,rgb(19,22,33),9);
    border(x,y,w,h,rgba(182,192,216,81),9);
    bool wasOpen=!handled;
    switch(popup) {
    case Popup::Menu:{
        const char* labels[]={"Centralizar","Tamanho original","Mostrar / ocultar FPS","Restaurar ajustes","Minimizar","Fechar"};
        for(int i=0;i<6;i++){
            Rect r{x+5,y+6+i*31.f,w-10,30};
            if(over(r))box(r.x,r.y,r.w,r.h,alpha(accent,.25f),5);
            text(x+15,r.y+15,labels[i],res.medium,19.5f,white,0,w-22);
            if(button(r)){
                if(i==2){state.stats=!state.stats;state.checks[70].set(state.stats);}
                else if(i==3){resetState();notice("Ajustes restaurados");}
                else action=i==0?Action::Recenter:i==1?Action::ResetScale:i==4?Action::Minimize:Action::Quit;
                closePopup();break;
            }
        }break;}
    case Popup::Options:
        for(int i=0;i<int(popItems.size());i++){
            Rect r{x+5,y+6+i*30.f,w-10,29};bool chosen=state.choices[popIndex]==i;
            if(over(r)||chosen)box(r.x,r.y,r.w,r.h,alpha(accent,over(r)?.27f:.14f),5);
            text(x+13,r.y+14,popItems[i].c_str(),res.medium,20,chosen?accentLight:white,0,w-34);
            if(chosen)icon(Icon::Check,x+w-17,r.y+14,13.4f,accentLight);
            if(button(r)){state.choices[popIndex]=i;closePopup();break;}
        }
        break;
    case Popup::Color:{
        Rect sv{x+13,y+13,178,137},hr{x+200,y+13,16,137};
        if(button(sv))active=4000;
        if(button(hr))active=4001;
        if(active==4000){sat=clamp01((mx-sv.x)/sv.w);val=1-clamp01((my-sv.y)/sv.h);}
        if(active==4001)hue=clamp01((my-hr.y)/hr.h);
        auto pure=hsv(hue,1,1);
        ImU32 wht=ink(rgb(255,255,255));
        d->AddRectFilledMultiColor(p(sv.x,sv.y),p(sv.x+sv.w,sv.y+sv.h),wht,ink(pure),ink(pure),wht);
        gradient(sv.x,sv.y,sv.w,sv.h,rgba(0,0,0,0),rgb(0,0,0));
        for(int k=0;k<6;k++)gradient(hr.x,hr.y+hr.h*k/6.f,hr.w,hr.h/6+.15f,hsv(k/6.f,1,1),hsv((k+1)/6.f,1,1));
        float sx=sv.x+sat*sv.w,sy=sv.y+(1-val)*sv.h;
        ring(sx,sy,5.9f,rgba(0,0,0,200),2);ring(sx,sy,4.2f,white,1.7f);
        border(hr.x-2,hr.y+hr.h*hue-2.5f,hr.w+4,5,white,1);
        if(active==4000||active==4001)state.colors[popIndex]=hsv(hue,sat,val);
        ImU32 cl=state.colors[popIndex];
        char str[16];std::snprintf(str,sizeof(str),"#%02X%02X%02X",cl&255,(cl>>8)&255,(cl>>16)&255);
        box(x+13,y+163,22,22,cl,5);
        text(x+43,y+174,str,res.medium,21,white);
        if(pill(266,"OK",{x+157,y+161,59,25},true)||ImGui::IsKeyPressed(ImGuiKey_Enter,false))closePopup();
        break;}
    case Popup::Binding:{
        text(x+w/2,y+23,"Pressione uma tecla",res.semibold,21,white,.5f);
        text(x+w/2,y+54,"Esc para cancelar",res.regular,18.5f,secondary,.5f);
        if(wasOpen){
            for(int k=ImGuiKey_NamedKey_BEGIN;k<ImGuiKey_GamepadStart;k++) {
                ImGuiKey key=static_cast<ImGuiKey>(k);
                if(ImGui::IsKeyPressed(key,false)) {
                    if(key==ImGuiKey_Backspace||key==ImGuiKey_Delete)state.keys[popIndex].clear();
                    else state.keys[popIndex]=ImGui::GetKeyName(key);
                    closePopup();break;
                }
            }
            constexpr const char* mouse[]={"Mouse Esq.","Mouse Dir.","Mouse Meio","Mouse 4","Mouse 5"};
            for(int k=0;k<5;k++)if(ImGui::IsMouseClicked(k)) {
                state.keys[popIndex]=mouse[k];closePopup();handled=true;break;
            }
        }break;}
    case Popup::Name:{
        auto& io=ImGui::GetIO();
        io.WantTextInput=true;
        for(ImWchar c:io.InputQueueCharacters){
            if(c<32||c>255||input.size()>=28)continue;
            if(c<128)input.push_back((char)c);
            else {input.push_back((char)(192|(c>>6)));input.push_back((char)(128|(c&63)));}
        }
        if(ImGui::IsKeyPressed(ImGuiKey_Backspace)&&!input.empty()){
            size_t j=input.size()-1;while(j>0&&((unsigned char)input[j]&192)==128)j--;input.erase(j);
        }
        box(x+10,y+11,w-20,35,rgba(46,50,67,210),6);
        border(x+10,y+11,w-20,35,alpha(accent,.7f),6);
        text(x+20,y+28,input.c_str(),res.medium,21,white,0,w-48);
        float caret=x+20+std::min(w-47,measure(input.c_str(),res.medium,21));
        if(std::fmod(now,1.f)<.6f)line(caret+1,y+18,caret+1,y+38,white);
        if(pill(267,"Cancelar",{x+11,y+61,133,31},false)){closePopup();break;}
        if(pill(268,popIndex?"Salvar":"Adicionar",{x+w-145,y+61,134,31},true)||ImGui::IsKeyPressed(ImGuiKey_Enter,false)){
            if(input.find_first_not_of(' ')!=std::string::npos) {
                if(!savePreset(input)) {notice("Use outro nome para o perfil");break;}
                closePopup();
            }
        }
        break;}
    default:break;
    }
    opacity=1;insidePopup=false;
}
