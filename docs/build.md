# Building Pooyan

To play, attach [pooyan.crt](../release/pooyan.crt?raw=1) to a PAL C64 in VICE. See the [player guide](../release/PLAY.txt) for controls.

## Tools

The cartridge builds on Linux with GNU Make 4.3 or later, Python 3.9 or later and [Oscar64 1.32.273](https://github.com/drmortalwombat/oscar64/commit/4a19987a3cf788f2b5ce98464396f944e795867e). Use the compiler and runtime from the same commit to reproduce the supplied image. The tests also need a C99 compiler. The emulator test uses `x64sc` from VICE 3.10.

The build uses the Python standard library.

## Resources

The [resource manifest](../resources.json) lists eight files with their sizes and SHA-256 digests. The graphics, music, sound tables and level data come in a separate archive. Neither that archive nor the arcade ROMs are included here. The playable CRT and screenshots are already in the checkout.

```sh
python3 tools/resources.py /path/to/Pooyan-C64-resources.zip
```

The importer checks the whole archive before writing anything to `assets/`. It refuses to replace a file with different contents. Run `make resources` to check an existing import.

## Oscar64

If you already have Oscar64, set `OSCAR` to the directory containing `bin/oscar64` and `include/`. The Makefile checks `$HOME/opt/oscar64` and then the compiler on your path if you leave `OSCAR` unset.

To build the compiler in a separate directory, use Git, CMake, a C++17 compiler and the X11 development files. On Linux, run these commands from the game directory.

```sh
sdk=$(mktemp -d)
git init -q "$sdk/src"
git -C "$sdk/src" fetch --depth 1 https://github.com/drmortalwombat/oscar64.git 4a19987a3cf788f2b5ce98464396f944e795867e
git -C "$sdk/src" checkout --detach FETCH_HEAD
export OSCAR="$sdk/prefix"
cmake -S "$sdk/src" -B "$sdk/out" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$OSCAR"
cmake --build "$sdk/out" -j 3
cmake --install "$sdk/out"
```

This puts the compiler in a temporary directory for the current session. For a permanent installation, set `OSCAR` to an empty directory of your choice before running CMake.

## Cartridge

```sh
make
x64sc -pal +easyflashcrtwrite -cartcrt build/pooyan.crt
```

The build places the EasyFlash image, assembly listing, symbols and memory map in `build/`. The [bank list](../src/c64/banki.tsv) determines which functions need calls through RAM. The build checks these calls and the memory map before it finishes.

The release uses `-O1 -Oi -Oa`. Keep those options when comparing builds. Run `make clean` before changing compilers. It removes only `build/`.

Oscar64 writes both EXROM and GAME as zero in the CRT header. `cartconv -f` reports an EXROM warning for this image. The CRT contains nine banks in 18 CHIP packets. VICE 3.10 can also report `EAPI not found`. The game boots directly and never writes to the flash.

## Checks

| Command | What it checks |
| --- | --- |
| `make test` | Game logic, tables, sound, sprite plans and the 6502 listing |
| `make check` | All the above, the [release checksums](../release/SHA256SUMS) and a byte-for-byte comparison of the two cartridges |
| `make smoke` | A cold start and a reset in VICE, followed by the same moves with a joystick in port 2 |
| `make verify` | The [release checksums](../release/SHA256SUMS). Works without the compiler or resources |
| `make package` | Runs the same check, writes the player ZIP and reads every file back. Works without the compiler or resources |

The table test reads 9,317 bytes in 104 ranges by address and by pointer. The sound test checks the SID writes on the host and in the Oscar64 emulator. A Python model checks 400 sprite plans. The tests also try a skipped byte, an extra SID write, a shifted sprite and nine faults in copies of the cartridge, memory map and listing.

Use `make smoke VICE=/path/to/x64sc` to select a particular emulator. The test uses a temporary copy of the CRT and the VICE binary monitor on localhost. It checks the title credits, starts with three lives, takes the meat, lowers the basket and throws it. The log is in `build/vice.log`.

After editing the game, use `make test` and `make smoke`. The comparison in `make check` will fail if the edit changes the cartridge.

## Player ZIP

`make package` writes `build/pooyan-c64-pal.zip` with `pooyan.crt`, `PLAY.txt`, the [project license](../LICENSE), the [Oscar64 license](../licenses/GPL-3.0.txt) and checksums for those four files. To check a copy after unpacking it, run `sha256sum -c SHA256SUMS` in that directory.

[Program notes](code.md) · [Back to Pooyan](../README.md)
