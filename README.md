# 🎰 C-Casino

A text-based casino built in C, starting with **Blackjack**.

## Directory Structure

```
C-Casino/
├── Makefile          # Build system (make, make run, make clean)
├── README.md         # You are here
├── include/          # Public headers
│   ├── card.h       # Card & deck types + utilities
│   ├── tui.h        # TUI rendering & input primitives
│   └── blackjack.h  # Blackjack game state + API
├── src/              # Implementation files
│   ├── main.c        # Entry point + game loop
│   ├── card.c        # Card/deck logic (create, shuffle, draw)
│   ├── tui.c         # Terminal rendering & input handling
│   └── blackjack.c   # Blackjack rules + evaluation
└── build/            # Compiled objects (auto-generated)
```

## Building

```bash
make          # Compile
make run      # Build and run
make clean    # Remove build artifacts
```

## Controls

| Key       | Action                                    |
|-----------|-------------------------------------------|
| **H**     | Hit — draw another card                   |
| **S**     | Stand — keep your hand                    |
| **D**     | Double Down — double bet, one more card   |
| **A/Z**   | Increase/decrease bet (during betting)    |
| **N**     | New Hand — play again with same bet       |
| **Q/ESC** | Quit the game                             |

## Game Rules

- Dealer hits on 16 or less, stands on 17+
- Blackjack (natural 21) pays 1.5x
- Push (tie) returns your bet
- Start with $1,000 — fresh start when broke!

## Future Games

This project is designed to grow. Planned additions:

- [ ] Roulette
- [ ] Poker
- [ ] Craps
