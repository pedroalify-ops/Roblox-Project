# Xyz Roblox

Interface Dear ImGui com cinco abas. Visuals ESP, Aimbot, Misc, Configs e Save Configs.

Abra run.bat ou bin/XyzRoblox.exe. Insert mostra e oculta o painel. End encerra.
O painel pode ser arrastado pelo cabeçalho. O bind de abrir o menu pode ser
alterado em Configs. Os ajustes atuais são restaurados ao abrir e salvos ao sair.

Save Configs cria, carrega e remove perfis JSON em bin/configs.
As opções de movimento, servidor, tiro automático, fullbright e HUD antigo
foram removidas da versão ativa. A versão anterior fica em archive.

## Misc

A aba Misc mantém o layout original da referência XYZ. Controla informações
de FPS e tempo de frame da interface, chuva de números, linhas animadas,
brilho dos ícones e títulos, reflexo no nome, transições e animação de cores.
Velocidade altera o relógio dos efeitos e Partículas altera a quantidade de
números e pontos na interface e na prévia. Pausar / Retomar congela os efeitos.
Restaurar efeitos repõe os switches, velocidade e quantidade de partículas.
As três cores em Personalizar são compartilhadas com Configs e salvas nos perfis.

## ESP e prévia

O personagem da prévia e a camada do jogo usam o mesmo renderizador.
A prévia oferece amostras R15 e R6 e amostras de jogador, NPC, próprio,
eliminado, oculto e categorias de equipamento no final da primeira coluna.

Estão implementados esqueleto, pontos, linha do olhar, círculo da cabeça,
anel 3D, chapéu 3D, rastro, barras, nome, distância, caixa 2D, caixa 3D,
preenchimento, cantos e rótulos de equipamento. Cada efeito tem cor própria.

Cada linha de cor do ESP tem um botão RGB independente. O chapéu e o rastro
usam gradiente animado ao ativá-lo. Em Customize, role para ajustar velocidade
do RGB, duração e espessura do rastro e preenchimento do chapéu.
O rastro registra movimento e desaparece pelo tempo configurado quando o jogador para.
Contorno e sombra começam desligados e podem ser ativados nessa mesma coluna.

O mouse passa ao jogo fora do painel e durante o movimento de câmera com o botão
direito, exceto sobre o logo, que mantém seu menu de contexto. Cliques nos controles
comuns não ativam a janela. Somente editar o nome de um perfil ou um atalho requer
foco de teclado. Ocultar o painel também solta a captura de mouse.

As barras de armadura no jogo dependem de valores Armor, Armour ou Shield
expostos como NumberValue ou IntValue pelo jogo. Sem esse dado, a barra
não aparece. A prévia tem um valor de amostra para demonstrar o desenho.

A categoria de equipamento usa o nome do Tool. Jogos com nomes próprios
podem exigir adaptação da classificação em src/runtime.hpp.

A visibilidade é uma aproximação por caixas dos objetos carregados.
Ela não reproduz o raycast do motor para terreno ou recortes de meshes.
Use os filtros de visibilidade com essa diferença em mente.

## Discord

O Application ID público está definido como 1585200032817090592.
O programa se conecta ao IPC oficial do cliente Discord, lê o usuário do evento
READY e baixa o avatar pelo CDN do Discord. O nome de exibição tem prioridade
sobre o username. O perfil é consultado novamente durante a execução.

O Discord precisa estar aberto. O aplicativo não lê tokens de sessão.
Enquanto não há perfil conectado, a interface mostra um avatar neutro.

Referências oficiais estão na [documentação de RPC](https://docs.discord.com/developers/topics/rpc)
e na [estrutura de usuário](https://docs.discord.com/developers/resources/user).

## Verificação e limite do teste

Os testes exercitam os efeitos nos dois rigs, filtros, cores, seleção de alvo,
persistência, navegação nas cinco abas e projeção. As imagens ficam em bin/previews.

A janela foi validada com Direct3D 11 e DirectComposition.
A consulta de perfil retornou Pedro e o avatar da conta conectada.
A revisão de 29/12/2026 foi verificada com a partida aberta. Foram lidos e desenhados
33 jogadores. A seleção de alvo encontrou 4 candidatos no FOV de 180 pixels.
O teste de integração não enviou movimentos de mouse. O acompanhamento durante
a utilização efetiva do bind continua dependendo de teste manual.

O arquivo roblox-offsets.json foi atualizado para version-dad5a61e875c45b3.
Os campos estruturais foram obtidos da tabela pública do rbxoffsets e validados
contra o DataModel, a câmera e os jogadores da partida. Os campos auxiliares
herdados que não constavam na tabela nova estão registrados em inherited_fields.
A validação usa os objetos efetivamente lidos. O nome da versão não bloqueia
sozinho uma estrutura compatível.

Fonte da tabela atual e metadados estão em
https://www.rbxoffsets.com/api/v1/windows/offsets/version-dad5a61e875c45b3

## Compilar

O executável fornecido já está compilado. Para recompilar, use build.bat
com Zig 0.14.1 no PATH ou defina XYZ_ZIG com o caminho do zig.exe.
O script src/build.ps1 aceita Compiler, BuildDir e Output.

As fontes Poppins e as duas figuras da Xyz estão incorporadas ao executável.
As licenças acompanham os recursos e o código do Dear ImGui.

