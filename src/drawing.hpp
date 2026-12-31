#pragma once


ImVec2 Panel::p(float x,float y) const {
    return {offset.x+(Left+x+shift.x)*s,offset.y+(Top+y+shift.y)*s};
}
ImU32 Panel::ink(ImU32 c,float a) const { return alpha(c,opacity*a); }
void Panel::box(float x,float y,float w,float h,ImU32 c,float r,int flags) {
    if(w>0 && h>0) d->AddRectFilled(p(x,y),p(x+w,y+h),ink(c),r*s,flags);
}
void Panel::border(float x,float y,float w,float h,ImU32 c,float r,float weight) {
    d->AddRect(p(x,y),p(x+w,y+h),ink(c),r*s,0,weight*s);
}
void Panel::line(float x,float y,float a,float b,ImU32 c,float t) {
    d->AddLine(p(x,y),p(a,b),ink(c),t*s);
}
void Panel::dot(float x,float y,float r,ImU32 c) {
    if(r*s<.9f) d->AddRectFilled(p(x-r,y-r),p(x+r,y+r),ink(c));
    else d->AddCircleFilled(p(x,y),r*s,ink(c),r>12?40:16);
}
void Panel::ring(float x,float y,float r,ImU32 c,float t) {
    d->AddCircle(p(x,y),r*s,ink(c),r>12?40:24,t*s);
}
void Panel::gradient(float x,float y,float w,float h,ImU32 top,ImU32 bottom) {
    d->AddRectFilledMultiColor(p(x,y),p(x+w,y+h),ink(top),ink(top),ink(bottom),ink(bottom));
}
void Panel::glow(float x,float y,float rx,float ry,ImU32 c,float strength) {
    if(strength<.002f || rx<.1f || ry<.1f) return;
    d->AddImage(res.bloom,p(x-rx,y-ry),p(x+rx,y+ry),{0,0},{1,1},ink(c,strength));
}
void Panel::pillGlow(float x,float y,float w,float h,ImU32 c,float strength) {
    
    if(strength<=0) return;
    float edge=h*.53f+9, left=x+h*.46f, right=std::max(left,x+w-h*.46f);
    float mid=y+h*.5f, ry=edge*1.28f;
    d->AddImage(res.bloom,p(left-edge*1.35f,mid-ry),p(left,mid+ry),{0,0},{.5f,1},ink(c,strength*.74f));
    if(right>left) d->AddImage(res.bloom,p(left,mid-ry),p(right,mid+ry),{.5f,0},{.5f,1},ink(c,strength*.74f));
    d->AddImage(res.bloom,p(right,mid-ry),p(right+edge*1.35f,mid+ry),{.5f,0},{1,1},ink(c,strength*.74f));
    for(int n=6;n>=1;n--) box(x-n,y-n,w+n*2,h+n*2,alpha(c,(7-n)*.009f*strength),h*.43f+n);
}
void Panel::clipIn(Rect r) {
    clips.push_back(clip);
    float x=std::max(clip.x,r.x),y=std::max(clip.y,r.y);
    float right=std::min(clip.x+clip.w,r.x+r.w),bottom=std::min(clip.y+clip.h,r.y+r.h);
    clip={x,y,std::max(0.f,right-x),std::max(0.f,bottom-y)};
    d->PushClipRect(p(r.x,r.y),p(r.x+r.w,r.y+r.h),true);
}
void Panel::clipOut() {
    d->PopClipRect(); clip=clips.back(); clips.pop_back();
}
float Panel::measure(const char* str,ImFont* f,float size) const {
    return f->CalcTextSizeA(size,FLT_MAX,0.f,str).x;
}
void Panel::text(float x,float cy,const char* st,ImFont* f,float size,ImU32 c,float align,float maxWidth) {
    if(!st || !*st || (c>>24)==0 || cy+size<clip.y || cy-size>clip.y+clip.h) return;
    float width=measure(st,f,size);
    if(maxWidth>0 && width>maxWidth) { size*=maxWidth/width; width=maxWidth; }
    ImVec2 start=p(x-width*align,cy-size*.52f);
    start.x=std::round(start.x); start.y=std::round(start.y);
    d->AddText(f,size*s,start,ink(c),st);
}
void Panel::mainTitle(float x,float cy,float w,const char* name,Icon id,float size) {
    float len=measure(name,res.bold,size);
    float side=size*.9f, start=x+(w-len-side-10)*.5f;
    icon(id,start+side*.5f,cy,side,white);
    text(start+side+10,cy,name,res.bold,size,white);
}
bool Panel::over(Rect r) const {
    if(!insidePopup && popup!=Popup::None) return false;
    return r.has(mx-shift.x,my-shift.y) && clip.has(mx-shift.x,my-shift.y);
}
bool Panel::button(Rect r,int idx) {
    bool hot=over(r);
    if(idx>=0 && idx<int(heat.size())) heat[idx]=smooth(heat[idx],hot?1:0,20);
    if(!hot) return false;
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    if(!handled && mousePress && active<0) { handled=true; return true; }
    return false;
}
float Panel::smooth(float prev,float aim,float rate) const {
    if(!state.checks[76].enabled)return aim;
    float a=prev+(aim-prev)*(1-std::exp(-delta*rate));
    return std::abs(a-aim)<.0005f?aim:a;
}
void Panel::portrait(float x,float y,float size) {
    if(!res.portrait){dot(x+size*.5f,y+size*.5f,size*.5f,rgba(73,82,114,230)); icon(Icon::People,x+size*.5f,y+size*.5f,size*.6f,white);return;}
    d->AddImageRounded(res.portrait,p(x,y),p(x+size,y+size),{.025f,.025f},{.975f,.975f},ink(white),size*s*.5f);
    ring(x+size*.5f,y+size*.5f,size*.5f,rgba(255,255,255,48),1);
}
void Panel::mark(float x,float y,float size) {
    
    auto at=[&](float a,float b){return p(x+a*size/44,y+b*size/44);};
    auto bez=[&](float a,float b,float e,float f,float g,float h){
        d->PathBezierCubicCurveTo(at(a,b),at(e,f),at(g,h),10);
    };
    auto base=[&](ImU32 c){d->PathFillConcave(ink(c));};
    d->PathLineTo(at(43,27)); bez(40,49,3,45,6,21); d->PathLineTo(at(17,21));
    bez(14,32,29,36,33,27); base(white);
    
    d->PathLineTo(at(6,1)); bez(5.3f,5,7,8.8f,11,8.8f);
    d->PathLineTo(at(30,8.8f)); bez(34,8.8f,37,5.6f,36,1);
    bez(41,4,41,10.5f,39,14); bez(42,17,43.5f,19,44,23.2f);
    d->PathLineTo(at(33,23.2f)); bez(31,20,28,18.4f,24,18.4f);
    d->PathLineTo(at(8,18.4f)); bez(1,18.4f,-2,8.6f,5.6f,1.2f);base(white);
    auto stripe=[&](float a,float b,ImU32 c1,ImU32 c2){
        d->AddRectFilledMultiColor(at(a,8.75f),at(b,10.2f),ink(c1,.95f),ink(c2,.95f),ink(c2,.55f),ink(c1,.55f));
    };
    stripe(7,15,rgb(255,68,0),rgb(255,221,0));
    stripe(15,24,rgb(255,221,0),rgb(0,235,196));
    stripe(24,31,rgb(0,235,196),rgb(90,137,255));
}


void Panel::icon(Icon id,float cx,float cy,float size,ImU32 c) {
    float u=size/24.f, x=cx-12*u, y=cy-12*u;
    auto pt=[&](float a,float b){return p(x+u*a,y+u*b);};
    auto l=[&](float a,float b,float e,float f,float w=1.8f){
        d->AddLine(pt(a,b),pt(e,f),ink(c),std::max(.85f,w*u*s));
    };
    auto rect=[&](float a,float b,float w,float h,float r){box(x+u*a,y+u*b,w*u,h*u,c,r*u);};
    auto circ=[&](float a,float b,float r){dot(x+u*a,y+u*b,r*u,c);};
    auto cir=[&](float a,float b,float r,float w=1.7f){ring(x+u*a,y+u*b,r*u,c,w*u);};
    auto tri=[&](float a,float b,float e,float f,float g,float h){d->AddTriangleFilled(pt(a,b),pt(e,f),pt(g,h),ink(c));};
    auto bz=[&](float a,float b,float e,float f,float g,float h,float j,float k,float t=1.7f){
        d->AddBezierCubic(pt(a,b),pt(e,f),pt(g,h),pt(j,k),ink(c),std::max(.85f,t*u*s),12);
    };
    auto horns=[&](){tri(4.4,8,4,1,8.3,6.6);tri(19.6,8,20,1,15.7,6.6);};
    auto tail=[&](){bz(15,17,25,23,12,22,8,20,1.5f);tri(8.7f,17.7f,5,20,9,22.7f);};
    switch(id) {
    case Icon::Eye:
        horns(); bz(1,11,7,3.6,17,3.6,23,11,2);bz(1,10.4,7,18.6,17,18.6,23,10.4,2);
        cir(12,10,4.2,1.8); circ(12.3f,9.7f,1.5);tail();break;
    case Icon::Target:
        horns();cir(12,11,8.2);cir(12,11,5.2,1.35);circ(12,11,2.4);
        l(.9,11,5,11);l(19,11,23,11);l(12,1,12,4.8);l(12,17.2,12,21);tri(9,19,15,19,12,23.5f);break;
    case Icon::Car:
        horns();l(6,6,17,6,2.2);l(6,5,3,11,2.3);l(17,5,20,11,2.3);
        rect(2,10,18.6,8,2.5);rect(3,16,3.3,4.8,1.2);rect(16.5,16,3.2,4.8,1.2);
        l(.4,9,4,10,2);l(19,10,22,9,2);
        box(x+u*4,y+u*12.7f,u*3.6f,u*1.7f,rgba(15,16,22,210),u*.7f);
        box(x+u*15,y+u*12.7f,u*3.6f,u*1.7f,rgba(15,16,22,210),u*.7f);
        bz(19,16,24,16,24,11.6,21,11,1.4);break;
    case Icon::Wand:
        l(4,19,16.2,6.8,4.8);l(3.2,17.8,5.2,20,2);
        for(auto a:{ImVec2(5,6),ImVec2(17,17),ImVec2(19,4)}) {
            tri(a.x-3,a.y,a.x,a.y-1.15f,a.x+3,a.y);
            tri(a.x-3,a.y,a.x,a.y+1.15f,a.x+3,a.y);
            tri(a.x,a.y-3.3f,a.x-1.2f,a.y,a.x+1.2f,a.y);
            tri(a.x,a.y+3.3f,a.x-1.2f,a.y,a.x+1.2f,a.y);
        } bz(8,18,13,13,16,21,10,21,1.25);break;
    case Icon::People:
        horns();circ(12,7.5,5);bz(4,18,4,11,20,11,20,18,3.6);rect(4,15,16,4,1.9);tail();break;
    case Icon::Save:
        horns();circ(12,10.5f,5.1f);circ(6.4f,13,4.1f);circ(17.5f,13,4.2f);rect(5,11.5,14,5.5,2.2);
        l(12,16,12,21,2.3);tri(8,19,12,23,16,19);break;
    case Icon::Gear:
        for(int i=0;i<8;i++) {
            float a=2*pi*i/8,dx=std::cos(a),dy=std::sin(a);
            l(12+dx*6.4f,12+dy*6.4f,12+dx*10.5f,12+dy*10.5f,4.2f);
        }
        cir(12,12,5.9,4.4);break;
    case Icon::Brush:
        bz(5,14,1,12,3,5,11,5,5);rect(4,7,13,10,4);circ(11,16,5);
        l(11.3,13.2,21,2,3.4);tri(9,12,13,15,7,17);
        for(auto q:{ImVec2(6.5,10),ImVec2(9.5,7),ImVec2(13,7.5)})dot(x+q.x*u,y+q.y*u,1.05f*u,rgba(30,32,40,210));
        break;
    case Icon::Pointer: cir(12,12,8.6,2);cir(12,12,4.7,2.2);l(12,0,12,9.3,2);l(12,14.7,12,24,2);l(0,12,9.3,12,2);l(14.7,12,24,12,2);break;
    case Icon::Reset: bz(4,11,5,-1,22,2,20,13,2.5);bz(20,12,20,23,6,23,4.5,15,2.5);tri(1,5.5f,10,10,2,12);break;
    case Icon::Alert: l(12,2,2,20,2.4);l(12,2,22,20,2.4);l(1,20,23,20,2.3);l(12,8,12,14,2);circ(12,16.5f,1.25f);break;
    case Icon::Globe: cir(12,12,9.6);l(3,12,21,12);bz(12,2,5,6,5,18,12,22);bz(12,2,19,6,19,18,12,22);break;
    case Icon::Switch: l(3,8,19,8);tri(16,4,22,8,16,12);l(21,16,5,16);tri(8,12,2,16,8,20);break;
    case Icon::Bin: rect(5,7,14,14,2);rect(3,4,18,2,1);rect(9,2,6,2,1);break;
    case Icon::Pen: l(4,19,19,4,4);tri(2,22,3,17,7,21);break;
    case Icon::Folder: rect(2,7,20,13,2);rect(2,4,8.5f,6,2);break;
    case Icon::Cross: l(5,5,19,19,2.6);l(19,5,5,19,2.6);break;
    case Icon::Check: l(4,12,9,17,3);l(8,17,20,5.5,3);break;
    case Icon::Lock: cir(12,9,5.4,2.3);rect(4,10,16,11,2);break;
    }
}
