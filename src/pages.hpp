#pragma once


void Panel::visuals() {
    constexpr float a=211, b=549, w=287;
    header({192,3,337,534},"Esp Configs",Icon::Eye);
    header({535,3,338,534},"Customize",Icon::Brush);
    float y=beginList(0,{192,45,337,488},1220,.43f)+28;
    constexpr const char* labels[]={
        "ESP Ativado","ESP Próprio","NPCs ESP","Mostrar Mortos","Visibilidade por Caixas",
        "Mostrar Apenas Visíveis (Legit)","Ocultar Texto em Visíveis"
    };
    for(int k=0;k<7;k++)check(k,labels[k],a,y+32*k,w,false,k==0);
    const char* modes[]={"Esqueleto","Linha do Olhar","Círculo na Cabeça","Bambolê Animado 3D",
        "Chapéu Chinês 3D","Rastro Tron","Barra de Vida","Barra de Armadura","Nome / ID",
        "Distância","Caixa 2D","Caixa 3D","Caixa Preenchida","Caixa de Canto",
        "Equipado","Armas","Granadas","Corpo a Corpo","Desarmado"};
    for(int i=0;i<19;i++)check(7+i,modes[i],a,y+236+28.f*i,w,true);
    check(29,"Pontos Skeleton",a,y+781,w,true);
    slider(4,"Distância Máxima",a,y+826,w,1,3000,"m");
    slider(5,"Espessura",a,y+878,w,.5f,6,"px");
    color(20,"Cor do Nome",a,y+929,w,state.checks[15].enabled);
    color(21,"Cor da Distância",a,y+963,w,state.checks[16].enabled);
    check(26,"Mostrar na prévia",a,y+1005,w,true);
    combo(5,"Amostra",a,y+1049,w,160,{"Jogador","NPC","Próprio","Eliminado","Oculto"});
    combo(6,"Equipado",a,y+1092,w,160,{"Desarmado","Armas","Granadas","Corpo a Corpo"});
    endList();

    y=beginList(1,{535,45,338,488},1230,.40f)+24;
    const char* names[]={
        "Cor Visibilidade por Caixas","Cor dos Mortos","Cor do Esqueleto","Cor Pontos (Skeleton)",
        "Cor Linha do Olhar","Cor do Círculo na Cabeça","Cor do Bambolê 3D",
        "Cor Equipado - Armas","Cor Equipado - Granadas","Cor Equipado - Corpo a Corpo","Cor Equipado - Unarmed",
        "Cor da Caixa 2D","Cor da Caixa 3D","Cor da Caixa Preenchida","Cor da Caixa de Canto",
        "Cor do Chapéu 3D","Cor do Rastro","Cor da Vida","Cor da Armadura","Cor das Linhas"
    };
    int pairs[]={4,3,7,7,8,9,10,22,23,24,25,17,18,19,20,11,12,13,14,9};
    for(int k=0;k<20;k++) {
        if(k==2||k==7||k==11||k==15) y+=13;
        color(k,names[k],b,y,w,state.checks[pairs[k]].enabled);
        y+=28.5f;
    }
    slider(6,"Opacidade",b,y+15,w,0,100,"%");
    slider(7,"Tamanho dos Pontos",b,y+62,w,1,12,"px");
    slider(8,"Tamanho do Nome",b,y+109,w,10,28,"px");
    slider(17,"Velocidade RGB",b,y+159,w,1,200,"%");
    slider(18,"Duração do Rastro",b,y+209,w,100,8000,"ms");
    slider(19,"Espessura do Rastro",b,y+259,w,25,300,"%");
    slider(20,"Preenchimento do Chapéu",b,y+309,w,0,80,"%");
    check(27,"Contorno",b,y+361,w,true);
    check(28,"Sombra do Texto",b,y+395,w,true);
    if(pill(253,"Restaurar Cores",{b,y+433,w,30},true,Icon::Reset,true)){
        Panel defaults(res);
        std::copy_n(defaults.state.colors.begin(),22,state.colors.begin());
        notice("Cores restauradas");
    }
    endList();
}
void Panel::aim() {
    header({192,3,681,208},"Configs Gerais",Icon::Gear);
    float y=beginList(2,{192,45,681,165},247,.65f)+30;
    combo(0,"Selecionar parte do alvo",215,y,638,145,{"Cabeça","Tronco","Mais Próximo"});
    check(30,"Alvo +Próximo da Mira",215,y+38,638,true);
    check(31,"Travar Alvo",215,y+66,638,true);
    check(33,"Incluir NPCs",215,y+94,638,true);
    check(54,"Ignorar Companheiros",215,y+122,638,true);
    check(32,"Visibilidade por Caixas",215,y+150,638,true);
    endList();
    header({192,216,337,321},"Aimbot",Icon::Target);
    y=beginList(3,{192,258,338,275},507,.5f)+27;
    check(35,"Ativar",210,y,296,false,true);
    check(36,"Exibir Fov",210,y+38,296,true);
    check(37,"Fov RGB",210,y+66,296,true);
    color(26,"Cor do Fov",210,y+96,296,true);
    bind(0,"Aimbot Bind",210,y+147,296,true);
    slider(0,"Tamanho do Fov",210,y+191,296,10,600,"px");
    slider(1,"Distância",210,y+229,296,1,1500,"m");
    slider(9,"Suavidade",210,y+278,296,1,30,"");
    check(55,"Predição",210,y+330,296,true);
    slider(10,"Antecipação",210,y+375,296,0,250,"ms");
    endList();
    header({535,216,338,321},"Prévia do Alvo",Icon::Pointer);
    y=beginList(4,{535,258,338,275},445,.62f)+28;
    check(56,"Exibir Linha do Alvo",553,y,292,true);
    check(57,"Exibir Parte Selecionada",553,y+35,292,true);
    text(553,y+89,"Mantenha o bind pressionado",res.medium,20,white,0,288);
    text(553,y+119,"para acompanhar o alvo.",res.regular,20,secondary,0,288);
    text(553,y+161,"Insert abre / fecha o painel.",res.regular,19,secondary,0,288);
    text(553,y+190,"End encerra o programa.",res.regular,19,secondary,0,288);
    if(pill(252,"Restaurar ajustes",{553,y+242,292,29},true,Icon::Reset,true)){resetState();notice("Ajustes restaurados");}
    endList();
}


void Panel::misc() {
    header({192,3,337,534},"Misc",Icon::Wand);
    header({535,3,338,534},"Personalizar",Icon::Brush);
    const char* names[]={"Mostrar informações","Chuva de números","Linhas animadas","Brilho dos ícones",
                          "Reflexo no nome","Brilho dos títulos","Transições","Animação de cores"};
    if(check(70,names[0],207,77,292,true))state.stats=state.checks[70].enabled;
    for(int k=1;k<7;k++)check(70+k,names[k],207,77+37*k,292,true);
    check(87,names[7],207,77+37*7,292,true);
    slider(15,"Velocidade",207,397,292,10,200,"%");
    slider(16,"Partículas",207,451,292,0,100,"%");
    if(pill(243,"Restaurar efeitos",{207,490,292,28},true,Icon::Reset,true)){
        for(int i=71;i<=76;i++)state.checks[i].set(true);
        state.checks[87].set(true);state.ranges[15]=100;state.ranges[16]=100;
        paused=false;
    }
    color(40,"Cor do Botão Primário",549,77,292);
    color(41,"Cor do Botão Secundário",549,115,292);
    color(42,"Cor dos Ícones",549,153,292);
    mainTitle(535,237,338,"Prévia",Icon::Eye);
    box(554,274,284,176,rgba(10,12,20,210),8);
    float density=std::clamp(state.ranges[16]*.01f,0.f,1.f);
    rain({558,278,276,168},int(13*density),53,.7f*state.checks[71].t);
    links({558,278,276,168},int(24*density),922,.82f*state.checks[72].t);
    glow(696,362,96,83,accent,.32f);
    mark(662,328,67);
    if(pill(242,"Pausar / Retomar",{549,490,292,28},true))paused=!paused;
}

void Panel::settings() {
    box(202,8,668,128,rgba(39,42,50,160),10);
    portrait(222,24,100);
    text(344,63,profileName.c_str(),res.bold,29,white,0,331);
    text(344,93,"Discord",res.medium,20,secondary);
    if(pill(244,"Restaurar",{710,34,144,34},true,Icon::Reset,true)){resetState();notice("Ajustes restaurados");}
    if(pill(245,"Save Configs",{710,79,144,34},true,Icon::Save,true))select(SaveConfigs);
    box(202,143,326,390,rgba(34,37,44,157),9);
    box(534,143,336,390,rgba(34,37,44,157),9);
    float y=beginList(5,{202,147,326,382},549,.68f)+25;
    const char* names[]={"Película Escura","Fundo Preto","Chuva Binária","Linhas de Fundo","Brilho dos Ícones","Reflexo no Nome","Brilho dos Títulos","Transições","Cor Animada","Efeitos nas Configs"};
    const int ids[]={81,82,71,72,73,74,75,76,87,84};
    for(int k=0;k<10;k++)check(ids[k],names[k],215,y+k*32,282,true);
    slider(15,"Velocidade",215,y+348,282,10,200,"%");
    color(40,"Cor do Botão Primário",215,y+403,282,true);
    color(41,"Cor do Botão Secundário",215,y+441,282,true);
    color(42,"Cor dos Ícones",215,y+479,282,true);
    endList();
    y=beginList(6,{534,147,336,382},398,.93f);
    mainTitle(534,y+31,336,"Configurações",Icon::Gear,26);
    bind(2,"Abrir Menu Bind",551,y+84,282,true,true);
    text(551,y+134,"End encerra o programa",res.regular,19,secondary,0,283);
    check(27,"Contorno do ESP",551,y+185,282,true);
    check(28,"Sombra do Texto",551,y+219,282,true);
    slider(6,"Opacidade do ESP",551,y+266,282,5,100,"%");
    if(pill(246,"Salvar padrão",{551,y+314,282,29},true,Icon::Save,true))
        savePreset("default");
    if(pill(247,"Carregar padrão",{551,y+352,282,29},false,Icon::Folder,true))
        loadPreset("default");
    endList();
}
void Panel::savedConfigs(){
    header({192,3,337,534},"Save Configs",Icon::Save);
    header({535,3,338,534},"Perfis Salvos",Icon::Folder);
    text(210,84,"Nome da configuração",res.semibold,21,white);
    box(210,111,294,38,rgba(48,51,65,197),7);
    text(224,130,"Criar um perfil...",res.regular,20,secondary);
    icon(Icon::Pen,484,130,16,secondary);
    if(button({210,111,294,38},248)||pill(249,"Salvar Perfil",{210,170,294,30},true,Icon::Save,true)){
        input.clear();openPopup(Popup::Name,1,{205,107,303,107});
    }
    text(210,248,"Clique no nome para carregar.",res.regular,18.5f,secondary,0,294);
    text(210,279,"A lixeira remove o perfil salvo.",res.regular,18.5f,secondary,0,294);
    auto names=presetNames();
    float y=beginList(7,{535,49,338,481},float(names.size())*49+18)+28;
    if(names.empty()){
        icon(Icon::Folder,697,244,40,secondary);
        text(697,291,"Nenhum perfil salvo",res.medium,21,secondary,.5f);
    }
    for(auto& name:names){
        box(549,y-19,294,39,rgba(48,51,68,153),6);
        text(560,y,name.c_str(),res.medium,21,white,0,212);
        if(button({552,y-17,239,35}))loadPreset(name);
        bool remove=button({802,y-17,36,35});
        icon(Icon::Bin,820,y,16,rgb(253,104,124));
        if(remove){deletePreset(name);break;}y+=49;
    }endList();
}
