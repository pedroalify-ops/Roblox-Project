# Compilação

Este projeto usa C++20, Dear ImGui v1.91.9b, Win32, Direct3D 11 e WinHTTP.
Compile com Zig 0.14.1 para Windows x64 usando build.bat da raiz.
O executável e os recursos incorporados funcionam sem instalar o compilador.

O código da interface fica em interface.cpp, pages.hpp, controls.hpp,
effects.hpp, preview.hpp e popups.hpp. O desenho compartilhado de ESP está
em esp.hpp. runtime.hpp converte os dados lidos por engine.hpp e movimenta
o mouse somente com o bind pressionado e o Roblox em primeiro plano.

discord.hpp implementa o handshake IPC e a leitura do avatar no CDN oficial.
overlay.hpp cuida da janela e do foco. desktop.cpp reúne os modos de execução.

Os argumentos --test, --snapshots, --snapshots-discord, --discord e --smoke
executam os testes documentados no README. O diretório de trabalho recebe
os relatórios e capturas. Os dois primeiros não conectam ao jogo.

As dependências de terceiros são o Dear ImGui, sob licença MIT em
vendor/imgui/LICENSE.txt, e Poppins, sob OFL em assets/OFL.txt.
