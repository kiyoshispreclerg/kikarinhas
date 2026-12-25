# Kikarinhas

[Português](README.pt-BR.md) · **English**

Chat avatars walking around your livestream: everyone who talks in the chat
gets a little character that strolls, jumps and reacts in a transparent
window that OBS captures. Similar to Stream Avatars and Desktop Ponies, but
native to Linux (X11) and light on resources: C, Cairo and Pango.

> **Phases 4, 5 and 7 (partly).** Reads the public chat of a YouTube,
> Twitch, Kick or Odysee livestream (no login or key needed): each person who talks gets a Stream Avatars
> avatar that jumps and shows the message in a speech bubble. Through the
> chat, everyone picks an avatar, a color and accessories (saved for the next
> stream), makes the avatar dance, sit, hug or attack, and plays sounds from
> the sound board. Chat emoji, YouTube member emotes, Twitch emotes (BTTV,
> FFZ and 7TV included), Kick emotes (and 7TV), Odysee emotes and YouTube
> reactions fly across the screen (emote wall). Everything is configured in an `.ini` file
> or in `kikarinhas-config`, which also lists the viewers. Other programs
> send messages through a unix socket. See [PLANO.md](PLANO.md) (in Portuguese).

![Avatars with speech bubbles and emotes flying over the stage](docs/screenshots/chat.png)

The same chat as **danmaku**, flying right to left (see [Danmaku](#danmaku)):

![Chat messages flying across the screen as danmaku](docs/screenshots/danmaku.png)

*The avatars are the default pack that comes with kikarinhas, over a
backdrop made with the scenery feature; the people and lines are made up
(`tools/screenshots.py` takes these pictures).*

## Building

Dependencies (Debian/Ubuntu):

```sh
sudo apt install build-essential pkg-config libx11-dev libxext-dev \
    libcairo2-dev libpango1.0-dev libcurl4-openssl-dev libasound2-dev \
    libssl-dev libdbus-1-dev libwebp-dev
sudo apt install libgtk2.0-dev   # optional: only for kikarinhas-config
sudo apt install fonts-noto-color-emoji   # colour emoji (emote wall and bubbles)
```

The emoji font is only needed at run time; without it (or another colour
emoji font), emoji show up white, without colour. For developers:
`tools/gen_emoji_table.py` regenerates `src/emoji_table.h` from the
`emoji-data.txt` of the `unicode-data` package (only when a new Unicode
version comes out).

```sh
make            # builds build/kikarinhas (and build/kikarinhas-config, with GTK2)
make test       # unit tests
make asan       # tests with AddressSanitizer/UBSan
make asan-run   # the program with AddressSanitizer/UBSan
```

To install what you built (without `PREFIX` it goes to `/usr/local`):

```sh
sudo make install PREFIX=/usr
sudo make uninstall PREFIX=/usr
```

This puts the same files as the `.deb` in place (`kikarinhas-config` only if it
was built, i.e. with GTK2). `tools/build-deb.sh` builds a `.deb` from the tree.

## Installing

The easiest way is the `.deb` package from the
[releases page](https://github.com/kiyoshispreclerg/kikarinhas/releases).
Each release has one for Ubuntu 22.04, 24.04 and 26.04, Devuan 5 "daedalus" (also
fits Debian 12) and Devuan 6 "excalibur" (also fits Debian 13); pick the one
that matches your system. They are named
`kikarinhas_VERSION-1_SYSTEM_ARCH.deb`, and each one was installed and run on
a clean system of its own kind before being published.

```sh
sudo apt install ./kikarinhas_0.4.0-1_ubuntu24.04_amd64.deb   # use the file you downloaded
sudo apt remove kikarinhas
```

There is also an AppImage (`kikarinhas-VERSION-x86_64.AppImage`) that runs
without installing anything: `chmod +x` it and run it, or run it with
`--config` for the settings window. It still needs the system's X11, ALSA, D-Bus,
harfbuzz and fontconfig libraries.

`apt` pulls in the libraries it needs. The package installs `kikarinhas` and
`kikarinhas-config`, the example `.ini` in `share/doc/kikarinhas/`, the default
avatar pack, the `.desktop` entries and the icon, so both programs show up in
application menus and launchers (the configurator as "Kikarinhas Settings").
If the menu does not pick them up right away, run `update-desktop-database` or
log out and back in. For colour emoji, also install `fonts-noto-color-emoji`.

To install from source instead, see [Building](#building).

## Usage

The avatars come from several folders, read in this order (on a repeated
name the first one wins, so an avatar of yours can replace a Stream Avatars
one):

1. your own, `~/.local/share/kikarinhas/avatars` (the **Open my avatars
   folder** button of `kikarinhas-config` creates and opens it);
2. the ones in `paths` in the `.ini` (`--avatar-dir`, or **More avatar
   folders** in the Avatars tab), in the order given;
3. the Stream Avatars installation (the `data` folder inside the Proton
   prefix), looked up in the Steam libraries; if it is not found, point to
   it with `--sa-dir`, and `sa_dir = off` turns it off. Nothing there is
   copied or changed;
4. the **system-wide** folders, `kikarinhas/avatars` in each data directory
   (`/usr/share`, `/usr/local/share` and the others in `$XDG_DATA_DIRS`),
   one kit per subfolder: where the program installs its default pack, and
   where a `.deb` or any other installer can put new avatar kits for
   everyone on the machine.

Each folder may hold a data folder (`streamavatars_json.txt`), a pack
(`data.txt`, the format of SA's `.zip` files, unzipped) or subfolders with
those. Without Stream Avatars, kikarinhas runs with whatever the other
folders have.

**A small default pack comes with kikarinhas** and is what you get on a fresh
install: five characters (cat, slime, robot, ghost and mushroom) with three
colours each, and hats, glasses and armchairs to wear (`!gear coroa`...),
all drawn for the project (`data/avatars/default`, installed in
`/usr/share/kikarinhas/avatars/default`; `tools/gen_default_avatars.py`
draws them). Avatars of the system-wide folders are there for everyone
(`!avatar cat`, `!avatar random`), but they are not handed out by hash as
somebody's default avatar while there are others, so having your own avatars
or Stream Avatars, or installing a new kit, never changes who looks like
what.

Want to **make your own avatars, gear and palettes**? The format is the Stream
Avatars one and is explained in [docs/avatares](docs/avatares/README.md) (in
Portuguese only for now), with a working example kit.

```sh
build/kikarinhas -y https://www.youtube.com/watch?v=ID   # a livestream's chat
build/kikarinhas -y @YourChannel        # waits for the channel to go live
build/kikarinhas -t yourchannel         # Twitch chat
build/kikarinhas -k yourchannel         # Kick chat
build/kikarinhas -o @YourChannel        # Odysee: waits for the channel to go live
build/kikarinhas -y @YourChannel -t yourchannel -t otherchannel   # several streams at once
build/kikarinhas --demo-chat            # fake chat, for testing
build/kikarinhas                        # 6 random avatars, 1280x720 window
build/kikarinhas -n 20 -s 1920x1080     # 20 avatars at 1080p
build/kikarinhas -a pikachu -a crewmate # chosen avatars
build/kikarinhas -m desktop             # over the desktop, clicks go through
build/kikarinhas --list                 # lists the avatars found
build/kikarinhas --check                # checks every spritesheet
```

| Option | |
|---|---|
| `-m, --mode obs\|desktop` | `obs` (default): ordinary window to capture; `desktop`: full-screen overlay that does not receive clicks |
| `-s, --size WxH` | window size in `obs` mode (default `1280x720`) |
| `-f, --fps N` | frames per second (default 30) |
| `-y, --youtube TARGET` | livestream or channel link, `@handle` or video id |
| `-t, --twitch CHANNEL` | Twitch channel: the name or the `twitch.tv/channel` link |
| `-k, --kick CHANNEL` | Kick channel: the name or the `kick.com/channel` link |
| `-o, --odysee TARGET` | Odysee: link to the stream or channel, `@channel` or the stream's claim id |
| `--demo-chat` | fake chat with made-up people |
| `--chat-window` | opens the classic chat window (see [Chat window](#chat-window)) |
| `--max N` | chat avatars on screen at once (default 30); whoever has been silent the longest leaves first |
| `--despawn S` | seconds of silence until the avatar leaves (default 300) |
| `-d, --default-avatar NAME` | everyone uses this avatar (default: one random avatar per person, always the same) |
| `-v, --verbose` | prints the messages in the terminal |
| `--users FILE` | where to store each person's choices |
| `--import-sa-users` | imports the Stream Avatars choices again |
| `--sa-dir FOLDER\|off` | Stream Avatars `data` folder; `off` doesn't use SA |
| `--avatar-dir FOLDER` | another avatar folder (may repeat) |
| `-n, --count N` | random avatars outside the chat (default 6, or 0 with chat or `-a`) |
| `-a, --avatar NAME` | shows this avatar; may be repeated |
| `--scale X` | avatar scale (default 2) |
| `--ground N` | pixels between the ground and the bottom edge (default: room for the name) |
| `--seed N` | random seed, to repeat the same scene |
| `-c, --config FILE` | configuration file (default `~/.config/kikarinhas/kikarinhas.ini`) |
| `--socket PATH\|off` | control socket (default `$XDG_RUNTIME_DIR/kikarinhas.sock`) |
| `--reload` | asks the running kikarinhas to reread its configuration and exits |

Several streams can be read at once, from one platform or several: repeat
`-y`/`-t`/`-k`/`-o`, separate them with commas in the `.ini` (`youtube =
@one, @two`, `twitch = channel1, channel2`, `kick = ...`, `odysee = ...`),
or use the **Add** button in the Chat
tab of `kikarinhas-config`, which builds up a list of streams (and tells
the platform from the link). The avatars and emotes of all of
them show up together; the same person in two streams of the same platform
is a single avatar. With `-v`, each message says where it came from
(`[twitch #channel]`, `[youtube @handle]`, `[kick kick.com/channel]`,
`[odysee @channel]`). On `reload`, only the streams
that entered or left the list connect or disconnect.

Right-click the window (`obs` mode) to open `kikarinhas-config` on the same
`.ini`; only one is opened at a time.

With the left button (also `obs` mode only; in `desktop` mode clicks go
through to the desktop), click an avatar to make it jump, or pick it up and
drag it around: it hangs from the pointer, swinging as you carry it, and
flies off at the speed you let go with, bouncing off the walls like with
`!sling`.

To quit: close the window or press Ctrl+C. In `desktop` mode, which does not
receive clicks, use `pkill kikarinhas` or
`echo quit | socat - UNIX-CONNECT:$XDG_RUNTIME_DIR/kikarinhas.sock`.

## Configuration

Everything the options do can also live in
`~/.config/kikarinhas/kikarinhas.ini`; command-line options win over the
file, and **Save and apply** in `kikarinhas-config` (or `kikarinhas
--reload`) applies most changes without closing the program. The
configurator has a tab for each part of the program and only writes what
differs from the default.

The keys themselves, section by section, are in
[docs/configuration.md](docs/configuration.md); the
[example `.ini`](data/kikarinhas.ini) also explains every key inline (its
comments are in Portuguese).

## What else it does

### Sound board

Sounds (wav, ogg or mp3) the chat plays with `!sound NAME` or just `!NAME`,
each with its own volume and aliases, imported from Stream Avatars if you
have it. An image command can also play one when its picture shows. See
[Sound board](docs/configuration.md#sound-board).

### Viewers and points

Everyone who has talked is remembered — avatar, colour, gear, level, when
they first showed up and on which stream — and can be listed, edited,
exported and imported in the configurator. Viewers earn points for talking,
watching and showing up, and spend them on commands, sounds and games. See
[Viewers](docs/configuration.md#viewers) and
[Points](docs/configuration.md#points).

### Timers

A command that runs by itself every so often — the Discord link every ten
minutes, stars to catch every quarter of an hour — when the chat is busy
enough. See [Timers](docs/configuration.md#timers).

### Emote wall

Chat emoji and emotes (YouTube member emotes; Twitch, BTTV, FFZ and 7TV;
Kick; Odysee) and YouTube reactions fly across the screen, over the
avatars, when a message has enough of them or the chat spams the same one.
See [Emote wall](docs/configuration.md#emote-wall).

### Danmaku

Instead of speech bubbles, messages can fly right to left across the
screen, Niconico-style, steering clear of the avatars when there is room.
See [Danmaku](docs/configuration.md#danmaku).

### Chat window

An optional classic chat window with every stream's messages in one list,
for reading or for OBS to capture instead of a browser source. Clicking a
message highlights it on the stage with a spotlight on its author's avatar;
there is also a question queue (`!question`) and chat polls, where avatars
walk to the side of their vote. See
[Chat window](docs/configuration.md#chat-window).

### Scenery

Your own pictures kept on the stage the whole time: a floor or backdrop
behind the avatars, a frame or logo in front of them. See
[Scenery](docs/configuration.md#scenery).

### Control socket and bridges

Other programs talk to kikarinhas through a unix socket, one JSON per line:
a platform it does not know can become a bridge in any language, and the
configurator uses the same socket to apply changes live. See
[Control socket and bridges](docs/configuration.md#control-socket-and-bridges).

## Chat commands

| Command | Also | What it does | Per-person cooldown |
|---|---|---|---|
| `!avatar NAME` | `!personagem`, `!char`, or just `!NAME` | changes avatar (`random` picks one) | 5 s |
| `!color PALETTE` | `!cor`, `!paleta`, or just `!PALETTE` | changes the color (`none` restores the original) | 5 s |
| `!gear PIECE` | `!item`, `!acessorio`, or just `!PIECE` | puts on an accessory (`none` removes everything) | 5 s |
| `!jump` | `!pula` | jumps | 3 s |
| `!sit` | `!senta` | sits | 10 s |
| `!dance` | `!danca`, `!dança` | dances (or another animation, if there is no dance) | 60 s |
| `!emote NAME` | `!anim` | any extra animation of the avatar | 15 s |
| `!hug [@name]` | `!abraco`, `!abraço` | walks to someone and hugs | 60 s |
| `!attack [@name]` | `!ataque`, `!bater` | walks to someone and attacks | 120 s |
| `!sound NAME` | `!som`, `!play`, `!sfx`, or just `!NAME` | plays a sound from the sound board | 30 s (3 s for everyone) |
| `!help` | `!ajuda`, `!comandos`, `!commands` | a bubble with a few random commands | 10 s (2 s for everyone) |
| `!song` | `!musica`, `!música`, `!np`, `!tocando` | a bubble with the music playing on the computer | 10 s (3 s for everyone) |
| `!points` | `!pontos`, `!saldo`, `!carteira` | a bubble with the points balance | 10 s |
| `!give @name N` | `!doar`, `!dar`, `!presentear` | passes N points to someone on screen | 30 s |
| `!award @name N` | `!premiar`, `!bonus` | creates (or takes) someone's points; moderators only | — |
| `!top` | `!ranking`, `!rank` | the five with the most points | 30 s (5 s for everyone) |
| `!left [N]` / `!right [N]` | `!esquerda` / `!direita` | walks N% of the screen width (default 15) | 3 s |
| `!move [N]` | `!mover`, `!andar` | walks to N% of the screen (0 is the left edge); without N, anywhere | 3 s |
| `!stand` | `!levantar`, `!levanta` | stands up, if sitting | 3 s |
| `!sling [angle] [power]` | `!estilingue`, `!lancar` | slingshots your own avatar: angle 1 to 179 (90 is straight up), power 1 to 100 | 30 s |
| `!bomb [@name]` | `!bomba` | throws a bomb at someone (or anyone); costs 10 points | 30 s |
| `!roll [N]` | `!dado`, `!rolar` | a number from 1 to 100, 1 to N, or dice (`!roll 2d6`) | 10 s |
| `!bola8 [question]` | `!8ball`, `!bola` | the magic 8-ball answers | 10 s |
| `!slots N` | `!cacaniquel`, `!slot` | slot machine: bets N points | 30 s |
| `!bet N TYPE` | `!aposta`, `!roleta` | a roulette bet (see below) | 4 s |
| `!question TEXT` | `!pergunta`, `!pergunte`, `!duvida` | puts a question in the queue the streamer goes through (see [Question queue](docs/configuration.md#question-queue)) | 30 s |
| `!freeze [@name]` | `!congelar` | freezes (or unfreezes) the avatar in place; moderators only | — |
| `!scale [@name] [N]` | `!tamanho`, `!escala` | changes the size (`150`, `150%` or `1.5`; 25% to 400%; without N, back to normal); moderators only | — |
| `!spawn [N]` | `!estrelas` | releases N stars to catch (default 5); moderators only | 10 s for everyone |

#### Fun and games

The numbers follow Stream Avatars'.

- **Bomb** (`!bomb`): flies in an arc from the thrower's hand, the fuse
  burns, and the blast throws everyone near it into the air, tumbling.
- **Slingshot** (`!sling`): launches your own avatar, which bounces off the
  walls and the ground until it settles. Flying avatars don't walk, sit or
  hug.
- **Stars** (`!spawn`): they float a little above the avatars' heads, where
  only a jump reaches. Whoever touches one takes it and earns the `catch`
  points of `[points]` (5 by default; a rare gem is worth three times as
  much). Walking under them (`!left`, `!right`, `!move`) and jumping
  (`!jump`) works, and so does being thrown by a bomb or the slingshot. They
  fade away after 90 s. To release them on their own every so often, use a
  timer (`[timer.stars]` with `command = !spawn` and `minutes = 15`).
- **Slot machine** (`!slots N`): 46% of spins win. Three cherries give the
  bet back, oranges half of it, sevens twice, coins 4x and bags 10x; on
  average 95% of what is bet comes back.
- **Roulette** (`!bet N TYPE`, or `TYPE N`): the first bet opens a 20 s
  round (`roulette_seconds`); whoever bets meanwhile joins the same round,
  and the ball lands on 0 to 36. A number or `verde` (green, 0) pays 36x;
  `vermelho`/`preto` (red/black), `par`/`ímpar` (even/odd) and `baixo`
  (1-18)/`alto` (19-36) pay 2x; `1a12`, `2a12` and `3a12` (dozens) pay 3x.
  The English words (`red`, `black`, `odd`, `even`, `low`, `high`, `green`,
  `1st12`...) work too. Zero loses every bet not on it. Each player sees
  the result in a bubble.
- **Limits**: bets go from `min_bet` to `max_bet` points (5 and 5000;
  `max_bet = 0` removes the limit), and `tudo`/`all` bets as much as
  possible. The bet leaves the balance at once; if the program closes with
  a round open, it is given back.
- `!freeze`, `!scale` and bomb effects last until the end of the session:
  they are not saved for the next stream.

`!song` shows the music playing on the streamer's computer, the same the
Linux panels show (MPRIS over D-Bus: Spotify, VLC, Audacious, browsers...).
With more than one player, the one that started playing last wins; if
nothing plays, a paused one does. Careful: a browser tab playing a video
counts too. To limit it to one player, put part of its name in the
command's `data` (`[command.song]` with `data = spotify`); whatever people
type after the command is ignored. Over the socket, `{"type":"nowplaying"}`
answers the same.

`!help` shows, in a blue bubble over the requester's avatar, a few random
commands out of the ones that person may use, sounds included (one by one).
Every request draws again, so whoever wants to learn them all has to ask
many times. It works even with `show_bubbles = no`. In `[commands]`:
`help_bubbles = no` turns it off and `help_count` (default 3, up to 20)
sets how many show; both are in the configurator's Commands tab.
`help_seconds` and, in `[avatars]`, `bubble_seconds` set how many seconds the
help bubble and the message bubble stay on screen (`auto`, the default: 4 to
12 s by the text length, and 4 s plus 1.5 s per command for help).

A full-width `!` (`！`, common on Japanese keyboards) works too. The channel
owner never waits. A command that does nothing (wrong name) does not start
the cooldown; a message with a command does not appear in a bubble.

Each person's choices are stored in `~/.local/share/kikarinhas/users.tsv`.
The first time, Kikarinhas imports the choices people had in Stream Avatars
(YouTube and Twitch); after that, `--import-sa-users` brings in only whoever
is not there yet.

## In OBS

1. Add a **Window Capture (Xcomposite)** source.
2. Choose the **Kikarinhas** window and check **Allow transparency**.
3. The background should disappear, leaving only the avatars and the names.

A running compositor is needed (KWin's will do) for the window to look
transparent on screen too.

On Wayland, Kikarinhas runs through XWayland (it is an X11 program) and OBS
captures it the same way; there is no native Wayland mode.

## License

GPL-3.0-or-later. See [LICENSE](LICENSE). Includes
[cJSON](vendor/cjson) (MIT), [dr_wav and dr_mp3](vendor/dr_libs) (public
domain or MIT-0) and [stb_vorbis and stb_image](vendor/stb) (public domain or
MIT). The list of Odysee emotes and stickers (`src/odysee_emotes.h`) comes
from [odysee-frontend](https://github.com/OdyseeTeam/odysee-frontend) (MIT).

YouTube chat is read from the same endpoints the browser's pop-out chat
window uses; it is not an official API and may change. Twitch chat is read
over IRC, as an anonymous guest. Kick chat comes from the same websocket
(Pusher) the site uses, and Odysee chat from its comments websocket
(Commentron); these are not official APIs either.

The avatar artwork belongs to its authors and is not part of Kikarinhas.
