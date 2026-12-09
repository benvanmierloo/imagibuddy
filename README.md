# ImagiBuddy

<a href="https://www.buymeacoffee.com/benvanmierloo"><img src="https://img.shields.io/badge/Buy%20me%20a%20coffee-ffdd00?logo=buymeacoffee&logoColor=black" alt="Buy me a coffee"></a>

<p>
<img src="docs/screens/home.png" width="32%" alt="Oreo the panda at home in a fully grown grove, with a treehouse, swing, pond and flowers">
<img src="docs/screens/gift.png" width="32%" alt="Oreo grown up, wearing a tiara">
<img src="docs/screens/catch.png" width="32%" alt="The Catch game">
</p>

A kind, Tamagotchi-style digital pet for a child, on a 2.8" ESP32 touchscreen board that costs about €20. It hatches from an egg, grows up over a week, goes to school while the child does, and **never dies**. Good care makes its garden grow. Seven animals ship, each with its own world, and the child can switch between them.

Everything on screen is in Dutch (the default) and English. A grown-up sets it up from a phone. It started as a fork of Elliot Boney's [Giraffegotchi](https://github.com/elliotboney/giraffegotchi) ([what changed](#credits)).

## How it works

```mermaid
flowchart LR
  N[A need runs low] --> C[Care in the room that helps] --> S[One star] --> D[Six stars: a good day] --> G[The grove grows]
  C -. shapes .-> Y[Its grown-up style]
```

### Care

Four meters (food, drink, fun, clean) run down while the pet is awake. Its thought bubble shows what it wishes for; tap the bubble or a meter and you go to the room that helps. Each room has its own buttons: meals and snacks in the Kitchen, a sponge bath and medicine in the Bathroom, bedtime and books in the Bedroom, games in the Games corner.

<table>
<tr>
<td align="center"><img src="docs/screens/wish.png" width="240"><br>It wishes for a drink</td>
<td align="center"><img src="docs/screens/room_kitchen.png" width="240"><br>Kitchen</td>
<td align="center"><img src="docs/screens/bath.png" width="240"><br>A sponge bath</td>
</tr>
<tr>
<td align="center"><img src="docs/screens/room_bedroom.png" width="240"><br>Bedroom</td>
<td align="center"><img src="docs/screens/room_bathroom.png" width="240"><br>Bathroom</td>
<td align="center"><img src="docs/screens/room_games.png" width="240"><br>Games corner</td>
</tr>
</table>

### The grove grows

Care that meets a real need earns a star, plus one for tucking it in at night. Each kind of care counts once an hour, so a good day means coming back more than once. Six stars make a **good-care day**. Good days add flowers, then a pond (3 days), a swing (5) and a treehouse (8). Missed days just don't count; nothing is ever taken away.

<table>
<tr>
<td align="center"><img src="docs/screens/grove_day0.png" width="240"><br>A new grove, one star today</td>
<td align="center"><img src="docs/screens/grove_day3.png" width="240"><br>Three good days: a pond</td>
<td align="center"><img src="docs/screens/grove_night.png" width="240"><br>Eight good days, at night</td>
</tr>
</table>

### Growing up

The child taps the egg until it hatches, then names the baby. Over about a week it grows from baby to kid, teen and grown-up, with a party and a gift at each step. How it was cared for decides its grown-up style: bath time makes it sparkly (a tiara), play makes it sporty, bedtime stories make it a sleepyhead, and snacks make it a foodie. Teens already hint at theirs.

<table>
<tr>
<td align="center"><img src="docs/screens/egg.png" width="240"><br>"Tap me to keep me warm!"</td>
<td align="center"><img src="docs/screens/namepad.png" width="240"><br>Name the baby</td>
<td align="center"><img src="docs/screens/style.png" width="240"><br>Grown up: "Oreo loves snacks!"</td>
</tr>
</table>

### Kind rules

Neglect makes the pet sick, never dead: medicine or a little care makes it better. After a whole day sick it goes to stay at grandma's, and it comes back when the child taps HOME, with every need at least half full. Skipping bedtime only makes it a little grumpy in the morning. There are no coins, shops or currency.

<table>
<tr>
<td align="center"><img src="docs/screens/sick.png" width="240"><br>Sick, never dead</td>
<td align="center"><img src="docs/screens/bedtime.png" width="240"><br>Tucked in at bedtime</td>
<td align="center"><img src="docs/screens/plug.png" width="240"><br>Battery low: it asks for the plug</td>
</tr>
</table>

### Its day follows the child's

The device gets the time from the internet at boot, then turns Wi-Fi off. Needs pause at night and slow to a quarter while the pet is at school. When the device was off, it catches up gently and the pet says "I napped". The sky follows the real sunrise and sunset for your city, with seasons, special days and a party on the child's birthday.

### Play

Rub the pet to cuddle it, or tap it to make it hop. The Games corner has **Catch**, **Memory** and a quick play with a butterfly, bubbles or a kite. Playing and reading books together teach it seven tricks. In the grove, the child can kick the ball or send the pet to the pond, swing or treehouse.

<table>
<tr>
<td align="center"><img src="docs/screens/memory.png" width="240"><br>Memory</td>
<td align="center"><img src="docs/screens/trick.png" width="240"><br>A trick it learned</td>
<td align="center"><img src="docs/screens/birthday.png" width="240"><br>The child's birthday</td>
</tr>
</table>

### Seven animals

Tap the animal button in the grove to switch animals. Each one has its own world, meal and snack, its own egg and its own grove. Every hatched animal stays alive when it's off screen, so the picker shows a small badge on any animal that needs you.

<table>
<tr>
<td align="center"><img src="docs/screens/sp_panda.png" width="180"><br>panda</td>
<td align="center"><img src="docs/screens/sp_giraffe.png" width="180"><br>giraffe</td>
<td align="center"><img src="docs/screens/sp_groundhog.png" width="180"><br>groundhog</td>
<td align="center"><img src="docs/screens/sp_flamingo.png" width="180"><br>flamingo</td>
</tr>
<tr>
<td align="center"><img src="docs/screens/sp_cheetah.png" width="180"><br>cheetah</td>
<td align="center"><img src="docs/screens/sp_duck.png" width="180"><br>duck</td>
<td align="center"><img src="docs/screens/sp_dragon.png" width="180"><br>dragon</td>
<td align="center"><img src="docs/screens/picker.png" width="180"><br>The picker, with badges</td>
</tr>
</table>

The exact numbers behind all of this (how fast needs drop, when it gets sick, how much catch-up) are in the [specs](openspec/specs/).

## For grown-ups

**Setup.** On first boot the board makes its own Wi-Fi network (`ImagiBuddy-XXXX`) and shows a QR code. Scan it with a phone to set the home Wi-Fi, the child's name and birthday, the language, the city, school hours for each weekday, bedtime and holidays.

**Sleep.** After about 3 minutes without a touch the screen dims, and a minute later it goes dark. The pet's day goes on in the dark, and the screen lights up by itself at wake time, bedtime and the end of school.

**The BOOT button:**

| Press | Does |
|---|---|
| short press | sleep now (or wake a dark screen) |
| hold 3 s | settings |
| hold 10 s | factory reset |

Never hold BOOT while switching the board on: that starts download mode.

## Build one

**Hardware:** a 2.8" **ESP32-32E** "Cheap Yellow Display" (240×320, resistive touch). These are sold by several brands for about €20; look for "ESP32-32E" printed on the board. The older **ESP32-2432S028R** was the original target, but it is untested since the move to the 32E: its panel sits the other way up, and its pin 34 is a light sensor where the 32E reads the battery.

**Battery (optional):** a 3.7 V single-cell LiPo with built-in protection in the board's `BAT` socket. Tested with a PKCELL 1200 mAh (LP503562). Check the plug's polarity first, because it varies between sellers. The board charges the cell over USB. Without a battery it runs from USB and shows no battery warnings.

**Software:** [PlatformIO](https://platformio.org/) and [bun](https://bun.sh); the art pipeline also needs Python 3.12 (`bun setup` once).

| Command | What |
|---|---|
| `bun upload` | build and flash the firmware, with all the art compiled in |
| `bun upload:gift` | the gift build: run `bun erase` first, and it starts in setup mode |
| `bun native` | unit tests on the computer, no board needed |
| `bun run sim` | desktop simulator (`brew install cmake sdl2`) |
| `bun monitor` | serial monitor |
| `bun run help` | every command |

For development, a gitignored `.env` fills in the settings so you can skip setup:

```ini
WIFI_SSID="Your Network"
WIFI_PW="your-password"
LAT=30.0858
LON=-97.8403
TZ=CST6CDT,M3.2.0,M11.1.0    # POSIX timezone
SETUP_SKIP=1
# optional: CHILD_NAME, BIRTHDAY=YYYY-MM-DD, LANG=nl|en
```

Debug keys, test flags and the simulator are covered in the [development guide](docs/development-guide.md).

## Adding an animal

An animal is **data plus art**; the engine doesn't change. The rig draws pets from **parts** cut out of a set of pixel-art poses:

```
raw art ──cleanart──► img/<sp>/*.png ──cutparts──► src/art/<sp>_parts.{c,h}
                                        ▲
                     tools/parts/<sp>.toml (where to cut)
```

<details>
<summary>The pose set (flamingo)</summary>

<table>
<tr>
<td align="center"><img src="docs/poses/flamingo/happy.png" width="100"><br><code>happy</code></td>
<td align="center"><img src="docs/poses/flamingo/happy2.png" width="100"><br><code>happy2</code></td>
<td align="center"><img src="docs/poses/flamingo/happy3.png" width="100"><br><code>happy3</code></td>
<td align="center"><img src="docs/poses/flamingo/excited.png" width="100"><br><code>excited</code></td>
<td align="center"><img src="docs/poses/flamingo/reading.png" width="100"><br><code>reading</code></td>
</tr>
<tr>
<td align="center"><img src="docs/poses/flamingo/hungry.png" width="100"><br><code>hungry</code></td>
<td align="center"><img src="docs/poses/flamingo/thirsty.png" width="100"><br><code>thirsty</code></td>
<td align="center"><img src="docs/poses/flamingo/sad.png" width="100"><br><code>sad</code></td>
<td align="center"><img src="docs/poses/flamingo/sick.png" width="100"><br><code>sick</code></td>
<td align="center"><img src="docs/poses/flamingo/sleepy.png" width="100"><br><code>sleepy</code></td>
</tr>
<tr>
<td align="center"><img src="docs/poses/flamingo/bored.png" width="100"><br><code>bored</code></td>
<td align="center"><img src="docs/poses/flamingo/dirty.png" width="100"><br><code>dirty</code></td>
<td align="center"><img src="docs/poses/flamingo/blink.png" width="100"><br><code>blink</code></td>
<td align="center"><img src="docs/poses/flamingo/ears_up.png" width="100"><br><code>ears_up</code></td>
<td align="center"><img src="docs/poses/flamingo/ears_down.png" width="100"><br><code>ears_down</code></td>
</tr>
<tr>
<td align="center"><img src="docs/poses/flamingo/tail_left.png" width="100"><br><code>tail_left</code></td>
<td align="center"><img src="docs/poses/flamingo/kick.png" width="100"><br><code>kick1</code></td>
<td align="center"><img src="docs/poses/flamingo/kick2.png" width="100"><br><code>kick2</code></td>
</tr>
</table>

</details>

1. **Art.** Generate the poses and objects with [`docs/PET_PROMPT.md`](docs/PET_PROMPT.md), drawn to the face template in [`docs/part-friendly-art.md`](docs/part-friendly-art.md), into `img/<sp>/`.
2. **Clean.** Run `bun run cleanart <sp>`. It removes the background and aligns the poses; the originals are kept in `.backups/`.
3. **Cut.** Copy the `tools/parts/*.toml` with the closest body shape, adjust its boxes, then run `bun run cutparts <sp>`. It refuses to write parts that don't fit in RAM. Check the result with `bun run sim:shots <sp>`.
4. **Describe.** Copy `src/species/panda.cpp` and edit the `Species`: name, geometry, biome, meal, snack and parts. Add an egg look in `egg_looks.h`.
5. **Register.** Append it to `SPECIES[]` in `src/species/registry.cpp`. Append only: saves are indexed by slot.
6. **Flash.** Run `bun native && bun upload`. The new animal's egg is now in the picker.

Using an AI coding agent? Point it at [`docs/adding-an-animal-agent.md`](docs/adding-an-animal-agent.md).

## Under the hood

PlatformIO, Arduino and LVGL 9.6 on an ESP32 with no PSRAM. Everything is compiled into flash: no SD card, no filesystem. The care, life and play rules are hardware-free and covered by host tests.

| Path | What |
|---|---|
| `src/pet.*`, `src/core/` | the rules: care, schedule, life stages, play, sky, power, battery, text in two languages |
| `src/species/`, `src/rig/`, `src/anim/` | the animals, the parts rig and the animation engine |
| `src/art/` | generated parts (never hand-edit) |
| `src/ui*`, `src/render/` | the scene, rooms, buttons, effects and games |
| `src/setup/`, `src/io/` | phone setup and saves |
| `openspec/specs/` | what the device must do (the source of truth) |
| [`docs/architecture.md`](docs/architecture.md) | how it's built, and the rules that keep it from freezing |

## Credits

ImagiBuddy is by [Ben Van Mierloo](https://github.com/benvanmierloo). It started as a fork of Elliot Boney's [Giraffegotchi](https://github.com/elliotboney/giraffegotchi) at commit `440a954`. Elliot made the original game, the first swappable-animal design, the giraffe, groundhog, flamingo, cheetah and duck with their worlds, and the day/night sky. Thank you, Elliot!

New since the fork: the panda and the dragon, pets drawn from parts, the LVGL renderer, the kind rules and the world clock (the original pets could die), phone setup, the rooms and the growing grove, hatching and growing up, games and tricks, Dutch, sleep and battery, and the simulator. See `LICENSE`.

If you enjoy it, you can [buy me a coffee](https://www.buymeacoffee.com/benvanmierloo).
