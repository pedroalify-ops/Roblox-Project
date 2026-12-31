#pragma once

void Panel::rain(Rect r,int count,int seed,float power) {
    clipIn(r);
    const float spacing=15.7f;
    for(int col=0;col<count;col++) {
        int id=seed+col*61;
        float px=std::floor(r.x+(col+.08f+.83f*noise(id))*r.w/count);
        float speed=56+noise(id+7)*75;
        float span=r.h+spacing*21;
        float distance=(effectNow*speed+noise(id+2)*span);
        float head=r.y-25+std::fmod(distance,span);
        int length=6+int(noise(id+4)*13);
        float brightness=power*(.59f+.41f*noise(id+5));
        for(int row=0;row<length;row++) {
            float y=head-row*spacing;
            if(y<r.y-8 || y>r.y+r.h+7) continue;
            float m=1-float(row)/length;
            float a=brightness*(.09f+.91f*m);
            int digit=int(noise(id*7919+row*11+int(effectNow*1.6f+noise(row+id)*15))*2);
            if(row==0)glow(px,y,8,11,rgb(211,226,255),a*.22f);
            text(px,y,digit?"1":"0",res.regular,17.8f,alpha(rgb(223,229,246),a),.5f);
        }
    }
    clipOut();
}
void Panel::links(Rect r,int count,int seed,float power) {
    clipIn(r);
    ImVec2 points[96];
    count=std::min(count,96);
    const float reach=r.w<320?77.f:100.f;
    auto wrap=[](float a,float b){return a-b*std::floor(a/b);};
    for(int i=0;i<count;i++) {
        int id=seed+i*43;
        float speed=8+noise(id+1)*18;
        float phase=noise(id+3)*6.2831853f;
        points[i]={r.x+wrap(noise(id)*r.w+std::cos(phase)*speed*effectNow,r.w),
                   r.y+wrap(noise(id+2)*r.h+std::sin(phase)*speed*effectNow,r.h)};
    }
    for(int i=0;i<count;i++) {
        auto a=points[i];
        float blink=.76f+.24f*std::sin(effectNow*1.55f+4*i);
        ImU32 v=rgb(218,229,242);
        for(int j=0;j<i;j++) {
            auto b=points[j];
            float dist2=square(a.x-b.x)+square(a.y-b.y);
            if(dist2>=reach*reach) continue;
            float fade=1.f-std::sqrt(dist2)/reach;
            line(a.x,a.y,b.x,b.y,alpha(v,power*fade*.58f),.84f);
        }
        if(over(r)) {
            float dist=std::sqrt(square(a.x-mx)+square(a.y-my));
            if(dist<108)line(a.x,a.y,mx,my,alpha(v,.4f*power*(1-dist/108)),.8f);
        }
        float rad=.7f+noise(i+7)*1.08f;
        dot(a.x,a.y,rad,alpha(v,power*blink*.97f));
        if(rad>1.35f) glow(a.x,a.y,6,6,v,power*.27f);
    }
    clipOut();
}
void Panel::drawBackdrop() {
    const bool config=tab==Settings||tab==SaveConfigs;
    float dark=state.checks[81].t, flat=state.checks[82].t;
    for(int k=12;k>=1;--k)
        box(-k,1-k,Width+2*k,Height+2*k,rgba(0,0,0,(13-k)*.46f),13+k);
    box(0,0,Width,Height,blend(config?rgba(13,15,19,225):rgba(13,16,27,226),rgb(0,0,0),flat),13);
    box(0,0,180,Height,rgba(8,10,17,102),13,ImDrawFlags_RoundCornersLeft);
    clipIn({0,0,Width,Height});
    if(!config) {
        glow(395,35,430,250,rgb(63,80,124),.13f);
        glow(610,490,500,328,rgb(39,47,80),.18f);
    }
    float particles=(1-state.checks[83].t)*(1-flat*.6f);
    float rainPower=particles*state.checks[71].t*(config?state.checks[84].t:1.f);
    float linePower=particles*state.checks[72].t*(config?state.checks[84].t:1.f);
    float density=std::clamp(state.ranges[16]*.01f,0.f,1.f);
    if(rainPower>.01f){
        rain({4,2,172,536},int(17*density),913,.91f*rainPower);
        rain({180,3,695,534},int(31*density),137,.119f*rainPower);
    }
    if(linePower>.01f)links({181,1,697,538},int(48*state.ranges[16]*.01f),341,.87f*linePower);
    box(1,2,878,536,rgba(3,5,12,28*dark),12);
    line(180,2,180,538,rgba(218,227,245,91),1.25f);
    clipOut();
}
void Panel::header(Rect r,const char* name,Icon id) {
    box(r.x,r.y,r.w,r.h,rgba(27,30,45,82),9);
    float cx=r.x+r.w*.5f, y=r.y;
    clipIn({r.x+.5f,r.y+.5f,r.w-1,r.h-1});
    box(r.x,y,r.w,42,rgba(45,49,65,155),8,ImDrawFlags_RoundCornersTop);
    float prev=opacity;
    opacity*=state.checks[75].t;
    glow(cx,y+37,r.w*.72f,52,rgb(204,213,240),.18f);
    glow(cx,y+40,r.w*.56f,111,rgb(180,196,235),.32f);
    glow(cx,y+42,r.w*.46f,38,rgb(224,234,255),.16f);
    glow(cx,y+42,r.w*.49f,4,rgb(214,223,245),.25f);
    opacity=prev;
    mainTitle(r.x,y+23,r.w,name,id);
    clipOut();
}
void Panel::sidebar() {
    const char* labels[PageCount]={"Visuals ESP","Aimbot","Misc","Configs","Save Configs"};
    const Icon list[PageCount]={Icon::Eye,Icon::Target,Icon::Wand,Icon::Gear,Icon::Save};
    const float centers[PageCount]={101,154,207,260,313};
    clipIn({1,1,178,538});
    if(over({6,4,166,64}) && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        openPopup(Popup::Menu,0,{12,60,182,198});handled=true;
    }
    mark(18,18,39);
    
    const char* brand="Xyz Corp";
    float fs=32.5f, origin=75;
    float tw=measure(brand,res.bold,fs);
    if(tw>96)fs*=96/tw;
    float peak=std::fmod(effectNow*.49f+.92f,1.f)*194-42;
    for(int i=0;brand[i];i++) {
        char str[2]={brand[i],0};
        float w=measure(str,res.bold,fs);
        float lit=std::exp(-square((origin-73+w*.5f-peak)/35.f));
        float level=1.f-state.checks[74].t*(.46f-.58f*lit-.09f*std::sin(1.65f*effectNow-i*.42f));
        if(lit>.46f)glow(origin+w/2,36,w*1.8f,20,white,.083f*lit*state.checks[74].t);
        text(origin,39,str,res.bold,fs,alpha(white,clamp01(level)));origin+=w;
    }
    for(int i=0;i<PageCount;i++) {
        Rect r={9,centers[i]-22,162,44};
        if(button(r)) select(i);
        navHeat[i]=smooth(navHeat[i],over(r)?1.f:0.f,20);
        box(r.x,r.y,r.w,r.h,alpha(white,.052f*navHeat[i]),8);
    }
    navCenter=smooth(navCenter,centers[tab],21);
    box(9,navCenter-22,162,44,rgba(12,15,22,117),8);
    border(9,navCenter-22,162,44,rgba(246,248,255,242),8,1.85f);
    for(int i=0;i<PageCount;i++) {
        float t=clamp01(1-std::abs(navCenter-centers[i])*.025f);
        ImU32 iconC=blend(white,state.colors[42],t);
        if(t>0)glow(39,centers[i],25,23,state.colors[42],.38f*t*state.checks[73].t);
        icon(list[i],39,centers[i],25,iconC);
        text(61,centers[i]+.5f,labels[i],res.semibold,21.6f,white,0,102);
    }
    if(button({8,472,163,61},177))notice("Perfil da conta conectada ao Discord");
    box(8,472,163,61,alpha(white,.045f*heat[177]),9);
    portrait(15,473,50);
    text(74,490,profileName.c_str(),res.bold,22.1f,white,0,98);
    text(74,512,"Discord",res.medium,18.9f,rgba(255,255,255,190),0,98);

    clipOut();
}
void Panel::notice(std::string value) {message=std::move(value);messageT=1.9f;}
