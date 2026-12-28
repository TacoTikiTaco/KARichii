# KARichii

KARichii is an unofficial version of the [Lichii](https://github.com/zortos293/Lichii) emulator with fixes for Kirby Air Riders. It is made by Taco with AI agents and is not run or supported by the Lichii team. Please don't send them bug reports about it; ask Taco.

The fixes are being offered to Lichii as pull requests, a few at a time. Once Lichii has them, you may not need KARichii any more. The [debug menu](#city-trial-debug-menu) is KARichii's own.

You need your own console, game, keys and firmware. None of them come with KARichii, and we can't help you get them.

## City Trial debug menu

*(newer than the first download, `karichii-85dd2ce`)*

Give yourself copy abilities, weapons and patches, drop any item and put down machines, with the controller, in the middle of a City Trial. It is made after the menu in Kirby Air Ride on the GameCube. It is **off** until you turn it on: right-click the game, choose **Game settings** (Ctrl+E), and switch on **City Trial debug menu** under Kirby Air Riders. Do that before you start the game; after that you can switch it off and on during a match.

| Press | What happens |
|---|---|
| D-pad Down | next page (yourself, items, menu away) |
| hold L or ZL + D-pad Left / Right | choose the tool: ability, stat, weapon, machine |
| hold L or ZL + D-pad Down / Up | choose the value |
| hold L or ZL + A | do it |
| hold L or ZL + B | the other way: one patch less, or drop the item ahead of you |

- A new ability or weapon takes the place of what you hold at once. NONE makes Kirby spit a star.
- When you give yourself a patch or take one away, the game shows its own icon, name and arrow for it. Only less max HP shows nothing, because the game has no item for that.
- Kirby (or whoever you play) has to sit on a machine. On foot the menu says NOT NOW.
- Only in an offline City Trial, only for player 1, only with game version 1.3.3. While the setting is off, nothing in the game is changed.
- The text is drawn over the picture, so screenshots taken by the emulator don't show it.

## What is fixed

**Crashes and hangs**
- NVIDIA cards: races and City Trial no longer end in a graphics driver crash. (in Lichii since December 27: [#3876](https://github.com/zortos293/Lichii/pull/3876))
- With unbuilt shaders set to "Wait", the first matches no longer break while shaders are being built. ([#4189](https://github.com/zortos293/Lichii/pull/4189))
- The Replay page opens instead of loading for ever. ([#4162](https://github.com/zortos293/Lichii/pull/4162))
- The amiibo page in Extras comes back when no figure reader is there (command-line version).

**Pictures**
- The cards of the main menu and My Machine no longer turn black or empty. (in Lichii since December 27: [#3878](https://github.com/zortos293/Lichii/pull/3878))
- The list of lessons no longer comes up empty. (in Lichii since December 25: [#3893](https://github.com/zortos293/Lichii/pull/3893))
- 17 of the game's 27,540 shader programs were refused, so whatever they draw was left out. None is refused any more.
- The first letter of a text is no longer drawn twice.
- Direction buttons and sticks have their signs instead of empty boxes when no firmware is installed.

**Other**
- Matches are saved for Collection > Replay and can be watched.
- "Precompile All Shaders" prepares this game's effects properly. That takes a while once (about 18 minutes here) and removes most of the stops in the first matches.

**Amiibo** (newer than the first download, `karichii-85dd2ce`)
- The amiibo page in Extras works with amiibo files. The game used to stop there with error 2115-0080. When the game asks for a figure, choose the file with Emulation > Load/Remove Amiibo (F2).
- The game saves to the file with the figure's own ID, as it does on a real figure. The ID used to be wrong for some kinds of file.
- Figures of some other series are no longer taken for cards, and cards no longer for figures.

## What does not work

- Saving a replay as a movie. The game shows an error and goes on.
- City Trial does not reach a steady 60 frames a second.

## What was tested

Kirby Air Riders 1.3.3 on Windows 11 with one graphics card, an NVIDIA RTX 5070 Ti (driver 617.42):

| Mode | Frames a second |
|---|---|
| Air Ride race | 58 to 59 |
| City Trial | 51 to 56 |
| Stadiums | 54 to 59 |

Also played: Top Ride, Road Trip and the menus. The menu cards were checked with graphics memory limited to 8 GB as well.

These frame rates are from before the newest Lichii was merged in on December 27. Since then a City Trial with its stadium, the menus on the way there and the debug menu were played again without a fault, the other modes not yet. The frame rates were not measured again.

The debug menu: every page and button, all 17 abilities, all 18 weapons, all 153 items and every machine on its list, without a crash. Patches: 50 of 50 presses counted, 30 of them at about 70 mph (112 km/h). Abilities, weapons and the star were given to 19 of the 21 riders and arrived; one star in 80 came only at the second try. Chef Kawasaki and Knuckle Joe did not take part. With the setting off, the code of the game stays as it is.

Amiibo were tested with homemade files only: Figure Players are accepted, race, gain levels, learn and are saved (the races in the command-line version).

Not tested: amiibo files made from a real figure, amiibo saves from a console, AMD and Intel cards, other NVIDIA cards, Linux, macOS, Android, online play, and other games.

## What else is different from Lichii

- Its own icon, a Compact Star drawn by Taco, its own name and its own folder for settings and saves (`karichii`), so both can be on one PC. Lichii's data is only ever copied.
- It does not look for updates by itself. New versions appear on the [`karichii` branch](https://github.com/TacoTikiTaco/KARichii/tree/karichii).
- Lichii's Mod Store and its compatibility site are open to other builds. Both work, and a report says it comes from KARichii.
- Bug reports are not sent to Lichii; a report is only saved on your PC. Pictures for the game list are not fetched unless you switch that on.
- It is built without FlyHigh frame generation and without Discord status.

## Working on it

- The branch is `karichii`: Lichii's `nx2` branch (last merged on December 27, 2026, `a9438b8`), the fixes, and the changes listed above. The fixes also have a branch each, such as `nvidia-merge-leftover`; those belong to the pull requests to Lichii and stay as they are.
- A fix of your own: open a pull request against `karichii`, one fix at a time. If it helps other games too, offer it to Lichii as well.
- New Lichii versions come in as a merge: `git fetch https://github.com/zortos293/Lichii nx2`, then `git merge FETCH_HEAD`. A fix that Lichii has taken over usually merges without any work.
- To keep those merges easy, leave Lichii's names in the source alone. `src/lichii/util/brand_translator.h` changes the name in the texts the program shows. A text that means Lichii itself must not go through `tr()`.
- Say what you tested in the game, and keep that apart from what only builds. Never add or pass on anything that comes from a game: no dumps, shaders, shader caches, saves, keys or firmware.

## Credits

- Icon: Taco.
- FUKKO by Vortex727 (https://github.com/Vortex727/FUKKO) and VTX-HLE by Vortex727 (https://github.com/Vortex727/FUKKO), which are part of Lichii: see [vtx-hle/NOTICE](../vtx-hle/NOTICE).
- Button signs: Kenney, "Input Prompts" 1.5a, https://kenney.nl/assets/input-prompts, Creative Commons Zero (CC0 1.0).
- Everything KARichii is built on: see the [README](https://github.com/TacoTikiTaco/KARichii/blob/karichii/README.md).

## Licence

GPL-3.0-or-later, like Lichii. The source is the `karichii` branch. If you pass on a program you built, pass on its source too.
