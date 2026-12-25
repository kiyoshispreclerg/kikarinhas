# Kikarinhas — configuração

**Português** · [English](configuration.md)

Todas as chaves de configuração do [kikarinhas](../README.pt-BR.md),
seção por seção. Tudo aqui também pode ser ajustado no
`kikarinhas-config`, que só grava o que for diferente do padrão e
mantém os comentários do arquivo; o
[`.ini` de exemplo](../data/kikarinhas.ini) também explica cada chave
no próprio arquivo.

## Idiomas do configurador

O `kikarinhas-config` fala o idioma da sessão (`LANGUAGE`, `LC_ALL` ou
`LANG`): português do Brasil (`pt_BR`) e inglês (`en`; qualquer outro
idioma cai no inglês). O `kikarinhas` em si não tem textos de interface.
Para acrescentar um idioma, adicione o código em `po/LINGUAS`, crie o `.po`
com `msginit -l xx -i po/kikarinhas.pot -o po/xx.po`, traduza e rode `make`
(os `.mo` saem em `build/locale`, que o programa acha ao lado do executável;
`make install` os instala). Depois de mudar textos no código, `make pot`
atualiza o `.pot` e mescla nos `.po`.

## Configuração

Tudo o que as opções fazem também pode ficar em
`~/.config/kikarinhas/kikarinhas.ini`; as opções da linha de comando valem
por cima do arquivo. O [data/kikarinhas.ini](../data/kikarinhas.ini) explica
cada chave. O jeito mais fácil de editar é o `kikarinhas-config` (GTK2):
abas Janela, Avatares, Avatares instalados, Chat, Comandos, Sons, Emote wall
e Espectadores, e o botão **Salvar e aplicar**. Ele mantém os comentários do
arquivo e só grava o que for diferente do padrão. A aba **Avatares
instalados** lista os avatares de todas as pastas, com miniatura, tamanho da
célula, animações (as que o `!emote` aceita), paletas, conjuntos de gear e a
pasta de onde cada um veio, com busca. Na aba **Comandos**, clicar duas
vezes num comando (ou **Editar**) abre um diálogo com o que a ação dele
precisa: o texto de um comando de texto, a imagem com a posição, o tamanho e
uma prévia de onde ela fica na janela, o som, o avatar, o filtro de player
do `!song`, a espera e o nível mínimo.

Na aba Avatares, `show_names`/`name_position` (embaixo ou em cima do
avatar) e `show_bubbles` ligam ou desligam o nome e o balão com a mensagem
de cada um. `name_idle_hide`/`name_idle_seconds` escondem o nome depois de
tantos segundos sem atividade (chegada, mensagem, comando ou balão), deixando
só o desenho; é separado do `despawn`, que remove o avatar. `name_font`/`name_size` e `bubble_font`/`bubble_size` trocam a
fonte (família e estilo do Pango, como `Sans Bold`) e o tamanho em pontos do
nome e do balão.

Para aplicar sem fechar o programa: **Salvar e aplicar**, `kikarinhas
--reload` ou `kill -HUP`. Comandos, avatar padrão, limite de avatares,
tempo de sumiço, fps, chat de mentira, `verbose`, as lives (YouTube,
Twitch, Kick e Odysee), nomes/posição, balões e a fonte dos balões mudam na hora. Tamanho, modo,
escala, chão, avatares fixos, fonte dos nomes, pastas de avatares,
arquivo de pessoas e socket só mudam reiniciando, e o log avisa.
Comentários ficam em linhas próprias (`#` ou `;`), nunca depois de um valor.

Os comandos do chat são configurados em seções `[command.NOME]`:

```ini
# aliases substitui a lista padrão; cooldown é a espera por pessoa, em
# segundos; role é o nível mínimo: anyone, member, trusted, mod ou owner.
[command.dance]
aliases = danca, dança, baila
cooldown = 30
role = member

[command.attack]
enabled = no

# Comando novo: !buzina toca o som "buzina"; !pika vira o avatar pikachu.
[command.buzina]
action = sound
data = buzina
global_cooldown = 10

[command.pika]
action = avatar
data = pikachu

# !discord mostra um texto num balão sobre o avatar de quem pediu (mesmo com
# os balões de mensagem desligados). \n quebra a linha e {name} vira o nome
# de quem pediu; seconds é quanto tempo fica (auto: pelo tamanho).
[command.discord]
action = text
data = Oi, {name}! Entre no Discord:\ndiscord.gg/exemplo
aliases = dc
seconds = 10

# !logo mostra uma imagem (PNG, JPEG, GIF animado ou BMP; caminho relativo é a
# partir da pasta do .ini) com o centro em x% e y% da janela, em scale% do
# tamanho dela, por seconds segundos (padrão 5), aparecendo e sumindo aos
# poucos. Pedir de novo enquanto ela está na tela recomeça o tempo. Um
# sound = NOME opcional também toca esse som da mesa de som quando a
# imagem aparece.
[command.logo]
action = image
data = ~/imagens/logo.png
x = 80
y = 20
scale = 50
seconds = 8
sound = buzina
```

## Mesa de som

Cada som é uma seção `[sound.NOME]` com o arquivo (wav, ogg ou mp3), apelidos
e um volume próprio, de 0 a 400%:

```ini
# volume geral
[soundboard]
volume = 100

[sound.buzina]
file = ~/sons/buzina.ogg
aliases = buz, corneta
volume = 80
```

No chat: `!som buzina`, `!som buz` ou só `!buzina`. A espera do `!som` vale
para todos os sons juntos: quem tocou um espera para tocar outro. O som sai
pelo ALSA (com PipeWire ou PulseAudio, pelo plugin deles) como "ALSA plug-in
[kikarinhas]", então o OBS captura como áudio da área de trabalho, ou você
direciona esse fluxo para onde quiser. Os decodificadores vêm junto (nada
para instalar além do `libasound2`).

Na aba **Sons** do `kikarinhas-config`:
- **Adicionar…** escolhe arquivos; o nome do comando sai do nome do arquivo.
- **Importar do Stream Avatars** traz a mesa de som de lá, com os volumes.
- Clique duas vezes numa linha para ouvir com o volume dela.
- **Nivelar** mede cada som (a intensidade das partes não silenciosas) e
  acerta o volume para todos soarem parecidos, sem estourar. Ouça e ajuste
  se precisar.

## Espectadores

O arquivo de pessoas guarda, de quem já falou no chat, o nome, a primeira
vez, a vez mais recente e as escolhas. A aba **Espectadores** do
`kikarinhas-config` lista todo mundo (com busca e ordenação) e troca o
avatar de alguém: clicar duas vezes na pessoa abre uma grade com as
miniaturas de todos os avatares e uma caixa de busca (ou **Sorteado**, para
voltar ao avatar sorteado de sempre). Com o kikarinhas aberto, a troca vale
na hora; fechado, fica gravada para a próxima vez.

**Primeira live.** Na primeira vez que alguém é visto, o arquivo de pessoas
guarda também o link da live de onde veio e, quando a plataforma diz, o
título dela (YouTube e Kick; a Twitch e o Odysee dão só o link; uma live do
YouTube aberta pelo link do vídeo fica sem título). As lives seguintes não
trocam esse valor. A coluna **Primeira live** mostra (passe o mouse para ver
título e link), e o campo ao lado da busca filtra por ela, pelo título ou
pelo link.

**Remover pessoas.** A lista aceita várias linhas (Ctrl+clique,
Shift+clique, ou **Selecionar todos** / Ctrl+A para todas as que aparecem;
então a busca e o filtro de live restringem antes). **Remover selecionados**
(ou a tecla Delete) pede confirmação e esquece essas pessoas: avatar,
pontos e datas. Quem falar de novo entra como novo.

**Backup.** **Exportar...** salva a lista toda, todos os campos de cada
pessoa, num arquivo `.tsv` (o mesmo formato do arquivo de pessoas).
**Importar...** acrescenta as pessoas de um arquivo desses, para desfazer uma
remoção por engano: você escolhe entre **Pular**, que mantém como estão
quem já está na lista e acrescenta só as que faltam, e **Sobrescrever**, que
troca tudo sobre elas pelo que o arquivo diz. Com o kikarinhas aberto, a
importação passa por ele.

**Níveis.** Cada mensagem grava o nível que os selos do chat dão (dono,
moderador, membro/assinante; sem selo é comum), visto na coluna **Nível**.
A coluna **Confiável** marca à mão quem é de confiança. Um comando pode
exigir um nível mínimo (`role` em `[command.NOME]`, ou "Quem pode" na aba
Comandos), do menor para o maior: `anyone` (todos), `member` (membros),
`trusted` (confiáveis), `mod` (moderadores) e `owner` (dono). O confiável
fica acima do membro, como os "regulars" de outros bots: um comando só para
confiáveis também vale para moderadores e para o dono, mas não para membros
que não foram marcados.

Quem veio do Stream Avatars antes desta versão não tem nome nem datas no
arquivo: com o kikarinhas **fechado**, rode uma vez
`kikarinhas --import-sa-users`. Ele completa nome e datas (o `displayName`,
`firstTimeSpawned` e `lastTimeUsed` de lá) sem mudar nenhuma escolha.

## Pontos

Cada espectador tem um saldo de pontos, guardado no arquivo de pessoas. A aba
**Pontos** do `kikarinhas-config` lista tudo o que dá e tira pontos (0
desliga cada forma de ganhar):

| Ganha | Padrão |
|---|---|
| cada mensagem, no máximo uma vez a cada 30 s (`message`, `message_cooldown`) | 1 |
| a cada 5 minutos com o avatar na tela (`watch`, `watch_minutes`) | 5 |
| a primeira mensagem de cada sessão (`arrival`) | 10 |
| Super Chat, Super Sticker, bits (`paid`) | 100 |
| membro ou inscrito novo, renovação, presente (`member`) | 100 |
| quem nunca apareceu começa com (`start`) | 0 |
| cada estrela pega no `!spawn` (`catch`; uma gema vale o triplo) | 5 |

Gasta: cada comando pode ter um custo (`cost` em `[command.NOME]`) e cada som
também (`cost` em `[sound.NOME]`; sem ele, vale o custo do `!som`), além do
atalho `!nome` (`shortcut_cost` em `[commands]`). O custo só é cobrado quando
o comando faz alguma coisa, e o dono do canal nunca paga. Quem não tem pontos
vê "Custa N pontos; você tem M" no balão. Comandos: `!pontos` mostra o
saldo, `!doar @nome N` passa pontos para alguém que está na tela,
`!premiar @nome N` (só moderadores; negativo tira) cria pontos e `!ranking`
mostra os cinco com mais. Na aba Espectadores, a coluna **Pontos** muda um
saldo à mão.

```ini
[points]
name = moedas
watch = 10
watch_minutes = 10

[command.jump]
cost = 5

[sound.buzina]
file = ~/sons/buzina.ogg
cost = 50
```

## Timers

Um timer executa um comando sozinho de tempos em tempos, em seções
`[timer.NOME]` ou na aba **Timers** do `kikarinhas-config`. Ele roda quando
**todas** as condições preenchidas valem (é preciso `minutes` ou `messages`):

- `minutes`: minutos desde a última vez (ou desde que o kikarinhas abriu);
- `messages`: mensagens no chat desde a última vez;
- `viewers`: pelo menos tantas pessoas do chat com avatar na tela.

O comando roda como se o dono do canal tivesse digitado: sem espera e sem
custo. Comandos de balão (`text`, `!song`...) aparecem sobre alguém da tela.

```ini
# O logo a cada 15 minutos.
[timer.logo]
command = !logo
minutes = 15

# O link do Discord a cada 10 minutos, mas só se o chat andou.
[timer.discord]
command = !discord
minutes = 10
messages = 30
viewers = 3
```

## Emote wall

Os emojis do chat voam pela tela, por cima dos avatares: emojis comuns
(desenhados pela fonte de emoji), os emotes de membros do canal do YouTube,
os da Twitch e os do BTTV, FFZ e 7TV do canal, os do Kick (e os do 7TV do
canal no Kick) e os do Odysee (emotes e stickers), baixados uma vez e
guardados em `~/.cache/kikarinhas/emotes` (`third_party_emotes = no` em
`[chat]` desliga BTTV, FFZ e 7TV), e, se quiser,
as reações do YouTube (os corações flutuantes), misturadas com o resto.
Os emotes animados (GIF no Twitch, BTTV, 7TV e Kick) se mexem na tela e nos
balões; os que só existem em WebP (alguns do FFZ) ficam parados.
Três efeitos: `rise` (sobem em ondas), `bounce` (diagonal quicando nas
bordas, como o logo do DVD) e `fly` (atravessam a tela).

O que sobe é decidido por mensagem, e basta uma das regras:
- **por mensagem**: uma mensagem com pelo menos `min_per_message` emojis
  manda todos;
- **combo**: o mesmo emoji em `combo_count` mensagens dentro de
  `combo_window` segundos começa um combo, e enquanto ele dura cada mensagem
  com esse emoji também sobe.

```ini
[emote_wall]
enabled = yes
# rise, bounce ou fly
style = rise
# segundos na tela e tamanho em pixels
duration = 5
size = 48
# 0 desliga a regra; com as duas em 0, todo emoji sobe
min_per_message = 3
combo_count = 3
combo_window = 10
max_per_message = 10
max_on_screen = 150
# reações do YouTube
reactions = yes
reactions_per_icon = 1
# emojis, atalhos ou nomes que nunca sobem
blacklist = 🍆, :_spam:, Kappa
```

Tudo isso também está na aba **Emote wall** do `kikarinhas-config`. Na
blacklist, `❤` e `❤️` são o mesmo emoji, e `:_oi:`, `:oi:` e `oi` são o mesmo
atalho.

## Danmaku

As mensagens do chat podem atravessar a tela da direita para a esquerda no
lugar dos balões, como no Niconico e no Bilibili: só o texto, numa linha,
com contorno e sem nome, numa altura sorteada. Os emotes ficam no texto como
imagem; mensagens pagas vêm com cor própria e o valor na frente, e membros
novos também têm a sua. Entre as linhas livres (onde a mensagem não alcança
a da frente), prefere as que menos cruzam os avatares, então o texto passa
pela parte vazia do palco quando há espaço. A ajuda e os comandos de texto
(`!help`, `!discord`...) continuam com balão, e o avatar continua pulando
quando a pessoa fala.

```ini
[danmaku]
enabled = yes
# segundos para atravessar a tela (as compridas andam mais rápido)
seconds = 8
font = Sans Bold
size = 24
color = #ffffff
outline = #000000
paid_color = #ffd24a
member_color = #8ef09c
# em %
opacity = 100
avoid_avatars = yes
max_on_screen = 100
```

Tudo isso também está na aba **Danmaku** do `kikarinhas-config`.

## Janela de chat

Uma janela opcional de chat clássico: as mensagens de todas as lives, de
todas as plataformas, numa lista só, as novas embaixo (ou em cima). Serve
para ler o chat e para o OBS capturar (a janela **Kikarinhas — chat**, com
**Permitir transparência**) no lugar do chat em browser source. Abra pela
aba **Janela de chat** do `kikarinhas-config`, com Shift+C na janela
principal (modo obs), com `--chat-window`, pelo socket
(`{"type":"chat_window","action":"show"}`; também `hide`, `toggle` e
`state`) ou com `open = yes`; o X do gerenciador de janelas fecha e devolve
a memória que ela usava. As mensagens ficam guardadas (`history`) mesmo com
ela fechada, então ela abre com o chat até ali.

A roda do mouse rola para trás; depois de 30 s sem rolar, ela volta sozinha
para as mais novas, para a live não ficar parada em mensagens velhas. O
clique direito abre um menu (numa janela própria, que o OBS não captura):
destacar a mensagem no palco, copiar o texto, escondê-la, esconder tudo
daquela pessoa até o kikarinhas reiniciar (bots, spam), voltar para as mais
novas, fechar a janela.

```ini
[chat_window]
open = no
size = 400x600
resizable = yes
above = no            # sempre por cima das outras janelas
style = own           # ou bubbles: cada mensagem num balão como os dos avatares
font = Sans
font_size = 14
text_color = #ffffff
name_color = #ffffff
badge_colors = yes    # dono, moderadores e membros nas cores das plaquinhas
outline = #000000
outline_width = 2     # px; 0: sem contorno
paid_color = #ffd24a
member_color = #8ef09c
background = transparent   # color (background_color = #rrggbbaa) ou image
background_color = #00000080
background_image = ~/imagens/chat.png
background_mode = stretch  # ou tile
show_platform = yes   # ícone da plataforma antes do nome
show_photo = yes      # foto de perfil de quem escreveu, como na plataforma
show_time = no
hide_commands = yes
hide_users = Nightbot, StreamElements
fade = 0              # segundos até a mensagem sumir; 0: nunca
newest = bottom       # ou top
history = 200
```

## Comentário em destaque

Clique numa mensagem da janela de chat e ela aparece grande no palco, num
cartão, enquanto um holofote segue o avatar de quem escreveu (que volta para
o palco se tinha saído); clique de novo, ou aperte Esc na janela de chat,
para tirar. Na janela de chat ela só
ganha uma marca discreta, já que essa janela também pode estar na live. Pelo
socket: `{"type":"highlight","id":N}` (o id de uma mensagem do histórico) e
`{"type":"highlight","clear":true}`.

```ini
[highlight]
card = yes       # no: só o holofote
x = 50           # centro do cartão, em % da janela
y = 25
width = 50       # largura máxima, em % da largura da janela
font = Sans
font_size = 18
seconds = 0      # até sumir sozinho; 0: só clicando de novo
spotlight = yes
```

## Fila de perguntas

O chat manda perguntas com `!pergunta TEXTO` (ou `!question`, `!pergunte`,
`!duvida`; o comando fica na aba Comandos como os outros), e com
`auto = yes` toda mensagem terminada em `?` também entra. A fila é só do
streamer: aparece na aba **Perguntas** do `kikarinhas-config` (atualizada a
cada dois segundos), nunca na live. Destaque uma (clique duplo) para mostrá-la
no palco como um clique na janela de chat, com o holofote em quem perguntou;
remova, ou esvazie a fila. O menu de clique direito da janela de chat também
põe qualquer mensagem na fila.

```ini
[questions]
auto = no   # mensagens terminadas em "?" também entram
max = 50    # passando disso, as mais antigas saem
```

Pelo socket: `{"type":"questions"}` lista, e
`{"type":"question","action":"highlight"|"remove","id":N}` ou
`{"type":"question","action":"clear"}` cuidam delas.

## Enquetes

Pergunte algo ao chat pela aba **Enquetes** do `kikarinhas-config`: uma
pergunta, de 2 a 10 opções e, se quiser, um tempo limite (senão fica aberta
até você clicar em **Encerrar agora**). O chat vota com `!a`, `!b`... ou
`!1`, `!2`... (os que não forem outro comando) e com o comando próprio da
opção, se você der um (`!pizza`); o kikarinhas rodando não começa uma
enquete cujos comandos próprios batam com um comando ou com o nome de um
avatar, e o diálogo diz qual. Cada pessoa tem um voto; votar de novo troca.

No palco a largura da janela se divide em uma parte por opção, cada uma com
seu chão colorido: o avatar de quem vota anda até a parte da sua opção e só
passeia ali até a enquete encerrar. No topo ficam a pergunta e um cartão por
opção (o que digitar, os votos e uma barra), que dá para desligar, descer ou
pôr a pergunta num dos lados. Ao encerrar, o resultado final fica alguns
segundos, com a vencedora marcada com ★.

Só uma enquete fica aberta por vez. Todas ficam no histórico
(`~/.local/share/kikarinhas/polls.json`) com os votos no total e por
plataforma, quando abriu e encerrou e quais lives estavam sendo lidas; a aba
lista, mostra os resultados (parciais enquanto aberta) e pode começar uma
nova a partir de uma antiga ou apagá-la.

```ini
[polls]
file = ~/.local/share/kikarinhas/polls.json
panel = yes          # pergunta e cartões no palco; no: só o chão
align = center       # a pergunta: center, left ou right
y = 0                # onde começam os cartões, % da altura da janela
font = Sans
font_size = 16
results_seconds = 15 # o resultado final no palco
```

Pelo socket: `{"type":"poll","action":"start","question":"...",
"options":[{"text":"Pizza","command":"pizza"},{"text":"Coxinha"}],
"duration":60,"show_counts":true}`, `{"type":"poll","action":"close"}`,
`{"type":"poll","action":"remove","id":N}` e
`{"type":"poll","action":"state"}` (a aberta e o caminho do histórico).

## Cenário

Imagens que ficam o tempo todo na janela: um chão ou fundo atrás dos
avatares, uma moldura ou um logo na frente deles. São arquivos seus (PNG,
JPEG, BMP ou GIF; os animados se mexem; a transparência é mantida), uma
seção `[scenery.NOME]` para cada uma, ou a aba **Cenário** do
`kikarinhas-config`:

```ini
[scenery.grama]
file = ~/imagens/grama.png
x = 50          # centro, em % da largura da janela
y = 94          # centro, em % da altura da janela
scale = 100     # % do tamanho do arquivo
layer = behind  # behind (padrão) atrás ou front, na frente dos avatares
enabled = yes
```

Até 16; as últimas ficam por cima das primeiras. As imagens dos comandos
do chat e o emote wall ficam por cima de tudo. O `reload` aplica as
mudanças.

## Socket de controle e bridges

O kikarinhas escuta em `$XDG_RUNTIME_DIR/kikarinhas.sock` (só o seu usuário
acessa). Cada linha é um JSON e recebe uma linha de resposta:

```sh
S=$XDG_RUNTIME_DIR/kikarinhas.sock
echo '{"type":"message","platform":"twitch","user_id":"123","name":"Fulana","text":"oi !jump","badges":["subscriber"]}' \
    | socat - UNIX-CONNECT:$S        # {"ok":true}
echo reload | socat - UNIX-CONNECT:$S
echo ping   | socat - UNIX-CONNECT:$S
echo '{"type":"play","sound":"buzina"}' | socat - UNIX-CONNECT:$S   # stop para parar
```

Outros pedidos: `save` grava o arquivo de pessoas agora, e
`{"type":"set_user","user":"youtube:UC...","avatar":"pikachu","trusted":true,"points":100}`
troca o avatar de alguém (`""` volta ao sorteado), marca como confiável e/ou
muda o saldo de pontos (cada campo é opcional; é
o que a aba Espectadores usa; `set_avatar` é o nome antigo).
`{"type":"remove_users","users":["youtube:UC...", ...]}` esquece essas
pessoas (`removed` na resposta diz quantas existiam), e
`{"type":"import_users","path":"/caminho/backup.tsv","overwrite":false}`
acrescenta as pessoas de um arquivo exportado (`added`, `replaced` e
`skipped` na resposta).

Em `message`: `user_id` é obrigatório; `platform` (padrão `bridge`), `name`,
`photo` (foto de perfil, URL `https`, para a janela de chat), `text`, `kind`
(`text`, `paid` ou `member`), `amount` e `badges` (`owner`,
`mod`, `member`, `verified`, e também `broadcaster`, `moderator` e
`subscriber`) são opcionais. Assim, uma plataforma que o kikarinhas não
conhece pode virar uma bridge em qualquer linguagem.

Emojis comuns vão no próprio `text`. Emotes que são imagem (os da Twitch, de
membros, 7TV...) vão em `emotes`, com a URL de um PNG ou GIF (só `https`) e, se
quiser, onde estão no texto (`start` e `len`, em bytes): com isso o emote
aparece como imagem, animada se for GIF, dentro do balão da mensagem. Reações vão à
parte:

```sh
echo '{"type":"message","platform":"twitch","user_id":"123","text":"oi Kappa","emotes":[{"id":"25","name":"Kappa","url":"https://static-cdn.jtvnw.net/emoticons/v2/25/default/dark/2.0","start":3,"len":5}]}' \
    | socat - UNIX-CONNECT:$S
echo '{"type":"reaction","platform":"x","emoji":"❤","count":3}' | socat - UNIX-CONNECT:$S
```
