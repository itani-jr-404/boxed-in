# Screenshots (Alpine Linux VM)

## Sprint 1 (UTM)

| File | What it shows |
| --- | --- |
| `01_boot_into_game.png` | The VM boots straight into the game, no login |
| `02_moves_and_box.png` | Moves on the board; B closes a box, scores and plays again |
| `03_invalid_moves.png` | Out of range, not adjacent, already drawn and non-numeric input are rejected |
| `04_alpine_version.png` | `cat /etc/os-release` and `uname -m`: Alpine 3.24.4, aarch64 |
| `05_compile.png` | `make clean` and `make` with `-Wall -Wextra -Werror`, no warnings |
| `06_full_game_winner.png` | A full game from `tests/win_game.txt`, A wins 13 to 7 |
| `07_valgrind_win_game.png` | Valgrind on a full game: 17 allocs, 17 frees, 0 errors |
| `08_valgrind_bad_input.png` | Valgrind on bad input ending mid-game: no leaks, 0 errors |
| `09_gdb_breakpoint.png` | GDB: breakpoint in `drawLine`, `info args`, `print *board`, `backtrace` |
| `10_gdb_box_claimed.png` | GDB: conditional breakpoint where box (0,0) is awarded, `finish` returns 1 |
| `11_autostart_inittab.png` | `/etc/inittab`: tty1 runs the game instead of a login prompt |

## Sprint 2 (`sprint2/`)

Taken in the same Alpine VM disk, booted with QEMU, after cloning the repo on
tty2 and installing the new build.

| File | What it shows |
| --- | --- |
| `01_boot_into_menu.png` | After a reboot the VM opens straight into the new menu, no login |
| `02_bot_replies.png` | Playing against the bot on tty1: every bot move is printed with the scores and the board |
| `03_invalid_moves.png` | Against the bot: text, out of range, not adjacent and already drawn moves are rejected |
| `04_invalid_menu_choice.png` | The menu rejects `abc`, `3`, `1 2` and an empty line |
| `05_compile.png` | `make clean && make` builds the five files, including `bot.c`, with no warnings |
| `06_bot_wins.png` | The end of `tests/bot_game.txt`: the bot wins 12 to 8 |
| `07_bot_gives_two_boxes.png` | The bot draws (3,0)-(4,0) and gives away two boxes instead of taking one, so it keeps control |
| `08_valgrind_bot_game.png` | Valgrind on a full bot game: 26 allocs, 26 frees, 0 errors |
| `09_valgrind_bot_bad_input.png` | Valgrind on bad input against the bot, ending mid-game: no leaks, 0 errors |
| `10_make_valgrind_all.png` | `make valgrind` on all five test files: 0 errors on each |
| `11_gdb_start_search.png` | GDB: `startSearch` is called from `chooseMove` with 19 lines left, `print` of those lines |
| `12_gdb_search_move.png` | GDB: `searchMove` returns line 31 and `searchValue` says the bot ends 5 boxes ahead |
| `13_gdb_safe_move.png` | GDB: conditional breakpoint `safeMove if count <= 24`, `info args`, `finish` |
| `14_botmatch.png` | `make match`: against a greedy player the bot wins 86, loses 8, ties 6 of 100 games |
| `15_alpine_and_git.png` | Alpine 3.24.4 on aarch64 and the Sprint 2 commits in the cloned repo |
| `16_install_and_autostart.png` | The new build copied to `/usr/local/bin`, and tty1 still runs the game in `/etc/inittab` |

## Sprint 3 (`sprint3/`)

Two Alpine VMs, `machine-a` (10.0.0.1, hosts, player A) and `machine-b`
(10.0.0.2, joins, player B), booted with QEMU from the same disk and joined
by a virtual network. Both cloned the repo and installed the new build.

| File | What it shows |
| --- | --- |
| `01_two_vms_ping.png` | machine-b reaches machine-a: eth1 is 10.0.0.2 and `ping 10.0.0.1` answers |
| `02_build_on_machine_a.png` | `git pull`, `make clean && make` with `net.c` and `-pthread`, no warnings |
| `03_host_waiting.png` | machine-a: menu `3`, host, waiting for player B on port 5000 |
| `04_join_connected.png` | machine-b: menu `3`, join, types 10.0.0.1, connected, waits for A |
| `05_host_after_join.png` | machine-a: "Player B joined from 10.0.0.2.", A's turn |
| `06_first_moves_machine_a.png` | machine-a after the first moves: B's move arrives over the network |
| `07_first_moves_machine_b.png` | machine-b: A's move arrives, B plays 0 1 0 2, waits again |
| `08_game_over_machine_a.png` | End of the full game on machine-a: A wins 13 to 7, "You win!" |
| `09_game_over_machine_b.png` | The same end on machine-b: "You lose." |
| `10_drd_machine_a.png` | DRD (thread error checker) on the host during a game: 0 errors |
| `11_drd_machine_b.png` | DRD on the joining player at the same time: 0 errors |
| `12_valgrind_machine_a.png` | Valgrind memcheck on the host: no leaks, 0 errors |
| `13_valgrind_machine_b.png` | Valgrind memcheck on the joining player: 18 allocs, 18 frees, 0 errors |
| `14_gdb_two_threads.png` | GDB: the reader thread stops in `storeMove` with B's move `{0, 1, 0, 2}`, `info threads`, and the main thread waiting in `waitMove` |
| `15_gdb_shared_slot.png` | GDB: after `finish`, `print *net` shows `hasMove = 1` and the move in the slot |
| `16_other_player_left.png` | The host quits GDB mid-game and machine-b prints "The other player left the game." |
