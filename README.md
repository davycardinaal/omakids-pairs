# Pairs for Omarchy

Pairs, the memory game, for young children who cannot read yet. Turn two cards over: a pair stays open and scores a star, two different pictures turn back. Play alone, or against a robot that remembers what it has seen.

![Pairs on an Omarchy desktop in Tokyo Night: the child has found two pairs, the robot one, and on its turn the robot has turned a fox and glides to the card it remembers](screenshots/hero.webp)

It is made for little hands and no reading: big rounded cards with animal pictures, every choice drawn as a picture, and almost no words. It follows the colors of your Omarchy theme and the language you picked, live, and keeps out of the way of a child mashing the keyboard.

## Install

```bash
git clone https://github.com/davycardinaal/omakids-pairs
cd omakids-pairs
bin/install
```

This builds the Arch package in `pkgbuild/` with `makepkg -fsi` and installs the binary, the launcher entry and the icon, so **Pairs** shows up in the Omarchy app launcher (Super + Space). Remove it with `sudo pacman -R omakids-pairs`.

It needs Qt 6 (base, declarative, wayland), `qmake6`, `make` and a C++ compiler, and the Noto Color Emoji font for the pictures (`noto-fonts-emoji`). Omarchy ships all of them.

## Playing

<p align="center"><img src="screenshots/start.webp" alt="The start screen: the board sizes drawn as grids of dots, the opponents as a child and robots with one to three brains, and a big play button" width="640"></p>

The start screen has two rows of pictures and a play button:

- **How many cards**: 12, 20 or 30, drawn as their grid (4×3, 5×4, 6×5).
- **Who to play against**: the child alone, or the robot with one, two or three brains.

The cards lie face down. A pair stays open, pops with a burst of stars in the color of whoever found it, and earns another turn. Two different pictures turn back and the turn passes. When every pair is found, the game cheers and offers to play again.

<p align="center">
  <img src="screenshots/pair.webp" alt="The child has just found a pair of unicorns, which pop with a burst of stars" width="49%">
  <img src="screenshots/end.webp" alt="The end of a game: a trophy, You won!, the score 6 to 4, and buttons to play again or go home" width="49%">
</p>

### The robot

The robot only knows the cards it has seen turned over, and remembers each with a chance that grows with its brains: about 20%, 50% or 95%. It never peeks at a card nobody has turned.

Its turn is slow enough to follow: a marker with a robot glides to the card it picks, then the card turns. Cards cannot be turned while two are open, while they flip back, or during the robot's turn.

### Keys

| Key | Does |
|---|---|
| Arrow keys | Choose a card |
| Tab | Go to the next button |
| Space, Enter | Turn the card over, or press the button |
| Esc | Back to the start |
| Ctrl+Q | Quit (not plain Q, which a child mashing the keyboard would hit) |
| ? | Show or hide the keys |

## Your theme, your language

![The same game in six Omarchy themes: Catppuccin Latte, Hackerman, Kanagawa, Matte Black, Retro 82 and Rosé Pine](screenshots/themes.webp)

The cards, the markers and the stars take their colors from the active Omarchy theme, light or dark, and change the moment you switch themes. The few words follow the language picked under Omarchy's Setup > Language: English and Dutch.

## Build and run

```bash
bin/build                  # build/omakids-pairs
build/omakids-pairs
bin/test                   # the rules, the robot, the theme and the translations
```

`OMAKIDS_PAIRS_SEED=<number>` deals the same cards every run, for scripted checks.

## How it is built

C++ and Qt Quick, the way Omarchy's own apps are. `src/game.cpp` holds the rules and the computer opponent as a list model of cards, with every pause of the game in one place; the QML in `src/` only draws it. `src/theme.cpp` reads the theme's `colors.toml` and watches it, and `src/translator.cpp` follows the Omarchy language.

## License

MIT, see [LICENSE](LICENSE).
