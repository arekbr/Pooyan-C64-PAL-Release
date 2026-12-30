# Inside Pooyan

## Follow an arrow

Start with [wejscie.c](../src/c64/wejscie.c). Pressing Fire on joystick 2 clears bit 4 of the arcade input port. The [basket and arrow routines](../src/logic/m13_mama_winda_pociski.c) use two shot slots. The [collision routines](../src/logic/m25_kolizje_pociskow.c) read their positions at `$8848` and `$884C`. If a balloon bursts, the [wolf and balloon state machines](../src/logic/m20_wilki_balony.c) take it from there.

Those addresses refer to the arcade board. On the C64 you can watch the same two shots at `$1148` and `$114C`. The game keeps the original addresses in its tables and adds `$8900` with 16-bit wrap when accessing RAM. Only the high byte changes.

[procedury.h](../src/logic/procedury.h) lists the routines by module with their Z80 addresses and register arguments. The source keeps the Polish names. Look for `wilk` for a wolf, `balon` for a balloon, `strzala` for an arrow and `mieso` for meat.

## One PAL frame

[petla.c](../src/c64/petla.c) reads the controls, calls `nmi_obsluga` and drains the event queue. The queue holds 32 command and argument pairs. An empty queue gives the game a chance to blink the player label.

The arcade game runs at about 60.6 ticks per second. The C64 normally runs one tick per PAL frame, about 50.1 per second. At raster line 251 the interrupt takes the next sprite plan and plays the sound. If the plan is late, the interrupt displays the last complete one again. The main loop can catch up by running up to three ticks without drawing.

## Memory

| C64 address | Contents |
| --- | --- |
| `$0200–$0313`, `$031A–$03FF` | Background workspace around the KERNAL vectors |
| `$0400–$07FF` | Oscar64 software stack |
| `$0800–$08FF` | Startup code |
| `$0900–$10FF` | Arcade colour and video RAM |
| `$1100–$1DFF` | Game state, buffers and tables. The background uses the gap at `$1A00–$1CFF` |
| `$1E00–$7FFF` | Resident code, data and workspace |
| `$8000–$BFFF` | EasyFlash window during play |
| `$C000–$C3FF` | Screen and eight sprite pointers |
| `$C400–$C7FF` | More background workspace |
| `$C800–$CFFF` | Character set |
| `$D800–$DBFF` | VIC-II colour RAM |
| `$E000–$F9BF` | 103 sprite images in RAM under the KERNAL |

The 24 object records are a special case. On the arcade board, each takes 24 consecutive bytes. On the C64, `f_ob[field][slot]` keeps the same field of all 24 objects together. Use [pamiec.h](../src/logic/pamiec.h) for access and [ram.h](../src/logic/ram.h) to look up a named address.

## Cartridge

[main.c](../src/main.c) defines the sections. Bank 0 starts the game and supplies the resident program. The [bank list](../src/c64/banki.tsv) assigns the logic modules. A zero in that list means the module runs in RAM.

| Bank | Contents |
| --- | --- |
| 1 | Player, events, rounds and scoring |
| 2 | Wolves, balloons, collisions and the first bonus |
| 3 | Attract mode, intermissions, second bonus and initials |
| 4 | Sprite planner and images |
| 5 | Playfield, score panel and title credits |
| 6 | Background setup, font and stored character patterns |
| 7 | Tile conversion and colour tables |
| 8 | SID player, music and effects |

Calls between banks go through RAM. [banks.py](../tools/banks.py) writes the wrappers for the logic. [banki.c](../src/c64/banki.c) handles graphics and sound. Always update `bank_biezacy` before writing `$DE00`. If the sound interrupt arrives between the two stores, it will restore the bank the main program is about to select.

## Drawing the screen

The arcade screen is rotated. [tlo.c](../src/c64/tlo.c) fits 29 rows into 25 by skipping four rows. The sprite lookup tables in `assets/geometry.h` follow the same layout so the basket stays on the rope. The playfield takes 28 columns. The score panel uses the remaining twelve.

The `assets` files come from the [resource archive](build.md#resources). Each tile in `tiles.inc` takes 32 bytes, two pixels per byte. `tiles.h` holds the row maps, palettes and 946 ready-made character patterns. A tile and its attributes share one character wherever they appear. The rope and winch get priority so the lift can move while the rest of the scenery catches up.

[sprajty_gry.c](../src/c64/sprajty_gry.c) sorts the 24 slots by height and schedules the eight VIC-II sprites. It keeps three plans. The raster interrupt reads one, a second can wait for the next frame and the game can write the third. The images in `assets/sprites.h` use the top 16 lines of each 21-line sprite. Registers can change at Y + 17. The next image must start at least 21 lines below the last one.

Watch the title parade. Six piglets, six balloons and two big figures share one strip of screen. Each marching piglet shares a sprite with its balloon. When they stop, the two big figures become background characters and the piglets pair up, leaving room for the balloons to fly away.

## Sound

The game sends commands to [dzwiek.c](../src/c64/dzwiek.c). Six sound slots share the SID's three voices. Effects take voices 3 and 2 first so the melody can continue on voice 1. `assets/sound.h` holds pitch, envelope and effect tables. The music streams are in `assets/tunes.inc`.

## Differences in the game logic

The cartridge runs in Free Play with one player, an upright screen and three lives. Coin counters and screen rotation are inactive. The C64 also spaces out crowded groups of wolves to keep the basket visible.

| Arcade address | C64 behaviour |
| --- | --- |
| `$0F76` | Queue the tune once before starting its channels. |
| `$198E` | Use the cliff alarm flag at `$8D68` even when the basket has been hit. |
| `$1A45` | Clear `$8904` after the bonus and leave the colour at `$8104` alone. |
| `$3145` | Adjust the four wolf pointers starting at `$8920`. |
| `$6133` | Reload the second arrow's position after hitting a balloon with no wolf. |
| `$615B` | Stop after five balloons, before the first enemy shot. |
| `$61B4` | Search all six wolf slots. |
| `$6368`, `$6404` | Ignore old coordinates once a shot has been spent. |

[Build and test](build.md) · [Back to Pooyan](../README.md)
