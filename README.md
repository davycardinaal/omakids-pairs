# Pairs for Omarchy

Pairs, the card-matching game, for young children. The cards lie face down; turn two over. A pair stays open, scores a star and gives another turn; two different pictures turn back and the turn passes. When every pair is found, the game cheers and offers to play again.

![A 12-card board: the child has just found a pair of unicorns, which pop with a burst of stars](screenshots/board.png)

It is made for children who cannot read yet: big rounded cards with animal pictures, choices drawn as pictures, and almost no words. It follows the colors of the active Omarchy theme, live, and its few words follow the language picked under Omarchy's Setup > Language (English and Dutch).

## Playing

The start screen has two rows and a play button:

- **How many cards**: 12, 20 or 30, drawn as their grid (4×3, 5×4, 6×5).
- **Who to play against**: the child alone, or the computer with one, two or three brains. The computer only knows the cards it has seen turned over, and remembers each with a chance that grows with its brains: about 20%, 50% or 95%. It never peeks at a card nobody has turned.

The computer's turn is slow enough to follow: a marker with a robot glides to the card it picks, then the card turns. Cards cannot be turned while two are open, while they flip back, or during the computer's turn.

| Key | Does |
|---|---|
| Arrow keys | Choose a card |
| Tab | Go to the next button |
| Space, Enter | Turn the card over, or press the button |
| Esc | Back to the start |
| Ctrl+Q | Quit (not plain Q, which a child mashing the keyboard would hit) |
| ? | Show or hide the keys |

## Build and run

Needs Qt 6 (base, declarative, wayland), `qmake6`, `make` and a C++ compiler, which Omarchy ships, and the Noto Color Emoji font for the pictures (`noto-fonts-emoji`, also part of Omarchy).

```bash
bin/build                  # build/omakids-pairs
build/omakids-pairs
bin/test                   # the rules, the computer, the theme and the translations
```

`OMAKIDS_PAIRS_SEED=<number>` deals the same cards every run, for scripted checks.

## Install

```bash
bin/install
```

This builds the Arch package in `pkgbuild/` with `makepkg -fsi`, which installs the binary, the launcher entry and the icon, so **Pairs** shows up in the Omarchy app launcher (Super + Space). Remove it with `sudo pacman -R omakids-pairs`.

## How it is built

C++ and Qt Quick, the way Omarchy's own apps are. `src/game.cpp` holds the rules and the computer opponent as a list model of cards, with every pause of the game in one place; the QML in `src/` only draws it. `src/theme.cpp` reads the theme's `colors.toml` and watches it, and `src/translator.cpp` follows the Omarchy language.

## License

MIT, see [LICENSE](LICENSE).
