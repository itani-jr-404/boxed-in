# Dots and Boxes

CMPS 241 course project (Fall 2026/27)

Made by: Team 5: Ali Al Itani and Mohamad Alame.

A console version of Dots and Boxes written in C. The board has 4 x 5 boxes
(5 rows and 6 columns of dots).

Sprint 1: two-player game (Player A vs Player B).
Sprint 2: play against a hard bot.

## Build and run

    make
    ./dotsandboxes

`make clean` removes the object files and the executable.

## How to play

At the start choose `1` for two players or `2` to play against the bot. Against
the bot you are player A and you start; the bot is B.

On your turn, type the row and column of two dots next to each other, for
example `0 0 0 1` draws the line between dot (0,0) and dot (0,1).
If your line closes a box, the box gets your letter and you play again.
The game ends when all 20 boxes are taken; the player with more boxes wins.

Wrong input (letters, dots that are not next to each other, out of range or
an existing line) is rejected and the same player is asked again.

## Files

| File | Contents |
| --- | --- |
| `main.c` | starts a game, asks to play again at the end |
| `game.c/h` | turns, scores, winner |
| `board.c/h` | board memory, printing, move checks, box completion |
| `bot.c/h` | the bot: safe lines, the safe line search, the endgame search |
| `input.c/h` | reads one move or a menu choice from the keyboard |
| `tests/` | input files used for testing and Valgrind, `botmatch.c` |
| `debug/` | GDB commands, Valgrind and GDB output, debugging notes |
| `screenshots/` | screenshots from the Alpine VM: game, build, Valgrind, GDB (Sprint 2 in `sprint2/`) |
| `alpine/setup.sh` | sets up the Alpine VM to start the game on boot |

## Debugging

    make valgrind   # runs the game under Valgrind on the files in tests/
    make gdb        # opens gdb with the breakpoints in debug/commands.gdb
    make gdb-bot    # same for the bot, with debug/bot_commands.gdb
    make match      # plays the bot against a greedy player 100 times

See `debug/notes.md`.

## Alpine VM

Install Alpine Linux in the VM (`setup-alpine`, then install to disk). Copy
this folder into the VM, then as root:

    sh alpine/setup.sh
    reboot

The script installs gcc, make, gdb and valgrind, builds the game, copies it to
`/usr/local/bin`, and replaces the login prompt on tty1 with the game in
`/etc/inittab`. After a reboot the game opens directly without a login. When
it exits, init starts it again. A normal login is still available on tty2
(Alt+F2).

If the VM window is a serial console instead of a normal screen, run
`sh alpine/setup.sh ttyAMA0` so the game starts there.

## Bot strategy (Sprint 2)

We used the ideas from Berlekamp's book *The Dots and Boxes Game*: a line is
**safe** if it does not give any box its third side. While safe lines are
left nobody has to give boxes away. When they run out, the board is made of
chains of boxes, and the player who has to move first must open a chain for
the other player. The player who takes a long chain can keep the last two
boxes for the opponent (double-dealing) and so stay in control until the end.

On each turn the bot does the first of these that applies:

1. **Endgame search.** When 22 lines or fewer are left, it searches every
   possible way the rest of the game can go (minimax) and plays the line
   that ends with the most boxes for it. The result for each set of drawn
   lines is stored in an array, so each position is worked out only once,
   and later turns read their answer from the same array. This search is
   what makes the bot give away boxes on purpose, keep the last two boxes
   of a chain for the human, or take a whole chain, whichever is best.
2. **Take a box** if a line completes one.
3. **Safe line.** If 24 safe lines or fewer are left, it searches for a safe
   line after which it will be the one to draw the last safe line, so the
   human is the first one forced to open a chain. Otherwise it picks a
   random safe line (`rand`, not seeded, so a game played the same way gives
   the same result, which makes the tests repeatable).
4. **Smallest gift.** If no line is safe, it draws the line that lets the
   human take the fewest boxes.

The bot only picks lines that are not drawn yet, and every bot move still
goes through `checkMove` before it is drawn.

Against a greedy player (takes boxes, plays safe lines, gives away as few
boxes as possible), the bot won 86, lost 8 and tied 6 of 100 games
(`debug/botmatch_results.txt`).

## Complexity

Let the board have R x C boxes (here 4 x 5).

- Checking a move (`checkMove`): O(1), only the two dots and one line are read.
- Checking if a move completes a box (`drawLine`, `claimBox`): O(1). A line
  touches at most two boxes and each box needs 4 lookups.
- Checking if the game is over (`isBoardFull`): O(1), we keep a count of
  claimed boxes instead of scanning the board.
- Printing the board: O(R x C).
- Creating and freeing the board: O(R x C) time and memory.

Bot (L = number of lines = (R + 1) x C + R x (C + 1) = 49, B = R x C = 20):

- Reading the board into a bit set of drawn lines: O(L).
- Counting the sides of a box, checking if a line closes a box or is safe:
  O(1), at most two boxes with four lines each.
- Taking a box or listing the safe lines: O(L).
- Smallest gift: for each of the L lines we simulate the human taking every
  box that becomes free. Each pass over the boxes is O(B) and there are at
  most B passes, so O(L x B^2) in the worst case.
- Safe line search (s safe lines left, s <= 24): every set of drawn safe
  lines is solved once and stored, so at most 2^s positions with s moves
  each: O(s x 2^s) time and 2^s bytes of memory (16 MB when s = 24).
  Without storing results it would be O(s!).
- Endgame search (k lines left when it starts, k <= 22): the same idea, at
  most 2^k positions with k moves each, O(k x 2^k) time and 2^k bytes
  (4 MB when k = 22). Plain minimax without the array is O(k!), about
  1.1 x 10^21 for k = 22. Later bot turns reuse the array, so they cost
  O(k) plus the positions not solved yet.
- In practice a whole game of bot moves takes about 0.2 s.

