# Pooyan

A one-player port of Konami's 1982 arcade game for the **PAL Commodore 64**. Ride the basket up and down the cliff, shoot the wolves' balloons and bring the piglets home.

[**Download the CRT**](release/pooyan.crt?raw=1) · [Player guide](release/PLAY.txt) · [SHA-256](release/SHA256SUMS) · [Build guide](docs/build.md)

<p>
  <img src="docs/title.png" width="49%" alt="Piglets line up beneath the Pooyan title and the C64 credits appear on the right">
  <img src="docs/game.png" width="49%" alt="Four wolves drop past the basket in round one">
</p>

## Play

Start the C64 with the **EasyFlash** cartridge attached. In VICE, choose a PAL C64 and attach `pooyan.crt` as a cartridge.

Plug a joystick into **port 2**. Let go of **Fire** on the title screen, then press it to start. For keyboard play, leave both joysticks centred and release their buttons.

| Action | Joystick | C64 keyboard |
| --- | --- | --- |
| Start | Fire | `F1` |
| Raise the basket | Up | `W` |
| Lower the basket | Down | `S` |
| Shoot an arrow or throw meat | Fire | `Space` |

## Watch the balloons

1. Aim just above a wolf's head. Its shield can stop an arrow, but a hit on the balloon sends the wolf tumbling.
2. Keep an eye on the ladders behind you. Wolves that reach the ground can climb back up and grab you as you pass.
3. When meat appears at the top of the rope, ride up to collect it. Wait until several wolves are in line, then press **Fire**. One throw can bring down the lot.

In the next round the wolves fly **up**. Stop them reaching the ledge where they can roll a boulder down on you. A bonus stage follows every second round.

You start with three lives. If you make the high-score table, enter three initials. Move up or down to pick a letter, centre the stick and press Fire. Scores stay in memory until you reset the C64.

## Build and test

`make verify` checks the supplied CRT. `make package` puts the cartridge, guide, checksums and license files in `build/pooyan-c64-pal.zip`. Neither command needs the compiler or the arcade data.

To rebuild the game, you need the separate set of eight files listed in [resources.json](resources.json). The [build guide](docs/build.md) covers Oscar64, the import and the tests.

The [program notes](docs/code.md) describe the C64 memory map, sprite multiplexer and differences from the arcade game.

## Credits

Original arcade game *Pooyan* designed by **[Tokuro Fujiwara](https://glitterberri.com/developer-interviews/tokuro-fujiwara/)**. Original game (C) Konami 1982.

[Oscar64](https://github.com/drmortalwombat/oscar64) by **drmortalwombat and contributors** compiles the game. The [license supplied with Oscar64](licenses/GPL-3.0.txt) is included in the player ZIP.

**VICE** provides `x64sc` for testing. **MAME** runs the arcade game for comparison. Both screenshots above come from the PAL cartridge running in VICE.

The [C64 credits](docs/title.png) appear beside the piglets on the title screen.

This port shares no code or graphics with the 1983 Commodore 64 version published by **Datasoft**, programmed by **Scott Spanburg** with graphics by **Kelly Day**.

## License

Our own code in this repository is available under the [MIT License](LICENSE). That covers the source, tools, tests and build files.

The license does not cover the Pooyan name, characters, graphics, sound or level data, including the copies on the cartridge and in the screenshots. Those belong to their owners. Original game (C) Konami 1982. This is a free fan-made port, not affiliated with or endorsed by Konami.

Oscar64 keeps its own license: [licenses/GPL-3.0.txt](licenses/GPL-3.0.txt).
