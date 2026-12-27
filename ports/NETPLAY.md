# Netplay

Play *Dead or Alive 2* against someone else on Windows, Linux or the MiSTer: one player a side, tag battle included.

**You both need the same version of this port**, and each your own copy of the game's data. If someone in the lobby has another
version, you'll see them but you can't play them until one of you updates.

On a PC, press F1 and go to **NETPLAY**. On the MiSTer, press F12 and open the **Netplay** page.

## The online lobby

Pick **Play online**. The lobby at [decomp-lobby.com](https://decomp-lobby.com) is free, and shared with other ports. It is
contacted only once you open it.

The first time on each device you sign in: scan the QR code with your phone, or open
[decomp-lobby.com/link](https://decomp-lobby.com/link) and type the code. Your sign-in is kept in `lobby.key` beside the saves. Treat it
like a password, and don't share that file, or a copy of the folder with it in.

- **Hosting** players wait for someone: pick one and choose **Join**. You can **challenge** one who is idle. A busy one
  doesn't want challenges right now.
- **Host a game** and go back to playing: the game tells you when someone wants to join, and you decide.
- **Private lobby** is just for you and your friends. Give them its code. The page also shows the code as a combo, a row of stick moves
  and buttons: with a pad it is quicker to press that than to pick letters.
- The ping beside a player is a guess from where you both are.

**Connection**, on the lobby's own page under your settings, is how your matches connect:

| | Relay (the normal setting) | Direct |
|---|---|---|
| How it goes | through a relay server near you | straight from you to them |
| Your IP address | hidden from the other player | they can see it, and you can see theirs |
| Ping | a bit higher | as low as it gets |
| Routers | works when a router would block you | a router can get in the way |

Direct is only used when you've both picked it, so only pick it with people you trust. What the games send each other is encrypted
either way, so a relay can't read it.

How the lobby treats your account, your name and your match results is on its [privacy page](https://decomp-lobby.com/privacy).

## Without the lobby

You don't sign in for these:

| | Windows, Linux | MiSTer |
|---|---|---|
| wait for the other player | HOST | Host a game |
| on your own network | JOIN ON THIS NETWORK | Join on this network |
| over the internet | JOIN WITH CODE OR IP | Join with a code |

- **On your own network**: one of you hosts, the other joins on this network.
- **Over the internet**: the host gives the code on their screen to the other player, who joins with it (a PC takes an address, `IP:PORT`, there
  too). If a router
  blocks them, their screen shows a code of its own for the host to type in. To make the code, the game asks a public STUN server for
  your address (`net_stun` in `doa2.cfg`).

Most routers need nothing set up. If yours won't let the other player in, forward UDP port 7000 to the machine that hosts, or another one that
you name with `net_port` in `doa2.cfg`. The joining side opens nothing.

You can see each other's IP address this way, unless the host uses a relay of their own. Only play with people you trust, and
keep the code off your stream.

## During a match

At the top you see both names, your ping, **R** (how many frames rollback just had to guess) and **D** (your input delay in frames).
F3 shows more, less or nothing; on the MiSTer it's **On screen** on the Netplay page.

To leave, press Escape. On the MiSTer, hold Start and Coin for two seconds, or pick **Leave the game** on the Netplay page.

A match is played with the arcade's settings as they come, whatever either of you has set. Your own settings and records aren't touched.

## Which settings?

Leave **Mode** on Rollback and **Input delay** on Auto: the delay is chosen from the ping, 2 frames at most, and up to 8 frames are
played again when a guess at the other player's buttons was wrong. That suits most matches.

- Someone a long way off, or an uneven ping? Try **Auto (prefer delay)**: a little heavier, with less jumping. Your input delay
  doesn't change the other player's game, so you can each pick your own.
- **Mode** on Delay has no guesses at all, for a wired network at home. If one side has it, both play it.

Menus and loads wait for both sides, so a long ping slows them a little.

## A relay of your own

`doa2-relay` (`port/relay`, built with the PC's program when netplay is on) is a small server that a host can have matches go through,
so that neither player sees the other's address: `net_relay` in the host's `doa2.cfg` names it. The start of `port/relay/doa2_relay.c`
says how to run it.

## How it works

`port/net` has it all. [GekkoNet](https://github.com/HeatXD/GekkoNet) keeps the sessions, over this port's own sealed UDP packets
(`net_udp.c`).

- The two games are the same program working from the same inputs: `port/tools/net_id.py` makes an id of every source file that
  shapes a fight, and two sides play only when it's the same. The host's clock, region and free play go to both.
- Rollback runs in a match only: from a fight's set-up to the K.O. that decides it. Menus, selects and loads wait for both inputs.
- `state.c` saves and loads the game's state: its variables but for those that no match changes (`port/data/state_out.tsv`), the stacks
  of its waiting tasks, and a journal of what it writes over in its models. `state_pages.c` leaves out what hasn't been written to
  for a while. A frame that nobody sees skips the drawing, and cloth moves once a frame.
- Both sides sum the fight's state as they go. If the sums ever differ, the match ends and the log says so.
- `net_report.c` writes each finished game as a line of numbers, which the lobby gets for matches made there.
