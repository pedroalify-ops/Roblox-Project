#pragma once
float Panel::beginList(int index,Rect r,float full,float fraction) {
    Scroll& sc=scrolls[index];
    float limit=std::max(0.f,full-r.h);
    float grip=r.h*std::clamp(fraction>0?fraction:r.h/full,.12f,1.f);
    float travel=r.h-grip;
    if(over(r) && limit>0 && !handled) {
        sc.target-=ImGui::GetIO().MouseWheel*68;
        if(ImGui::IsKeyPressed(ImGuiKey_Home))sc.target=0;
        if(ImGui::IsKeyPressed(ImGuiKey_End))sc.target=limit;
        if(ImGui::IsKeyPressed(ImGuiKey_PageDown))sc.target+=r.h*.84f;
        if(ImGui::IsKeyPressed(ImGuiKey_PageUp))sc.target-=r.h*.84f;
    }
    Rect rail{r.x+r.w-12,r.y,12,r.h};
    bool hover=over(rail) && limit>0;
    if(hover && mousePress && !handled && active<0) {
        handled=true; active=2000+index;
        float offset=my-shift.y-r.y-sc.value/limit*travel;
        sc.start=offset>=0 && offset<grip?offset:grip*.5f;
    }
    bool dragging=active==2000+index;
    if(dragging && travel>0) {
        sc.target=sc.value=std::clamp((my-shift.y-r.y-sc.start)/travel,0.f,1.f)*limit;
    }
    sc.target=std::clamp(sc.target,0.f,limit);
    sc.value=std::clamp(smooth(sc.value,sc.target,19),0.f,limit);
    if(limit>0) {
        float pos=r.y+travel*sc.value/limit;
        float bar=hover||dragging?5.f:3.f;
        if(hover||dragging) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
        box(r.x+r.w-4-bar*.5f,r.y,bar,r.h,rgba(102,110,140,31),2);
        box(r.x+r.w-4-bar*.5f,pos,bar,grip,hover||dragging?white:rgba(232,238,247,211),2);
    }
    clipIn({r.x,r.y,r.w-11,r.h});
    return r.y-sc.value;
}
void Panel::endList() { clipOut(); }
bool Panel::check(int id,const char* label,float x,float y,float w,bool toggle,bool gold,bool disabled) {
    if(y<clip.y-25||y>clip.y+clip.h+25)return false;
    Option& opt=state.checks[id];
    Rect r{x-5,y-13,w+10,26};
    bool click=!disabled && button(r,id);
    if(click) opt.enabled=!opt.enabled;
    float hot=disabled?0:heat[id], t=opt.t;
    ImU32 main=gold?rgb(255,213,60):accent;
    ImU32 col=gold?rgb(255,218,70):blend(secondary,white,.24f*hot+t*.87f);
    if(disabled) col=alpha(col,.39f);
    if(hot>0)box(x-6,y-13,w+12,26,alpha(white,.047f*hot),5.f);
    if(gold)glow(x+40,y,74,17,main,.11f);
    const bool emphasis=gold||opt.enabled;
    text(x,y+.25f,label,emphasis?res.semibold:res.regular,21.1f,col,0,w-(toggle?53:34));
    float ux=x+w;
    if(toggle) {
        float a=disabled?.38f:1.f;
        float ww=43,hh=20;
        pillGlow(ux-ww,y-hh/2,ww,hh,main,t*.84f*a);
        box(ux-ww,y-hh/2,ww,hh,alpha(blend(rgba(48,51,64,172),main,t),a),hh/2);
        if(t>.005f) {
            box(ux-ww+1.3f,y-hh*.5f+1.1f,ww-2.6f,hh-2.2f,alpha(white,.18f*t*a),hh/2);
            border(ux-ww,y-hh*.5f,ww,hh,alpha(white,.27f*t),hh*.5f,1);
        }
        float xx=ux-ww+10+23*t;
        dot(xx,y+.7f,8.4f,rgba(0,0,0,60*a));
        dot(xx,y,8.2f+.58f*hot,alpha(blend(rgb(103,108,127),white,t+.28f*hot),a));
        glow(xx,y,15,15,white,t*.32f*a);
    } else {
        float side=23,ax=ux-side;
        if(t>.005f)pillGlow(ax,y-side*.5f,side,side,main,t*(disabled?.25f:1.13f));
        ImU32 off=rgba(45,49,64,171);
        box(ax,y-side/2,side,side,alpha(blend(off,main,t),disabled?.46f:1.f),6.5f);
        if(hot>.01f||t>.02f)border(ax,y-side/2,side,side,alpha(white,.32f*t+.48f*hot),6.5f);
        if(t>.01f) icon(Icon::Check,ux-side/2,y,18*std::sqrt(t),alpha(white,t));
    }
    return click;
}
void Panel::color(int id,const char* label,float x,float y,float w,bool enabled) {
    if(y<clip.y-24 || y>clip.y+clip.h+24)return;
    float right=x+w;
    const bool supportsRgb=id<32;
    if(supportsRgb&&button({right-75,y-11,42,22},280+id))state.rgb[id]=!state.rgb[id];
    bool click=supportsRgb?
        (button({x-5,y-13,w-79,26},129+id)||button({right-27,y-13,37,26})):
        button({x-5,y-13,w+10,26},129+id);
    float hot=heat[129+id];
    if(hot>0)box(x-6,y-13,w+12,26,alpha(white,.047f*hot),5);
    text(x,y,label,enabled?res.semibold:res.regular,20.3f,enabled?white:blend(secondary,white,hot*.4f),0,w-(supportsRgb?84:34));
    auto col=effectColor(state,id,now);
    if(supportsRgb){
        auto tone=state.rgb[id]?effectColor(state,id,now):secondary;
        box(right-75,y-10,42,20,alpha(tone,state.rgb[id]?.22f:.06f),5);
        border(right-75,y-10,42,20,alpha(tone,state.rgb[id]?.75f:.25f),5);
        text(right-54,y,"RGB",res.semibold,14.5f,state.rgb[id]?white:secondary,.5f);
    }
    float shine=enabled?1.f:.34f+.46f*hot;
    float mid=right-11;
    glow(mid,y,27,25,col,shine*.87f);
    box(mid-11,y-11,22,22,alpha(col,shine),6);
    border(mid-11,y-11,22,22,alpha(white,.34f*shine),6);
    icon(Icon::Brush,mid,y,16,alpha(white,shine*.94f));
    if(click) {
        auto color=ImGui::ColorConvertU32ToFloat4(col);
        ImGui::ColorConvertRGBtoHSV(color.x,color.y,color.z,hue,sat,val);
        openPopup(Popup::Color,id,{right-230+shift.x,y+17+shift.y,230,198});
    }
}
bool Panel::pill(int id,const char* st,Rect r,bool lit,Icon ico,bool withIcon) {
    bool hit=button(r,id);
    float hot=heat[id];
    if(lit)pillGlow(r.x,r.y,r.w,r.h,accent,.86f+.21f*hot);
    float radius=std::min(13.f,r.h/2);
    box(r.x,r.y,r.w,r.h,lit?blend(accent,white,.08f+hot*.12f):blend(rgba(47,50,64,190),rgb(88,91,108),hot*.45f),radius);
    border(r.x,r.y,r.w,r.h,alpha(white,lit?.2f:.09f+hot*.22f),radius);
    float mid=r.x+r.w*.5f;
    if(withIcon) {
        float iw=std::min(21.f,r.h*.68f);
        float len=std::min(r.w-36,measure(st,res.semibold,20.6f));
        icon(ico,mid-len*.5f-3,r.y+r.h/2,iw,white);
        mid+=iw/2+3;
    }
    text(mid,r.y+r.h*.5f,st,res.semibold,20.6f,white,.5f,r.w-(withIcon?36:12));
    return hit;
}
void Panel::combo(int id,const char* label,float x,float y,float w,float width,std::initializer_list<const char*> items) {
    if(y<clip.y-18 || y>clip.y+clip.h+18) return;
    text(x,y,label,res.semibold,21.f,white,0,w-width-8);
    float a=x+w-width,hh=26;
    bool click=button({a,y-hh*.5f,width,hh},180+id);
    int selected=std::clamp(state.choices[id],0,int(items.size())-1);
    float hot=heat[180+id];
    pillGlow(a,y-hh*.5f,width,hh,accent,.84f+hot*.25f);
    box(a,y-hh*.5f,width,hh,blend(accent,white,.12f+hot*.15f),hh*.48f);
    border(a,y-hh*.5f,width,hh,rgba(255,255,255,56),hh*.48f);
    text(a+width*.5f-5,y,*(items.begin()+selected),res.medium,20.7f,white,.5f,width-35);
    float bx=a+width-16;
    d->AddTriangleFilled(p(bx-4,y-2),p(bx+4,y-2),p(bx,y+3),ink(white));
    if(click) {
        popItems.assign(items.begin(),items.end());
        float pw=std::max(width,184.f);
        openPopup(Popup::Options,id,{x+w-pw+shift.x,y+17+shift.y,pw,12+float(popItems.size())*30});
    }
}
void Panel::bind(int id,const char* label,float x,float y,float w,bool enabled,bool filled) {
    if(y<clip.y-20||y>clip.y+clip.h+20)return;
    float a=enabled?1:.61f;
    text(x,y,label,res.medium,21,alpha(white,a),0,w-144);
    auto& name=state.keys[id];
    float left=x+w-136;
    bool click=button({left,y-13,114,26},217+id);
    if(filled||heat[217+id]>0) box(left,y-12.5f,114,25,rgba(95,97,105,filled?100:80*heat[217+id]),6);
    text(left+57,y,name.empty()?"[Bind N/D]":name.c_str(),res.medium,20.8f,alpha(name.empty()?rgb(246,81,87):rgb(149,255,72),a),.5f,106);
    if(button({x+w-20,y-12.5f,22,25},230+id)) name.clear();
    icon(Icon::Cross,x+w-7,y,13.8f+2*heat[230+id],alpha(rgb(251,111,122),a));
    if(click)openPopup(Popup::Binding,id,{left-58+shift.x,y+17+shift.y,201,79});
}
void Panel::slider(int id,const char* st,float x,float y,float w,float lo,float hi,const char* unit,bool enabled) {
    if(y<clip.y-30||y>clip.y+clip.h+20)return;
    float& n=state.ranges[id]; float a=enabled?1:.62f;
    float rail=x+24, rw=w-48;
    Rect minus{x-3,y-3,23,23},plus{x+w-20,y-3,23,23},track{rail-4,y-5,rw+8,24};
    if(button(minus))n=std::max(lo,n-1);
    if(button(plus))n=std::min(hi,n+1);
    if(button(track))active=3000+id;
    if(active==3000+id) {
        n=std::round(lo+clamp01((mx-shift.x-rail)/rw)*(hi-lo));
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
    }
    for(int i=0;i<2;i++){
        float px=i?x+w-8:x+8;
        ImU32 c=alpha(over(i?plus:minus)?accent:white,.84f*a);
        ring(px,y+8,6.5f,c,1.35f);line(px-3,y+8,px+3,y+8,c,1.3f);
        if(i)line(px,y+5,px,y+11,c,1.3f);
    }
    float fraction=clamp01((n-lo)/(hi-lo));
    char buf[40];std::snprintf(buf,sizeof(buf),"%d %s",int(n+.5f),unit);
    text(rail,y-4,st,res.medium,20.5f,alpha(white,a),0,rw-60);
    text(rail+rw,y-4,buf,res.semibold,20.4f,alpha(accentLight,a),1);
    box(rail,y+10,rw,5,alpha(rgb(67,66,78),a),3);
    pillGlow(rail,y+10,rw*fraction,5,accent,.59f*a);
    box(rail,y+10,rw*fraction,5,alpha(accent,a),3);
    dot(rail+rw*fraction,y+12.5f,(active==3000+id||over(track))?6:5,alpha(white,a));
}
