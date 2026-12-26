<div align="center">

# Orbita, with PS5-like motion and Dcord inside

**A home screen for a jailbroken PS4 that looks and moves like the PS5's.**
A fork of [Orbita by kiabi-design](https://github.com/kiabi-design/Ps5-ui-), who made the launcher. Please star the original too.

<img src="docs/orbita.gif" alt="Moving through the games, opening a menu and changing tabs" width="100%">

</div>

The games in the pictures do not exist: their covers are drawn by [a small program](tools/run/covers.cpp), so that no real game's art is here.

> [!WARNING]
> - Tested on **one** console: an ordinary PS4 with firmware 14.02 and GoldHEN.
> - To answer the PS button, Orbita puts a small service into `/system/vsh/app/IFPS00002`, as the original does. It writes there only when a file differs, and reads every file back. **Settings → Pin main menu** turns the service off.
> - This fork is vibecoded: an AI (Claude) wrote the changes, and one person tested them on a real console.

## What this fork changes

**Motion**, timed picture by picture against a video of a PS5 at 60 frames a second:

- The outline does not slide. It goes out, a light crosses the new item from the side you came from, and the outline opens around it. At rest two lights go round it.
- The row and the page move on springs. The game's name and buttons come up after the picture, not with it.
- Holding Cross presses an item in; letting go opens it. When a game starts, the menu fades first and the game's picture stays.
- Backgrounds melt into each other and are sharp at once: the pictures of the neighbours are read ahead.

**The screen**

- Three tabs: Games, Media and Homebrew. L1 and R1 change them, and **Options → Move to another tab** moves an app.
- **Settings → Customize**: the background (game pictures, one colour, or your own picture from `/data/orbita/wallpaper.png` or `.jpg`), its colour and brightness, the outline, the order, and the tab it opens with.
- Quiet music, made by the program itself. `/data/orbita/music.wav` replaces it, and **Settings → Music** turns it off.
- The letters are the console's own font, read from the console. It is not in the package.
- **Power → Go to the PS4 home menu** leaves Orbita, and the PS button with it, until you open it again.

**Speed.** Measured on the console: a frame takes 9 to 14 ms on average, and 2 to 3 ms when only the outline moves; at 60 pictures a second there are 16.7 ms for each. A few single frames took longer, up to 69 ms. Only what changed is drawn, on four threads. The console is no longer asked about every title every 1.5 seconds, only about media apps every 15.

**Dcord inside** (the `Orbita+Dcord` package). [Dcord PS4](https://github.com/Bib5/dcord-ps4), a Discord client, is one of the apps on the home screen: chat, calls, calls that go on in games, and sharing the screen. It opens without leaving Orbita, and the call goes on when you go back. The Dcord app itself is hidden from the list while it is inside. Read [its warnings](https://github.com/Bib5/dcord-ps4#readme) first: unofficial clients break Discord's Terms of Service, and calls in games work only on firmware 14.02.

### Not confirmed on a console yet

These work in the simulator on a computer: **Customize**, the backgrounds that are sharp at once, and **Go to the PS4 home menu** since it was mended (before that, it once turned the console off).

### What it does not have

This fork started from the original's code of 24 December 2026, before its version 2.20. The original's favourites, themes and start with the console are not here. The version numbers of the two have nothing to do with each other. Both are the same app (IFPS00001), so installing one replaces the other.

## Build

You need a Mac with Apple silicon and Rosetta, Homebrew's `llvm@18`, [OpenOrbis](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) 0.5.4 in `~/.local/openorbis`, and the [SQLite amalgamation](https://www.sqlite.org/download.html).

```bash
SQLITE=<folder with sqlite3.c> bash ps4/build-mac.sh                    # ps4/build/Orbita-<version>.pkg
make -C ../dcord-ps4 inside                                             # dcord-ps4 1.1 or newer
SQLITE=<...> DCORD=../dcord-ps4 bash ps4/build-mac.sh                   # ps4/build-dcord/Orbita+Dcord-<version>.pkg
```

`tools/run/run.sh` runs the real program on the Mac with a simulated console, checks it, and can film it. The original's `ps4/build.sh` and its GitHub workflow are unchanged and were not tried with this code.

## Licence

[GPL-3.0](LICENSE), like the original. In `Orbita+Dcord`, the part from Dcord PS4 is AGPL-3.0-or-later; its source is [here](https://github.com/Bib5/dcord-ps4). Not affiliated with Sony or Discord.
