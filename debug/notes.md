# Debugging notes (Sprint 1)

We followed the approach from Lecture 7: compile with warnings first, then
Valgrind, then GDB for anything that still looks wrong.

## 1. Compiler warnings

The Makefile builds with `-Wall -Wextra -Werror -g`, so any warning stops the
build. We also built with `-O0`, `-O1`, `-O2` and `-O3` (gcc on Alpine and
clang on macOS):

    make clean && make CFLAGS="-Wall -Wextra -Werror -std=c11 -g -O3"

At `-O3`, gcc on Alpine gave:

    input.c:13: error: 'line' may be used uninitialized [-Werror=maybe-uninitialized]

`fgets` fills the buffer, so it was not a real read of garbage, but Alpine's
fortified `fgets` is declared as reading its buffer too. With `-Werror` this
stopped the build, so we initialize the buffer (`char line[LINE_SIZE] = "";`).
All levels build cleanly after that (commit "Fix -O3 build error").

## 2. Valgrind

The board is allocated with `malloc` (one array of row pointers per grid), so
Valgrind can check every access and every `free`. `make valgrind` runs the
game on three input files in `tests/`:

- `win_game.txt` full game where player A wins 13 to 7
- `tie_game.txt` full game that ends 10 to 10
- `bad_input.txt` letters, missing numbers, diagonal and out of range moves,
  a line drawn twice, then the input ends in the middle of the game

Result for all three, at every optimization level: 0 errors, 17 allocs and
17 frees, no leaks. Full logs: `valgrind_win_game.txt`, `valgrind_bad_input.txt`.

## 3. GDB

`make gdb` loads `commands.gdb`, which breaks in `drawLine` and in `claimBox`
only for box (0, 0), then runs the win game. We used it to check that:

- a horizontal line from (0,0) to (0,1) checks the box above (r = -1, skipped)
  and the box below (0,0)
- `print *board` shows the right sizes (rows = 4, cols = 5) and `claimed`
- with `break claimBox if r == 3 && c == 4` and `finish`, the box is only
  given once all four sides are set

Transcript: `gdb_session.txt`. Useful commands: `break`, `run < file`,
`next`, `step`, `print`, `backtrace`, `finish`, `watch board->claimed`.

# Debugging notes (Sprint 2, the bot)

Same order as Sprint 1: warnings, then Valgrind, then GDB.

## 1. Compiler warnings

`bot.c` builds cleanly with gcc on Alpine at `-O0`, `-O1`, `-O2`, `-O3` and
`-Os`, and with clang on macOS at `-O3`, all with `-Wall -Wextra -Werror`.

## 2. Valgrind

The bot allocates its own memory: the `Bot` struct, the list of lines left
when the endgame search starts, the array of search results, and a
temporary array for the safe line search (freed in the same function).
Two new input files were added:

- `bot_game.txt` a full game against the bot, the bot wins 12 to 8
- `bot_bad_input.txt` wrong menu choices (`abc`, `3`, `1 2`, an empty line),
  then bad moves against the bot, then the input ends in the middle

`make valgrind` now runs all five files. Result: 0 errors and no leaks on
all of them. The bot game frees all 26 blocks (about 2.7 MB, most of it the
search array). Logs: `valgrind_bot_game.txt`, `valgrind_bot_bad_input.txt`.

## 3. GDB

`make gdb-bot` loads `bot_commands.gdb`, which breaks in `startSearch` and
`searchMove` and runs the bot game. Session: `gdb_bot_session.txt`. We
checked that:

- `break safeMove if count <= 24` stops on the first turn where the bot
  searches the safe lines (21 of them) and `finish` shows the line it picked
- `startSearch` is called once, from `chooseMove`, when 19 lines are left,
  and `print bot->searchLines[0]@bot->searchCount` lists exactly those lines
- `finish` in `searchMove` returns line 31, the line from (1,0) to (2,0)
  that the game then prints, and `print searchValue(bot, drawn, 0)` gives 5,
  so the bot expects to end 5 boxes ahead from there

## 4. Things we found while testing

- **The bot seemed to skip a free box.** In the test games the bot sometimes
  left a box with three sides to the human. In the game in `bot_game.txt`
  the bot draws (3,0)-(4,0) and gives away two boxes instead of taking one:
  if it took the box it would have to take the second one too and then open
  the next chain itself. So these moves were on purpose. We still changed
  `searchMove` so that when taking the box is just as good as another line,
  it takes the box, because a person watching would think the bot missed it.
  The eight test games played the same after the change, so in all of them
  giving the boxes away was strictly better.
- **How far to search.** The search time and memory double with every
  extra line. Against the greedy player, searching the last 22 lines took
  about 0.2 s per game, 24 lines about 1 s and 26 lines about 10 s. We kept
  22 (an array of at most 4 MB).
- **The safe line search.** Over 300 games against the greedy player, random
  safe lines won 251 games and lost 28. With the safe line search up to 16
  lines it won 243 and lost 34, and up to 24 lines it won 262 and lost 19,
  so we use 24.

## 5. Bot against a greedy player

`make match` builds `tests/botmatch.c`, which plays the bot against a
greedy player (takes boxes, plays safe lines, gives away as few boxes as it
can, but never searches). They take turns starting. Over 100 games the bot
won 86, lost 8 and tied 6 (`botmatch_results.txt`). It also checks that every
bot move passes `checkMove`, and in all games it did.
