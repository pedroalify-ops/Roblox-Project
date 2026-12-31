#pragma once


void Panel::drawMarks(Rect r) {
    auto a=previewActor({r.x,r.y},{r.w,r.h},now);
    const char* names[]={"Cabeça","Torso","Peito","Pelve","Braço E","Braço D","Perna E","Perna D",
      "Ombro E","Cotovelo E","Mão E","Ombro D","Cotovelo D","Mão D","Coxa E","Joelho E","Pé E","Coxa D","Joelho D","Pé D"};
    hotMark=-1;
    const ImU32 green=rgb(133,255,43),red=rgb(245,63,51);
    for(int k=0;k<20;k++){
        if(k==1||k==4||k==5||k==6||k==7)continue;
        auto point=a.joints[k];
        if(button({point.x-8,point.y-8,16,16})){state.marks[k]=!state.marks[k];lastMark=k;markPulse=1;}
        bool selected=state.marks[k];
        auto col=selected?green:red;
        if(over({point.x-8,point.y-8,16,16}))hotMark=k;
        glow(point.x,point.y,14,14,col,selected?.75f:.25f);
        dot(point.x,point.y,5.9f,rgba(2,4,5,170));ring(point.x,point.y,4.8f,col,1.8f);
        if(selected)dot(point.x,point.y,2.5f,white);
        if(hotMark==k||selected){
            float align=point.x>r.x+r.w*.58f?1.f:0.f;
            float pos=point.x+(align?-9:9);
            text(pos,point.y-9,names[k],res.semibold,13.8f,col,align);
        }
    }
    for(auto edge:a.edges){
        int x=edge.first,y=edge.second;
        if(state.marks[x]&&state.marks[y])line(a.joints[x].x,a.joints[x].y,a.joints[y].x,a.joints[y].y,green,1.6f);
    }
}
void Panel::preview() {
    if(tab!=Visuals&&tab!=Aim&&sideVisible<.001f)return;
    float pos=Width+Gap,mid=pos+Side/2;
    if(button({Width+1,243,15,54},260))state.sideOpen=!state.sideOpen;
    box(Width+1,243,15,54,rgba(52,57,70,231),4);
    float dir=state.sideOpen?1:-1;
    d->AddTriangleFilled(p(Width+8-4*dir,263),p(Width+8+4*dir,270),p(Width+8-4*dir,277),ink(white));
    if(sideVisible<.001f)return;
    opacity=sideVisible;clipIn({pos-1,-8,Side+18,Height+26});
    box(pos,0,Side,Height,rgba(13,16,27,239),9);
    border(pos,0,Side,Height,rgba(200,208,230,93),9);
    clipIn({pos+1,1,Side-2,Height-2});
    glow(mid,280,247,400,rgb(60,78,126),.2f);
    rain({pos+3,43,Side-6,Height-47},18,221,.8f);
    links({pos+3,43,Side-6,Height-47},24,889,.53f);
    box(pos,0,Side,42,rgba(44,49,66,222),8,ImDrawFlags_RoundCornersTop);
    icon(tab==Aim?Icon::Pointer:Icon::Eye,pos+25,21,23,white);
    if(button({pos+Side-36,3,32,35},261))state.sideOpen=false;
    icon(Icon::Cross,pos+Side-19,21,16,white);
    text(mid,21,tab==Aim?"Selecionar Parte":"ESP Preview",res.bold,21,white,.5f);
    Rect body{pos+19,78,274,406};
    bool isAim=tab==Aim;
    d->AddImage(res.people,p(body.x,body.y),p(body.x+body.w,body.y+body.h),
        {isAim?.5f:.016f,.005f},{isAim?.98f:.497f,.986f},ink(white));
    if(!isAim){
        auto actor=previewActor(p(body.x,body.y),{body.w*s,body.h*s},now,previewMode==1);
        actor.name=profileName.empty()?"Preview":profileName;
        actor.local=state.choices[5]==2;actor.npc=state.choices[5]==1;
        if(state.choices[5]==3)actor.hp=0;
        if(state.choices[5]==4)actor.visible=false;
        int kind=state.choices[6];
        actor.category=kind==1?"Armas":kind==2?"Granadas":kind==3?"Corpo a Corpo":"Unarmed";
        actor.tool=kind==1?"Arma":kind==2?"Granada":kind==3?"Corpo a Corpo":"Desarmado";
        lastPreview=renderActor(d,res.medium,actor,state,now,s);
        if(!lastPreview.actors)text(mid,279,"Oculto pelo filtro ESP",res.medium,19,white,.5f,280);
        if(pill(263,"R15",{pos+13,503,139,27},previewMode==0))previewMode=0;
        if(pill(264,"R6",{pos+160,503,139,27},previewMode==1))previewMode=1;
    }else{
        drawMarks(body);
        text(mid,515,"Clique nos pontos do alvo",res.medium,18.5f,white,.5f,284);
    }
    clipOut();clipOut();opacity=1;
}
