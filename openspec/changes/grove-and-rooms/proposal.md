# Proposal

## Why

Today the pet lives on one screen: its outdoor biome, with six buttons along the bottom. They are FEED, DRINK, PLAY, CLEAN, BOOK and a context button whose picture changes with the state. That works, but every care action sits in one row of small 36 px buttons. Nothing about the world says where things happen.

The child was shown a mockup with five rooms. She liked having different actions in each room. She asked two questions:
- "What can be done in the grove then?"
- "What does a good day mean?"

This change answers both. Every room has a clear purpose, the grove included. A good day reads as "you treated your buddy well", shown as pictures rather than words.

Another favourite is the borrowed idea "Mochi's grove grows". Good care should make the pet's world visibly richer over days, never poorer.

## What Changes

- **Five rooms, side by side.** In order: Bedroom, Bathroom, Grove (home, in the middle), Kitchen, Games corner. Every room is at most two moves from home.
  - **Moving:** big arrow tabs at the left and right edges move one room per tap. Dots show the current room, and the room name shows briefly in the top-bar badge. Swiping is an optional late story, kept only if it proves reliable on the resistive panel.
  - **The pet comes along:** it stays in place while the room slides behind it.
- **Each care action lives in its room.** The bottom bar shows only the current room's actions:

  | Room | Actions |
  |---|---|
  | Kitchen | meal, drink, snack |
  | Bathroom | bath, medicine |
  | Bedroom | bedtime (blanket and lamp), read (BOOK, hold for the species picker) |
  | Games corner | catch, memory, quick play |
  | Grove | today's four care stars and an "animals" button that opens the species picker (call-home is added while the pet is away) |

  The six-button row and its context button go away; each of the context button's faces now lives in a room. Buttons that don't apply right now (bedtime by day, medicine when the pet is well) look faded. That look is distinct from the grey ring that means "ready again soon".
- **Shortcuts lead to the right room, so nothing has to be hunted for:**
  - Tapping the pet's thought bubble (its wish) moves to the room that grants it.
  - Tapping a heart meter moves to the room that fixes that need.
  - Tapping a grove star moves to the room that earns it.
  - When the screen lights up by itself, it opens the room that fits the moment: the Bedroom at the bedtime cue, the Grove otherwise.
- **The grove is a place to play, not only a scoreboard.** The child can:
  - kick the ball lying in the grass (animals with a kick ball);
  - tap an unlocked pond, swing or treehouse to send the pet over for a short visit;
  - watch a happy, idle pet show off a learned trick now and then.

  Tapping the pet still performs a trick, as in every room.
- **Indoor rooms are drawn, not painted.** Each indoor room is a procedural backdrop: wall, floor, a window showing the current sky, and a few furniture shapes in the candy palette. The grove is today's biome scene, so every animal's grove is its own biome.
- **Navigation rests only while something owns the screen.** Rooms don't change during a bath, the open bedtime blanket and lamp, a game or the egg.
  - At school or at grandma's, the view stays in the Grove, which offers call-home and the animals button.
  - A tucked-in pet does not lock the view. The child can still go to the Kitchen for the night snack, or to the Bathroom for medicine.
- **Grove progression.**
  - **Care stars.** Each day, the active animal collects up to four care stars. Each star shows its picture:
    - tummy (bowl), for a meal;
    - fun (ball), for a counted game, a quick play, a kick, a grove visit or a cuddle session;
    - clean (soap), for a bath;
    - bedtime (moon), for a tuck-in.
  - **Shown where the care happens.** A star pops at the pet in whatever room the care happened.
  - **Good-care days.** Three stars make a good-care day: "you treated your buddy well". The third star carries a small flower mark, so three is visibly enough.
  - **A grove day runs from wake time to wake time**, so a late tuck-in counts for its evening. Each date is credited at most once. Missed days simply don't count: levels never go down, and nothing is ever taken away.
  - **Unlocks.** The flowers come with the first good-care day and add one flower per good-care day after that, up to 8. Then a pond at 3, a swing at 5 and a treehouse at 8.
  - **Morning reveal.** "Je tuin groeit!" shows at the child's first touch after the next wake, never to an empty room.
- **Unlocks are procedural and generic.** They are drawn with the same primitives as the biome trees, so they need no pictures.
  - The treehouse brings its own trunk, since five of six biomes have no trees.
  - The pond reflects the current sky colour.
  - Positions come from a shared default layout that stays clear of the pet and the poop. A biome may optionally override positions or a draw hook, but no existing biome data has to change.
- **Season decor and ambient particles stay outdoors.** Snow, bunting and drifting leaves show only in the Grove.
- **Save.** Its own versioned NVS slot, `grove`, holds each animal's grove: good-care days, today's stars, the day they belong to, the last credited day and a pending reveal. It also holds the global no-clock day counter. This follows the agreed layout of one slot per feature (`pet`, `life`, `play`, `grove`, settings); the care slot is untouched.

## Capabilities

### New Capabilities
- `world-rooms`: the five rooms and how the child moves between them. It covers:
  - the arrow tabs, the dots and the optional swipe;
  - when navigation rests and where the view goes on its own;
  - indoor room appearance and day/night;
  - the per-room action bars and the shortcuts: wish bubble, meters and stars;
  - where each care action and game lives.
- `grove-progression`: the grove that grows with good care. It covers:
  - the daily care stars with their pictures, and what makes a good-care day, with crediting at most once per date;
  - level thresholds and their unlocks;
  - drawing and layering the unlocks in any biome, and the morning reveal;
  - grove play (the ball, unlock visits, show-off tricks) and persistence per animal.

### Modified Capabilities
- `touch-controls`:
  - `Action buttons`: the bottom row shows the current room's actions instead of one fixed row of six.
  - `Accurate touch mapping`: top-bar meter taps now move to a room.
- `care-rules`:
  - `Every care action is reachable`: each action is reachable in its room, replacing the one context control.
  - `Care while away or at school`: call-home and the picker are offered in the Grove.
- `mini-games`:
  - `Play menu`: the Games corner's bar replaces the menu panel.
  - `When games are available`: tucked in, the games are still offered but start nothing.
- `power-saving`: `The screen dims and slows after the doze` (a scenario pressed PLAY), `A tap wakes a dark screen` and `The schedule wakes the screen`. A lit screen opens the Bedroom in the night window, otherwise the Grove; the bedtime cue therefore opens the Bedroom.
- `ui-theme`:
  - `List-driven action bar`: one list per page, one page shown.
  - New requirement `A page can hold a widget`: the grove's stars.
- `pet-rig`: `Gaze during play and daydreams` and `Kick on the rig`. PLAY is now quick play, and the kick comes from the grove's ball.
- `visual-feedback`:
  - `Bubble stays on-screen`: the bubble keeps clear of the arrow tabs.
  - New requirement `Tapping a wish`: a tap on the wish bubble moves to the room that grants it.

  The season's decor showing only in the Grove is stated in `world-rooms`.

## Impact

- **Builds on archived changes:**
  - `candy-redesign`: the theme, the top bar with its badge, the list-driven action bar, the banner, the particles and the season decor.
  - `kind-care-rules`: meal, snack, medicine, tuck-in, call-home, the night window, and the away and school states.
  - `hatch-and-grow`: the egg state.
  - `play-and-games`: the sponge bath, the bedtime blanket and lamp, the games, and "pet touch is always a cuddle".
  - `books-tricks-wishes`: the wish bubble and the learned tricks.
  - `need-pacing`: resting buttons with their grey ring.
  - `power-saving`: doze, dim, dark and the schedule wake.

  The grove keeps its own no-clock day count, since `hatch-and-grow`'s counter is per hatch:
  - when the clock is known, a grove day runs from one wake time to the next;
  - when it is unknown, a grove day is 24 h of powered-on time.
- **Code:**
  - **Render:**
    - `src/ui.{h,cpp}`: the scene root becomes the Grove tile of a horizontal `lv_tileview`.
    - New `src/ui/rooms.{h,cpp}`: the tiles, the indoor backdrops and furniture, the arrow tabs and the dots.
    - New `src/ui/grove.{h,cpp}`: the unlock objects and their draw functions, the ball in the grass, and the star widget.
    - `src/ui/actionbar.*`: pages, so all rooms' buttons are built once and one page shows.
    - `src/ui/hud.*`: tappable meters.
    - `src/ui/decor.*` and `src/ui/fx.*`: outdoor-only decor and ambient particles.
  - **Orchestration:** `src/main.cpp`:
    - the pet, foreground, poop, controls and interaction objects move onto an overlay above the tileview;
    - the per-room action lists and the navigation rule;
    - the shortcuts and the room on wake;
    - scenery motion only while the grove is on-screen;
    - grove visits and show-off tricks.
  - **Core and save:**
    - New hardware-free `src/core/grove.{h,cpp}`: stars, day scoring, level and flowers, with a few `bun native` tests.
    - New `src/io/grove_save.{h,cpp}`.
  - **Species data:** `src/species/species.h` gains an optional `const GroveLayout*` on `Biome`, null by default. Existing biome entries need no edit.
  - **Config:** `include/lv_conf.h` sets `LV_USE_TILEVIEW 1`.
- **Performance:** the room slide redraws the whole screen for a few frames. It is measured in the first story, with an instant-switch fallback if it is too slow.
- **Memory:** about 50 small LVGL objects for the indoor rooms, unlocks, stars and tabs, created once.
- **Flash:** rooms, furniture, unlocks and stars are drawn as shapes, with no pictures. The only new pictures are three 20 px UI icons: catch, memory cards and sun. The firmware is at about 67% of the app partition (2.73 of 3.97 MB), so this change adds code only, estimated at a few tens of KB.

## Non-goals

- **Playdates** between two devices.
- **A phone or web settings page** for rooms or the grove. Room and grove options stay compiled in.
- **Painted full-screen room backgrounds.** There is no SD card, and the flash budget rules them out. Rooms are procedural.
- **New pet art for grove visits.** Visits are built from the rig's existing motion, as tricks are.
- **Levels beyond the treehouse**, and any currency, shop or decorating with bought items.
- **A grove shared by all animals.** Each animal grows its own.
- **Owned by other changes:**
  - care rules and their numbers (`care-rules`);
  - the games, bath, bedtime, tricks and books themselves (`mini-games`, `play-activities`);
  - the look, banner and particles (`ui-theme`, `visual-feedback`);
  - eggs, stages and the day count (`life-stages`).
- **Saving the current room.** Boot always opens in the Grove.
