# Buddy

A ghost buddy to poke on the Shanling Q2, for [Q2 Pod](https://github.com/DiamondBond/q2-pod).
Install it from **System settings → App Store** and it shows up in **Library → Games**.

The [mini-guide](https://github.com/DiamondBond/q2-fidget/raw/main/docs/guide/Buddy-Mini-Guide.pdf) (PDF)
shows how to use it, and how to paint your own buddy step by step.

After Q2 Pod moves Buddy, use `.q2/apps/fidget/` for the files listed under `.fidget/` below.
Boot logos, themes and Home pictures then use `.q2/` in place of `Q2Pod/`.

| To | Do this |
| --- | --- |
| Make it giggle | Tap its tummy |
| Boop it | Tap its face |
| Pet it | Hold a finger on it |
| Pick it up and fling it | Drag it, then let go |
| Annoy it | Tap it five times quickly |
| Make it dizzy | Spin the wheel fast |
| Make it say boo | Press Centre |
| Change its colour, turn on Tamagotchi, or quit | Press Return for the menu |
| Pick a pet | Press Return for the menu, then the Pet row: Auto, Kasper (the ghost), Frosty or Custom |
| Make it your own | Paint a `buddy.png` (see [Your own buddy](#your-own-buddy)) |
| Pick a buddy, boot logo and lock screen | Press Return for the menu, then Buddy Sets (see [Buddy Sets](#buddy-sets)) |

The menu looks like the pop-ups of Q2 Pod's own games in your theme, Minimal, Modern or Classic, Light Mode
too (Q2 Pod 1.8.1 or later; earlier, Buddy's own dark box in its colour).

Play/Pause and the side buttons keep controlling the music. Leave it alone and it dozes off; after two
minutes without a touch it closes, unless Smart Awake is on (System settings → Display →
Controls), which keeps it open and the screen lit. Hold Return to close it at once.

## Tamagotchi

Turn on **Tamagotchi** in the menu and you raise your buddy from an egg. Hatched, it grows from Baby to
Child after an hour, to Teen after a day and to Adult after three. It lives in real time, closed or open;
turn Tamagotchi off to stop its clock, and the toy above is back until you turn it on again.

The wheel moves along the icons, and Centre or a tap uses one. An icon that pulses pink, with a **!** over
your buddy, is something it needs. You can still pet it, and poke it for fun; a pet is worth a heart of Fun,
once every ten minutes. Centre doesn't say boo here.

| Icon | Does this |
| --- | --- |
| Bowl | Meal: a heart of Food, and a little weight. It refuses when full |
| Sweet | Snack: a heart of Fun, and more weight. Too heavy and it can get sick |
| Ball | The game: guess which way it turns, with the wheel or a tap on that side. Win three of five for a heart of Fun; either way it loses a little weight |
| Bulb | Lights: when it's tired, put it to bed. It sleeps faster in the dark, and if you wake it early it sulks |
| Cross | Medicine: two doses when it looks green |
| Broom | Clean up. Left lying around, the mess can make it sick |
| ! | Scold: when it pulls a face and refuses food or the game for no reason. That builds discipline; scolding it otherwise only hurts its feelings |
| Bars | Its age, weight, discipline and which egg this is |

A need left unanswered for an hour is one care mistake. An Adult raised with at most one
mistake and 50% discipline wears a halo; one with five or more grows horns. Starving or sick for about three
days awake, it floats away, and Centre brings the next egg.

## Buddy Sets

The menu's **Buddy Sets** row opens a page with nine buddies to pick from. Turn **Buddy Sets** on first, then:

| Row | Writes |
| --- | --- |
| Select Buddy | The buddy's sheet as `.fidget/buddy.png`, and **Pet: Custom** shows it |
| Set Boot Logo | The buddy's boot logo as `Q2Pod/boot/boot-logo.jpg` on the card |
| Set Lock Screen | The buddy's lock screen as `lockscreenimage/buddy-lockscreen.jpg` on the card |
| Set Theme | The buddy's theme as `Q2Pod/themes/buddy-theme/theme.txt` and its Home picture as `Q2Pod/images/art01.jpg` on the card |

The first time, your own `buddy.png` is kept as `.fidget/buddy-own.png`, your own boot logo as
`Q2Pod/boot/boot-logo-own.jpg` and your own Home picture as `Q2Pod/images/art01-own.jpg`. Only that first one is
kept: a `buddy.png` you paint later is replaced by the next pick. Nothing in `lockscreenimage` is ever deleted: the
Q2 takes 5 lock screens, so with 5 of yours already there, remove one first.

Turning a switch Off only stops later copies; the picture stays where it is. To get yours back, delete the
picture, or rename the `-own` file back. The boot logo shows from the next power-on after the card is mounted. The
lock screen needs a one-time pick in Settings > System > Display > Lock Screen, at Custom Lock Screen. The theme
needs a pick in Settings > System > Display > Appearance > Theme, at Buddy Theme. The Q2 keeps the theme it
picked: after you change the buddy, pick another theme, then Buddy Theme again. To remove it, pick another theme
and delete `Q2Pod/themes/buddy-theme`.

With Buddy Sets on and **Pet: Custom** showing, the pet's poop, meal and snack are drawn from
`.fidget/collection/Poop.png`, `Meal.png` and `Snack.png`.

## Your own buddy

Paint your own and Buddy shows it instead of the ghost: save it as `buddy.png` in the `.fidget` folder on the
microSD card, beside `q2-fidget`, then open Buddy and pick **Pet: Custom** in the menu. (`.fidget` is hidden
on a Mac; Cmd+Shift+. in Finder shows it.) Updates keep it, and [Buddy Sets](#buddy-sets) keeps it as `buddy-own.png`
before it writes its own; App Store → Remove deletes it with the folder.
Frosty is a snowman Buddy draws itself, shown by **Pet: Frosty**, or by **Pet: Auto** in December to
February by the UTC date. That is the northern winter, so south of the equator pick **Pet: Kasper** to
keep the ghost all year.

![The template's 14 cells, numbered](buddy-guide.png)

Start from [buddy-template.png](buddy-template.png), the ghost itself: **1344 x 384**, a PNG, not interlaced,
at 8 bits a channel (grey or indexed may use fewer), 7 x 2 cells of 192 px in the order above.
Each cell's point (96, 112) is your buddy's middle, where it floats, turns and squashes. Clear pixels are
see-through and soft edges blend. Baby to Adult are the same cells, smaller.

| Cell | Shows when |
| --- | --- |
| 1 Normal | Most of the time |
| 2 Blink | For a moment, every few seconds |
| 3 Happy | Giggling, booped, let go after a fling, fed |
| 4 Petted | While you pet it |
| 5 Surprised | Picked up, just booped, woken |
| 6 Annoyed | Annoyed, refusing or scolded, and acting up in Tamagotchi |
| 7 Boo | Saying boo |
| 8 Dizzy | Dizzy |
| 9 Asleep | Dozing, or in bed |
| 10 Sad | Hungry or bored, in Tamagotchi |
| 11 Sick | Sick, in Tamagotchi; Buddy tints it green |
| 12 Egg | Before it hatches |
| 13 Halo | Over an Adult raised with care, on its face's cell |
| 14 Horns | Over an Adult raised with five or more mistakes |

It hops, squashes, tilts and flies as the ghost does, but has no waving arms, rippling hem or eyes that follow
your finger, and no glow unless you paint one. A tap above its middle boops it; lower down, it giggles. Colour
recolours the sparkles (and the menu, before Q2 Pod 1.8.1), not your painting. A file Buddy can't use leaves the ghost, with a line at the
top saying why.

## How it runs

Q2 Pod lists a card app whose `q2app` says `game=1` in Games instead of Streaming. A Games row
runs `/mnt/mmc/.fidget/q2-fidget` over the whole screen while the Q2's own UI waits, and sends it
input as text datagrams on `/tmp/q2-fidget.input.sock`:

| Datagram | Means |
| --- | --- |
| `t d X Y`, `t m X Y`, `t u X Y` | touch down, move, up, in the 375 x 320 view |
| `k d CODE`, `k u CODE` | a key down, up: Return 170, Centre 218 |
| `w N` | the wheel's raw travel, 200 a turn, rising anticlockwise |

The program is one C file with no libraries: it makes its own syscalls and draws on `/dev/fb0`
(320 x 375, the view turned clockwise, two pages). `.fidget/state` keeps a digit each for its colour,
Tamagotchi and the Pet row, and `.fidget/pet` the Tamagotchi pet with the time it was saved, so the next
start plays through the minutes since by the Q2's clock. It reads `.fidget/buddy.png` when
**Pet: Custom** is shown, with its own PNG decoder.

## Building

`./build.sh` makes `dist/fidget.zip` (needs `clang` and `ld.lld`). `./preview.sh` renders a
scripted session on the PC to `preview.mp4` and `preview.gif`, and `./preview.sh 0 pet` one in Tamagotchi
mode; a third argument, a PNG, previews it as `buddy.png`, and `BUDDY_PET=2` previews Frosty.
`./template.sh` renders `buddy-template.png` and
`buddy-guide.png` from the ghost (needs `ffmpeg` with `drawtext`): run it after changing how the ghost looks.
`cc -DHOST fidget.c -o /tmp/buddy && /tmp/buddy check`, run here, tests the pet's rules and the PNG decoder,
on `buddy-template.png`; build it with
`-fsanitize=address,undefined` to see that a damaged file never reads or writes astray. `tools/font.py`
regenerates `font.h` (needs Pillow). `docs/guide/build.py` rebuilds the mini-guide's PDF (needs Chromium and
`pdftotext`).

The program, its folder and this repo keep the name `q2-fidget`: the App Store takes an app's folder from its
repo's name, and a new one would leave existing installs behind.

The menu's font is Liberation Sans Bold, under the SIL Open Font License 1.1.

The Buddy Sets art is by [rafaelxaugusto](https://github.com/rafaelxaugusto), made with Copilot's image generation
and edited in Photoshop. `Poop.png`, `Meal.png`, `Snack.png` and a few of the buddies' accessories (a flame, beads,
wings, a bow, a scarf and a sweat drop) are from Microsoft's [Fluent Emoji](https://github.com/microsoft/fluentui-emoji),
some reworked: Copyright (c) Microsoft Corporation, under the MIT License.
