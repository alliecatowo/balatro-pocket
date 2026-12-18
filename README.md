# Balatro Pocket Edition

[![License: MIT OR Apache-2.0](https://img.shields.io/badge/license-MIT%20OR%20Apache--2.0-blue)](LICENSE-MIT)

An unofficial Game Boy homebrew inspired by Balatro. Each run spans three antes and nine blinds, with three distinct bosses drawn from a pool of eight. There are twelve starting decks, twenty-four upgradeable jokers, and eight card stamps. The ROM uses color on Game Boy Color and ModRetro Chromatic.

## Playing a run

Choose **Yes** or **No** when the tutorial is offered on first launch. From the title screen, **Select** opens the menu, where you can replay the tutorial, view high scores, or open the field guide. The tutorial uses a separate practice hand.

Choose a deck at the start of a run, then draw a hand of eight cards. Mark up to five to preview a poker hand. The hand type sets its base chips and multiplier. Scoring cards add their ranks in chips, with face cards worth 10 and aces worth 11. For example, two aces score 64 points before joker effects. The pair gives 10 base chips, the aces add 22, and the pair multiplier doubles the total. Extra kickers add zero. An ace can start or end a straight.

| Deck | Cards | Starting rules |
| --- | --- | --- |
| Classic | 52, all suits and ranks | Standard rules |
| Foundry | 36, ranks 2–10 | An extra discard each blind |
| Court | 32, ranks 7–ace | Start with $5 |
| Eclipse | 26, spades and diamonds | More chances to make a flush, fewer cards to draw |
| Harbor | 26, hearts and clubs | An extra hand and one fewer discard each blind |
| Cinder | 24, ranks 9–ace | An extra hand and one fewer discard each blind |
| Corsair | 52, all suits and ranks | Start with $8 and one fewer hand each blind |
| Oddfolk | 28, odd ranks and aces | An extra discard each blind |
| Evenhall | 28, even ranks and aces | Start with $4 and an extra discard each blind |
| Clover | 13, clubs only | Two fewer hands and discards each blind |
| Lantern | 24, ranks 2–7 | Start with $6 and an extra hand each blind |
| Mirage | 36, ranks 2–5 and 10–ace | An extra hand and one fewer discard each blind |

Reach the target before running out of hands. Cash out to earn money, including a dollar for each unused hand. The shop has three joker slots. Buying another copy upgrades that joker, up to level three. Spend $2 to reroll the joker offers once per shop. Thread boosts straights, Map rewards suits among scoring cards, Mint pays out for a scored stamp, and Pocket adds hands to future blinds.

The Stamp Bench lets you spend $3 to customize one card per shop visit. Pick a rank and suit from your deck and choose its stamp. The bonus triggers when that card scores. Stamps follow each card through shuffles and later blinds. A new stamp replaces the card's previous stamp.

| Stamp | Bonus |
| --- | --- |
| Rivet | +12 chips |
| Prism | +2 mult |
| Penny | +$1 |
| Splice | +6 chips and +1 mult |
| Flare | +24 chips on the final hand of a blind |
| Luster | +3 mult in a flush or straight flush |
| Heart | +3 mult in a pair or two pair |
| Track | +18 chips in a straight or straight flush |

| Screen | Controls |
| --- | --- |
| Title | **Start** opens the deck picker or continues a saved run. **Select** opens the menu. **B** offers to replace an existing run. |
| Deck picker | **D-pad** selects a starting deck. **A** deals in. **B** goes back. |
| Table | **Left / Right** moves the cursor. **A** marks or unmarks a card. **B** discards the marked cards. **Start** plays them. |
| Briefing, hand score, cash-out | **A** advances. |
| Shop | **D-pad** highlights a joker or the Stamp Bench. **A** buys the joker or opens the bench. **B** rerolls the joker offers. **Start** advances to the next blind. |
| Stamp Bench | **Left / Right** changes rank. **Up / Down** changes suit. **Select** cycles stamps. **A** applies the stamp. **B** goes back. |
| Field guide | **Select** opens the guide from the title, briefing, table, hand score, or shop. **Left / Right** changes pages. **Up** toggles the music. **B** returns. |

Progress saves automatically to battery-backed cartridge RAM. Choose **Continue** to restore your hand, marked cards, deck, stamps, money, and jokers. Saves from the first build resume with the Classic deck. The leaderboard tracks the five best finished runs by points across all their played hands, with blinds cleared breaking ties. A run imported from an earlier build starts its leaderboard total with the current blind's score. The music setting and tutorial choice persist across runs. On hardware, use an MBC5 flash cartridge with room for a 64 KiB ROM and battery-backed RAM.

## Building the ROM

The source uses GBDK-2020 4.4.0 and GNU Make. From this directory, run

```sh
make GBDK_HOME=/path/to/gbdk
```

The output is `build/BalatroPocket.gb`. Open it in a Game Boy emulator or load it on a compatible cartridge. The game rules live in `src/game.c`, the table in `src/table.c`, and the menu text and title art in `src/menus.c`.

## Licence and affiliation

Balatro Pocket Edition is an unofficial fan homebrew. It is not affiliated with, endorsed by or connected to LocalThunk or Playstack, the creator and publisher of Balatro. "Balatro" is their trademark. All code, graphics, audio and text in this repository are original.

The code is licensed under either of [MIT](LICENSE-MIT) or [Apache-2.0](LICENSE-APACHE), at your option.
