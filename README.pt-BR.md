# Kikarinhas

**Português** · [English](README.md)

Avatares do chat andando na sua live: cada pessoa que fala no chat ganha um
bonequinho que passeia, pula e reage numa janela transparente que o OBS
captura. Parecido com o Stream Avatars e o Desktop Ponies, mas nativo para
Linux (X11) e leve: C, Cairo e Pango.

> **Fases 4, 5 e 7 (em parte).** Lê o chat público de uma live do YouTube,
> da Twitch, do Kick ou do Odysee (sem login nem chave): cada pessoa que
> fala ganha um avatar do Stream Avatars,
> que pula e mostra a mensagem num balão. Pelo chat, cada um escolhe avatar,
> cor e acessórios (guardados para a próxima live), manda o avatar dançar,
> sentar, abraçar ou atacar, e toca sons da mesa de som. Os emojis do chat,
> os emotes de membros do YouTube, os da Twitch (inclusive BTTV, FFZ e 7TV),
> do Kick (e 7TV) e do Odysee e as reações do YouTube voam pela tela (emote
> wall).
> Tudo se configura num `.ini` ou no `kikarinhas-config`, que também lista
> os espectadores. Outros programas mandam mensagens por um socket unix. Veja o
> [PLANO.md](PLANO.md).

![Avatares com balões de fala e emotes voando pelo palco](docs/screenshots/chat.png)

O mesmo chat como **danmaku**, voando da direita para a esquerda (veja
[Danmaku](#danmaku)):

![Mensagens do chat atravessando a tela como danmaku](docs/screenshots/danmaku.png)

*Os avatares são o pacote padrão que vem com o kikarinhas, sobre um cenário
feito com o recurso de cenário; as pessoas e as falas são inventadas
(`tools/screenshots.py` tira estas imagens).*

## Compilar

Dependências (Debian/Ubuntu):

```sh
sudo apt install build-essential pkg-config libx11-dev libxext-dev \
    libcairo2-dev libpango1.0-dev libcurl4-openssl-dev libasound2-dev \
    libssl-dev libdbus-1-dev libwebp-dev
sudo apt install libgtk2.0-dev   # opcional: só para o kikarinhas-config
sudo apt install fonts-noto-color-emoji   # emojis coloridos (emote wall e balões)
```

A fonte de emoji é usada só na hora de rodar; sem ela (ou outra fonte de
emoji colorido), os emojis aparecem em branco, sem cor. Para quem mexe no
código: `tools/gen_emoji_table.py` regenera `src/emoji_table.h` a partir do
`emoji-data.txt` do pacote `unicode-data` (só quando sair um Unicode novo).

```sh
make            # gera build/kikarinhas (e build/kikarinhas-config, com GTK2)
make test       # testes de unidade
make asan       # testes com AddressSanitizer/UBSan
make asan-run   # o programa com AddressSanitizer/UBSan
```

Para instalar o que você compilou (sem `PREFIX`, vai para `/usr/local`):

```sh
sudo make install PREFIX=/usr
sudo make uninstall PREFIX=/usr
```

Isso põe no lugar os mesmos arquivos do `.deb` (o `kikarinhas-config` só se foi
compilado, com GTK2). O `tools/build-deb.sh` gera um `.deb` a partir da árvore.

## Instalar

O jeito mais fácil é o pacote `.deb` da
[página de releases](https://github.com/kiyoshispreclerg/kikarinhas/releases).
Cada release tem um para Ubuntu 22.04, 24.04 e 26.04, Devuan 5 "daedalus"
(serve também no Debian 12) e Devuan 6 "excalibur" (serve também no Debian
13); escolha o do seu sistema. Os nomes são
`kikarinhas_VERSÃO-1_SISTEMA_ARQ.deb`, e cada um foi instalado e executado num
sistema limpo do mesmo tipo antes de ser publicado.

```sh
sudo apt install ./kikarinhas_0.4.0-1_ubuntu24.04_amd64.deb   # use o arquivo que você baixou
sudo apt remove kikarinhas
```

Há também um AppImage (`kikarinhas-VERSÃO-x86_64.AppImage`) que roda sem
instalar nada: dê `chmod +x` e execute, ou execute com `--config` para abrir
o configurador. Ele ainda precisa das bibliotecas de X11, ALSA, D-Bus,
harfbuzz e fontconfig do sistema.

O `apt` traz as bibliotecas necessárias. O pacote instala `kikarinhas` e
`kikarinhas-config`, o `.ini` de exemplo em `share/doc/kikarinhas/`, o pacote
padrão de avatares, os atalhos `.desktop` e o ícone, então os dois programas
aparecem nos menus e buscadores de aplicativos (o configurador como
"Configurações do Kikarinhas"). Se o menu não mostrar na hora, rode
`update-desktop-database` ou saia e entre na sessão. Para emojis coloridos,
instale também `fonts-noto-color-emoji`.

Para instalar a partir do código-fonte, veja [Compilar](#compilar).

## Usar

Os avatares vêm de várias pastas, lidas nesta ordem (com nome repetido, vale
a primeira, então um avatar seu pode substituir um do Stream Avatars):

1. a sua, `~/.local/share/kikarinhas/avatars` (o botão **Abrir a minha pasta
   de avatares** do `kikarinhas-config` cria e abre);
2. as de `paths` no `.ini` (`--avatar-dir`, ou **Outras pastas de avatares**
   na aba Avatares), na ordem dada;
3. a instalação do Stream Avatars (a pasta `data` dentro do prefixo do
   Proton), procurada nas bibliotecas do Steam; se não for achada, indique
   com `--sa-dir`, e `sa_dir = off` desliga. Nada é copiado nem alterado lá;
4. as **pastas do sistema**, `kikarinhas/avatars` em cada diretório de dados
   (`/usr/share`, `/usr/local/share` e os outros de `$XDG_DATA_DIRS`), um kit
   por subpasta: onde o programa instala o pacote padrão e onde um `.deb` ou
   outro instalador pode pôr kits novos para todos da máquina.

Cada pasta pode ter uma pasta de dados (`streamavatars_json.txt`), um pacote
(`data.txt`, o formato dos `.zip` do SA, já descompactado) ou subpastas com
eles. Sem o Stream Avatars, o kikarinhas roda com o que houver nas outras.

**Um pacote padrão pequeno vem com o kikarinhas** e é o que aparece numa
instalação nova: cinco personagens (gato, slime, robô, fantasma e cogumelo)
com três cores cada, e chapéus, óculos e poltronas para vestir (`!gear
coroa`...), todos desenhados para o projeto (`data/avatars/default`,
instalado em `/usr/share/kikarinhas/avatars/default`; o
`tools/gen_default_avatars.py` desenha). Os avatares das pastas do sistema
ficam à disposição de todos (`!avatar gato`, `!avatar random`), mas não são
sorteados por hash como avatar padrão de ninguém enquanto houver outros:
ter os seus ou o do Stream Avatars, ou instalar um kit novo, nunca muda a
cara de quem nunca escolheu.

Quer **criar os seus próprios avatares, acessórios e paletas**? O formato é o
do Stream Avatars e está explicado em [docs/avatares](docs/avatares/README.md)
(em português), com um kit de exemplo que funciona.

```sh
build/kikarinhas -y https://www.youtube.com/watch?v=ID   # chat de uma live
build/kikarinhas -y @SeuCanal           # espera o canal entrar ao vivo
build/kikarinhas -t seucanal            # chat da Twitch
build/kikarinhas -k seucanal            # chat do Kick
build/kikarinhas -o @SeuCanal           # Odysee: espera o canal entrar ao vivo
build/kikarinhas -y @SeuCanal -t seucanal -t outrocanal   # várias lives juntas
build/kikarinhas --demo-chat            # chat de mentira, para testar
build/kikarinhas                        # 6 avatares sorteados, janela 1280x720
build/kikarinhas -n 20 -s 1920x1080     # 20 avatares em 1080p
build/kikarinhas -a pikachu -a crewmate # avatares escolhidos
build/kikarinhas -m desktop             # sobre o desktop, o clique atravessa
build/kikarinhas --list                 # lista os avatares encontrados
build/kikarinhas --check                # confere todas as spritesheets
```

| Opção | |
|---|---|
| `-m, --mode obs\|desktop` | `obs` (padrão): janela comum para capturar; `desktop`: sobreposição em tela cheia, sem receber cliques |
| `-s, --size LxA` | tamanho da janela no modo `obs` (padrão `1280x720`) |
| `-f, --fps N` | quadros por segundo (padrão 30) |
| `-y, --youtube ALVO` | link da live ou do canal, `@handle` ou id do vídeo |
| `-t, --twitch CANAL` | canal da Twitch: o nome ou o link `twitch.tv/canal` |
| `-k, --kick CANAL` | canal do Kick: o nome ou o link `kick.com/canal` |
| `-o, --odysee ALVO` | Odysee: link da live ou do canal, `@canal` ou o id da live (claim id) |
| `--demo-chat` | chat de mentira com gente inventada |
| `--chat-window` | abre a janela de chat clássico (veja [Janela de chat](#janela-de-chat)) |
| `--max N` | avatares do chat ao mesmo tempo (padrão 30); quem está calado há mais tempo sai primeiro |
| `--despawn S` | segundos em silêncio até o avatar sair (padrão 300) |
| `-d, --default-avatar NOME` | todos usam este avatar (padrão: um sorteado por pessoa, sempre o mesmo) |
| `-v, --verbose` | mostra as mensagens no terminal |
| `--users ARQ` | onde guardar as escolhas de cada pessoa |
| `--import-sa-users` | importa as escolhas do Stream Avatars de novo |
| `--sa-dir PASTA\|off` | pasta `data` do Stream Avatars; `off` não usa o SA |
| `--avatar-dir PASTA` | outra pasta de avatares (pode repetir) |
| `-n, --count N` | avatares sorteados fora do chat (padrão 6, ou 0 com chat ou `-a`) |
| `-a, --avatar NOME` | mostra este avatar; pode repetir |
| `--scale X` | escala dos avatares (padrão 2) |
| `--ground N` | pixels entre o chão e a borda de baixo (padrão: espaço do nome) |
| `--seed N` | semente do sorteio, para repetir a mesma cena |
| `-c, --config ARQ` | arquivo de configuração (padrão `~/.config/kikarinhas/kikarinhas.ini`) |
| `--socket CAMINHO\|off` | socket de controle (padrão `$XDG_RUNTIME_DIR/kikarinhas.sock`) |
| `--reload` | pede ao kikarinhas aberto para reler a configuração e sai |

Dá para ler várias lives ao mesmo tempo, de uma plataforma ou de várias:
repita `-y`/`-t`/`-k`/`-o`, separe por vírgula no `.ini` (`youtube = @um,
@dois`, `twitch = canal1, canal2`, `kick = ...`, `odysee = ...`) ou use o
botão **Adicionar** da aba Chat do
`kikarinhas-config`, que vai juntando as lives numa lista (e reconhece a
plataforma pelo link). Os avatares e emotes de todas aparecem juntos;
a mesma pessoa em duas lives da mesma plataforma é um avatar só. Com `-v`,
cada mensagem diz de onde veio (`[twitch #canal]`, `[youtube @handle]`,
`[kick kick.com/canal]`, `[odysee @canal]`). No
`reload`, só as lives que entraram ou saíram da lista conectam ou
desconectam.

Clique com o botão direito na janela (modo `obs`) para abrir o
`kikarinhas-config` com o mesmo `.ini`; só abre um por vez.

Com o botão esquerdo (também só no modo `obs`; no `desktop` o clique passa
para a área de trabalho), clique num avatar para ele pular, ou pegue e
arraste: ele fica pendurado no ponteiro, balançando enquanto você carrega, e
sai voando com a velocidade com que você soltou, quicando nas paredes como no
`!sling`.

Para sair: feche a janela ou use Ctrl+C. No modo `desktop`, que não recebe
cliques, use `pkill kikarinhas` ou `echo quit | socat - UNIX-CONNECT:$XDG_RUNTIME_DIR/kikarinhas.sock`.

## Configuração

Tudo o que as opções fazem também pode ficar em
`~/.config/kikarinhas/kikarinhas.ini`; as opções da linha de comando valem
por cima do arquivo, e o **Salvar e aplicar** do `kikarinhas-config` (ou
`kikarinhas --reload`) aplica a maioria das mudanças sem fechar o programa.
O configurador tem uma aba para cada parte do programa e só grava o que for
diferente do padrão.

As chaves em si, seção por seção, estão em
[docs/configuracao.md](docs/configuracao.md); o
[`.ini` de exemplo](data/kikarinhas.ini) também explica cada chave no
próprio arquivo.

## O que mais ele faz

### Mesa de som

Sons (wav, ogg ou mp3) que o chat toca com `!som NOME` ou só `!NOME`, cada
um com volume e apelidos próprios, importados do Stream Avatars se você o
tiver. Um comando de imagem também pode tocar um quando a imagem aparece.
Veja [Mesa de som](docs/configuracao.md#mesa-de-som).

### Espectadores e pontos

Quem já falou fica guardado — avatar, cor, acessórios, nível, quando
apareceu pela primeira vez e em qual live — e pode ser listado, editado,
exportado e importado no configurador. Os espectadores ganham pontos por
falar, assistir e aparecer, e gastam em comandos, sons e jogos. Veja
[Espectadores](docs/configuracao.md#espectadores) e
[Pontos](docs/configuracao.md#pontos).

### Timers

Um comando que roda sozinho de tempos em tempos — o link do Discord a cada
dez minutos, estrelas para pegar a cada quarto de hora — quando o chat
está movimentado o bastante. Veja [Timers](docs/configuracao.md#timers).

### Emote wall

Emojis e emotes do chat (de membros do YouTube; da Twitch, BTTV, FFZ e 7TV;
do Kick; do Odysee) e as reações do YouTube voam pela tela, por cima dos
avatares, quando uma mensagem tem vários ou o chat repete o mesmo. Veja
[Emote wall](docs/configuracao.md#emote-wall).

### Danmaku

No lugar dos balões, as mensagens podem atravessar a tela da direita para a
esquerda, como no Niconico, desviando dos avatares quando há espaço. Veja
[Danmaku](docs/configuracao.md#danmaku).

### Janela de chat

Uma janela opcional de chat clássico, com as mensagens de todas as lives
numa lista só, para ler ou para o OBS capturar no lugar do chat em browser
source. Clicar numa mensagem a destaca no palco, com um holofote no avatar
de quem escreveu; há também fila de perguntas (`!pergunta`) e enquetes, em
que os avatares andam para o lado do seu voto. Veja
[Janela de chat](docs/configuracao.md#janela-de-chat).

### Cenário

Imagens suas que ficam o tempo todo no palco: um chão ou fundo atrás dos
avatares, uma moldura ou um logo na frente deles. Veja
[Cenário](docs/configuracao.md#cenário).

### Socket de controle e bridges

Outros programas falam com o kikarinhas por um socket unix, um JSON por
linha: uma plataforma que ele não conhece pode virar uma bridge em qualquer
linguagem, e o configurador usa o mesmo socket para aplicar mudanças ao
vivo. Veja [Socket de controle e bridges](docs/configuracao.md#socket-de-controle-e-bridges).

## Comandos do chat

| Comando | Também | O que faz | Espera por pessoa |
|---|---|---|---|
| `!avatar NOME` | `!personagem`, `!char`, ou só `!NOME` | troca de avatar (`random` sorteia) | 5 s |
| `!color PALETA` | `!cor`, `!paleta`, ou só `!PALETA` | troca a cor (`none` volta ao original) | 5 s |
| `!gear PEÇA` | `!item`, `!acessorio`, ou só `!PEÇA` | veste um acessório (`none` tira tudo) | 5 s |
| `!jump` | `!pula` | pula | 3 s |
| `!sit` | `!senta` | senta | 10 s |
| `!dance` | `!danca`, `!dança` | dança (ou outra animação, se não tiver) | 60 s |
| `!emote NOME` | `!anim` | qualquer animação extra do avatar | 15 s |
| `!hug [@nome]` | `!abraco`, `!abraço` | vai até alguém e abraça | 60 s |
| `!attack [@nome]` | `!ataque`, `!bater` | vai até alguém e ataca | 120 s |
| `!sound NOME` | `!som`, `!play`, `!sfx`, ou só `!NOME` | toca um som da mesa de som | 30 s (3 s para todos) |
| `!help` | `!ajuda`, `!comandos`, `!commands` | balão com alguns comandos sorteados | 10 s (2 s para todos) |
| `!song` | `!musica`, `!música`, `!np`, `!tocando` | balão com a música tocando no computador | 10 s (3 s para todos) |
| `!points` | `!pontos`, `!saldo`, `!carteira` | balão com o saldo de pontos | 10 s |
| `!give @nome N` | `!doar`, `!dar`, `!presentear` | passa N pontos para alguém na tela | 30 s |
| `!award @nome N` | `!premiar`, `!bonus` | cria (ou tira) pontos de alguém; só moderadores | — |
| `!top` | `!ranking`, `!rank` | os cinco com mais pontos | 30 s (5 s para todos) |
| `!left [N]` / `!right [N]` | `!esquerda` / `!direita` | anda N% da largura da tela (padrão 15) | 3 s |
| `!move [N]` | `!mover`, `!andar` | anda até N% da tela (0 é a borda esquerda); sem N, um lugar qualquer | 3 s |
| `!stand` | `!levantar`, `!levanta` | levanta, se estiver sentado | 3 s |
| `!sling [ângulo] [força]` | `!estilingue`, `!lancar` | lança o próprio avatar: ângulo 1 a 179 (90 é para cima), força 1 a 100 | 30 s |
| `!bomb [@nome]` | `!bomba` | joga uma bomba em alguém (ou em qualquer um); custa 10 pontos | 30 s |
| `!roll [N]` | `!dado`, `!rolar` | sorteia de 1 a 100, de 1 a N, ou dados (`!roll 2d6`) | 10 s |
| `!bola8 [pergunta]` | `!8ball`, `!bola` | a bola 8 mágica responde | 10 s |
| `!slots N` | `!cacaniquel`, `!slot` | caça-níquel: aposta N pontos | 30 s |
| `!bet N TIPO` | `!aposta`, `!roleta` | aposta na roleta (veja abaixo) | 4 s |
| `!question TEXTO` | `!pergunta`, `!pergunte`, `!duvida` | põe uma pergunta na fila que o streamer vai respondendo (veja [Fila de perguntas](docs/configuracao.md#fila-de-perguntas)) | 30 s |
| `!freeze [@nome]` | `!congelar` | congela (ou descongela) o avatar no lugar; só moderadores | — |
| `!scale [@nome] [N]` | `!tamanho`, `!escala` | muda o tamanho (`150`, `150%` ou `1.5`; de 25% a 400%; sem N, volta ao normal); só moderadores | — |
| `!spawn [N]` | `!estrelas` | solta N estrelas para pegar (padrão 5); só moderadores | 10 s para todos |

#### Brincadeiras e jogos

Os números seguem os do Stream Avatars.

- **Bomba** (`!bomb`): voa em arco da mão de quem jogou, o pavio queima e a
  explosão arremessa, rodopiando, quem estiver perto.
- **Estilingue** (`!sling`): lança o próprio avatar, que quica nas paredes e
  no chão até parar. Avatares voando não andam, não sentam nem abraçam.
- **Estrelas** (`!spawn`): flutuam um pouco acima da cabeça dos avatares,
  onde só um pulo alcança. Quem encosta numa pega e ganha os pontos de
  `catch` em `[points]` (5 por padrão; uma gema rara vale o triplo). Vale
  andar até elas (`!left`, `!right`, `!move`) e pular (`!jump`), e também ser
  arremessado por uma bomba ou pelo estilingue. Elas somem depois de 90 s.
  Para soltá-las sozinho de tempos em tempos, use um timer
  (`[timer.estrelas]` com `command = !spawn` e `minutes = 15`).
- **Caça-níquel** (`!slots N`): 46% dos giros ganham. Três cerejas devolvem
  a aposta, laranjas metade, setes o dobro, moedas 4× e sacos 10×; em média
  volta 95% do apostado.
- **Roleta** (`!bet N TIPO`, ou `TIPO N`): a primeira aposta abre uma rodada
  de 20 s (`roulette_seconds`); quem apostar nesse tempo entra na mesma
  rodada, e a bolinha cai de 0 a 36. Número ou `verde` (0) pagam 36×;
  `vermelho`/`preto`, `par`/`ímpar` e `baixo` (1-18)/`alto` (19-36) pagam
  2×; `1a12`, `2a12` e `3a12` (dúzias) pagam 3×. O zero perde todas as
  apostas que não são nele. Cada um vê o resultado num balão.
- **Limites**: as apostas vão de `min_bet` a `max_bet` pontos (5 e 5000;
  `max_bet = 0` tira o limite), e `tudo` aposta o máximo possível. A aposta
  sai do saldo na hora; se o programa fechar com uma rodada aberta, ela volta.
- `!freeze`, `!scale` e os efeitos de bomba valem até o fim da sessão: não
  ficam guardados para a próxima live.

`!song` mostra a música que está tocando no computador de quem transmite,
a mesma que os painéis do Linux mostram (MPRIS pelo D-Bus: Spotify, VLC,
Audacious, navegadores...). Com mais de um player, vale o que começou a
tocar por último; se nada toca, vale um pausado. Cuidado: uma aba do
navegador tocando vídeo também conta. Para limitar a um player, ponha parte
do nome dele no `data` do comando (`[command.song]` com `data = spotify`); o
que a pessoa digita depois do comando é ignorado. No socket,
`{"type":"nowplaying"}` responde a mesma coisa.

`!help` mostra, num balão azul sobre o avatar de quem pediu, alguns comandos
sorteados entre os que essa pessoa pode usar, com os sons incluídos (um
por um). Cada pedido sorteia de novo, então quem quiser conhecer todos
precisa pedir várias vezes. Funciona mesmo com `show_bubbles = no`. Em
`[commands]`: `help_bubbles = no` desliga e `help_count` (padrão 3, até 20)
muda quantos aparecem; ambos estão na aba Comandos do configurador.
`help_seconds` e, em `[avatars]`, `bubble_seconds` definem quantos segundos
o balão de ajuda e o de mensagem ficam na tela (`auto`, o padrão: de 4 a 12 s
conforme o texto, e 4 s mais 1,5 s por comando na ajuda).

`!` de largura total (`！`, comum em teclados japoneses) também vale. O dono
do canal não tem espera. Comando que não faz nada (nome errado) não conta a
espera; mensagem com comando não aparece em balão.

As escolhas de cada pessoa ficam em `~/.local/share/kikarinhas/users.tsv`. Na
primeira vez, o Kikarinhas importa as escolhas que o pessoal tinha no Stream
Avatars (YouTube e Twitch); depois, `--import-sa-users` traz só quem ainda
não estiver lá.

## No OBS

1. Adicione uma fonte **Captura de janela (Xcomposite)**.
2. Escolha a janela **Kikarinhas** e marque **Permitir transparência**.
3. O fundo deve sumir, ficando só os avatares e os nomes.

Precisa de um compositor ativo (o do KWin serve) para a janela parecer
transparente também na tela.

No Wayland, o Kikarinhas roda pelo XWayland (é um programa X11) e o OBS o
captura do mesmo jeito; não há modo Wayland nativo.

## Licença

GPL-3.0-or-later. Veja [LICENSE](LICENSE). Inclui o
[cJSON](vendor/cjson) (MIT), o [dr_wav e o dr_mp3](vendor/dr_libs) (domínio
público ou MIT-0) e o [stb_vorbis e o stb_image](vendor/stb) (domínio público ou
MIT). A lista de emotes e stickers do Odysee (`src/odysee_emotes.h`) vem do
[odysee-frontend](https://github.com/OdyseeTeam/odysee-frontend) (MIT).

O chat do YouTube é lido pelos mesmos endereços que o chat em janela
separada do navegador usa; não é uma API oficial e pode mudar. O da Twitch
é lido pelo IRC, como visitante anônimo. O do Kick vem do mesmo websocket
(Pusher) que o site usa, e o do Odysee do websocket de comentários
(Commentron); também não são APIs oficiais.

As artes dos avatares pertencem aos seus autores e não fazem parte do
Kikarinhas.
